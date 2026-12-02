// Asset Graph Exporter

#include "AGEMcpGraphPicture.h"

#include "Containers/Ticker.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "Engine/Blueprint.h"
#include "Engine/TextureRenderTarget2D.h"
#include "HAL/PlatformTime.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "MaterialGraph/MaterialGraph.h"
#include "MaterialGraph/MaterialGraphSchema.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpression.h"
#include "Materials/MaterialExpressionComment.h"
#include "Misc/PackageName.h"
#include "SGraphNode.h"
#include "SGraphPanel.h"
#include "Slate/WidgetRenderer.h"
#include "TextureResource.h"
#include "UObject/Package.h"
#include "UObject/SoftObjectPath.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectHash.h"

namespace AGE::McpGraphPictureDetail
{
	/** A graph up to this size is drawn in one go; a larger one in tiles of it (a wire to a node far outside a tile ends near that node). */
	constexpr int32 TileSize = 4096;
	/** The picture's longest side: a larger graph is still drawn at 1:1, then made 2, 4 or 8 times smaller. */
	constexpr int32 MaxPictureSide = 8192;
	constexpr int32 MaxShrink = 8;
	constexpr float Padding = 40.0f;
	constexpr int32 MaxGraphsListed = 40;
	/** Editor frames between the first drawing and the one that is kept; the time limit for them. */
	constexpr uint64 SettleFrames = 2;
	constexpr double SettleSeconds = 10.0;

	/** "EventGraph", or "AnimGraph/Locomotion/Idle" for a graph inside others (the graphs it sits in, outermost first). */
	FString GraphPath(const UEdGraph& Graph)
	{
		FString Path = Graph.GetName();
		for (const UObject* Outer = Graph.GetOuter(); Outer; Outer = Outer->GetOuter())
		{
			if (const UEdGraph* Parent = Cast<UEdGraph>(Outer))
			{
				Path = Parent->GetName() + TEXT("/") + Path;
			}
		}
		return Path;
	}

	/** A material's expressions as the material editor shows them: its own graph while that editor has made one, else a graph made for
	 *  the picture, after which the expressions point back to the nodes they had. */
	class FMaterialGraph
	{
	public:
		UE_NONCOPYABLE(FMaterialGraph);

		explicit FMaterialGraph(UMaterial& Material)
		{
			if (Material.MaterialGraph)
			{
				Graph = Material.MaterialGraph;
				return;
			}
			for (UMaterialExpression* Expression : Material.GetExpressions())
			{
				Kept.Add(Expression, Expression ? Expression->GraphNode.Get() : nullptr);
			}
			for (UMaterialExpressionComment* Comment : Material.GetEditorComments())
			{
				Kept.Add(Comment, Comment ? Comment->GraphNode.Get() : nullptr);
			}
			// As FMaterialEditor::InitMaterialEditor makes it, but outside the material.
			UMaterialGraph* Made = CastChecked<UMaterialGraph>(FBlueprintEditorUtils::CreateNewGraph(GetTransientPackage(), NAME_None, UMaterialGraph::StaticClass(), UMaterialGraphSchema::StaticClass()));
			Made->Material = &Material;
			Made->RebuildGraph();
			Owned.Reset(Made);
			Graph = Made;
		}

		~FMaterialGraph()
		{
			for (const TPair<TWeakObjectPtr<UMaterialExpression>, UEdGraphNode*>& Pair : Kept)
			{
				if (UMaterialExpression* Expression = Pair.Key.Get())
				{
					Expression->GraphNode = Pair.Value;
				}
			}
		}

		UEdGraph* Graph = nullptr;

	private:
		TStrongObjectPtr<UMaterialGraph> Owned;
		TMap<TWeakObjectPtr<UMaterialExpression>, UEdGraphNode*> Kept;
	};

	/**
	 * Draws one graph at 1:1, tile by tile, each tile made Shrink times smaller (the average of Shrink x Shrink pixels). The off screen
	 * renderer does not fill the editor's icon atlases (only the main renderer does, FSlateRHIRenderer::DrawWindows_Private), so every
	 * tile is drawn once to ask for its icons, the editor draws a few frames, and then the tiles are drawn again and kept.
	 */
	class FGraphPictureJob : public TSharedFromThis<FGraphPictureJob>
	{
	public:
		FGraphPictureJob(UObject& InAsset, TUniquePtr<FMaterialGraph> InMaterialGraph, UEdGraph& InGraph, AGE::Mcp::FGraphPictureDone InOnDone)
			: Asset(&InAsset), MaterialGraph(MoveTemp(InMaterialGraph)), Graph(&InGraph), OnDone(MoveTemp(InOnDone))
		{
		}

		/** Lays the graph out and draws it the first time; false with OutError when there is nothing to draw or it is too large. */
		bool Begin(FString& OutError)
		{
			// As SGraphPreviewer does: Update makes a widget for each node and lays it out (SGraphPanel::AddNode prepasses it).
			Panel = SNew(SGraphPanel)
				.GraphObj(Graph)
				.IsEditable(false)
				.ShowGraphStateOverlay(false)
				// The shadow along the panel's edges would mark every seam between tiles.
				.ShouldDrawSurroundingShadow(false);
			Panel->Update();
			FVector2f Max(-MAX_FLT, -MAX_FLT);
			Min = FVector2f(MAX_FLT, MAX_FLT);
			for (const UEdGraphNode* Node : Graph->Nodes)
			{
				const TSharedPtr<SGraphNode> Widget = Node ? Panel->GetNodeWidgetFromGuid(Node->NodeGuid) : nullptr;
				if (Widget.IsValid())
				{
					const FVector2f Position = Widget->GetPosition2f();
					Min = Min.ComponentMin(Position);
					Max = Max.ComponentMax(Position + Widget->GetDesiredSize());
					++Nodes;
				}
			}
			if (Nodes == 0)
			{
				OutError = FString::Printf(TEXT("The graph %s has no nodes to draw."), *GraphPath(*Graph));
				return false;
			}
			Min -= FVector2f(Padding, Padding);
			Max += FVector2f(Padding, Padding);
			Full = FIntPoint(FMath::CeilToInt(Max.X - Min.X), FMath::CeilToInt(Max.Y - Min.Y));
			while (FMath::Max(Full.X, Full.Y) > MaxPictureSide * Shrink && Shrink < MaxShrink)
			{
				Shrink *= 2;
			}
			if (FMath::Max(Full.X, Full.Y) > MaxPictureSide * Shrink)
			{
				OutError = FString::Printf(TEXT("The graph %s is %d x %d pixels at 1:1, too large for one picture (at most %d on its longer side)."),
					*GraphPath(*Graph), Full.X, Full.Y, MaxPictureSide * MaxShrink);
				return false;
			}
			Tile = FIntPoint(FMath::Min(Full.X, TileSize), FMath::Min(Full.Y, TileSize));
			Target.Reset(NewObject<UTextureRenderTarget2D>());
			Target->ClearColor = FLinearColor::Black;
			Target->InitCustomFormat(Tile.X, Tile.Y, PF_B8G8R8A8, /*bInForceLinearGamma=*/false);
			Target->UpdateResourceImmediate(true);
			Renderer = MakeUnique<FWidgetRenderer>(/*bUseGammaCorrection=*/true, /*bInClearTarget=*/true);
			DrawTiles(nullptr);
			ReadyFrame = GFrameCounter + SettleFrames;
			Start = FPlatformTime::Seconds();
			return true;
		}

		/** Core ticker: after the editor drew its frames, the drawing that is kept. */
		bool Tick(float)
		{
			if (GFrameCounter < ReadyFrame && FPlatformTime::Seconds() - Start < SettleSeconds)
			{
				return true;
			}
			const TSharedRef<FGraphPictureJob> Self = AsShared();
			AGE::Mcp::FCaptureFrame Picture;
			Picture.Width = FMath::DivideAndRoundUp(Full.X, Shrink);
			Picture.Height = FMath::DivideAndRoundUp(Full.Y, Shrink);
			Picture.Pixels.Init(FColor::Black, Picture.Width * Picture.Height);
			FString Error;
			if (!DrawTiles(&Picture))
			{
				Error = TEXT("The editor could not read back the drawn graph.");
			}
			const FString Name = FString::Printf(TEXT("the graph %s of %s (%d nodes, %d x %d pixels at 1:1%s, drawn off screen)"), *GraphPath(*Graph), *Asset->GetPathName(),
				Nodes, Full.X, Full.Y, Shrink == 1 ? TEXT("") : *FString::Printf(TEXT(", shown %d times smaller"), Shrink));
			const AGE::Mcp::FGraphPictureDone Done = MoveTemp(OnDone);
			// The panel and the material's graph go before the answer, which may start the next picture.
			Panel.Reset();
			MaterialGraph.Reset();
			Active().Reset();
			Done(MoveTemp(Picture), Name, Error);
			return false;
		}

		static TSharedPtr<FGraphPictureJob>& Active()
		{
			static TSharedPtr<FGraphPictureJob> Job;
			return Job;
		}

	private:
		/** Each tile at 1:1 with the view's top left corner on its graph point; into OutPicture when given. */
		bool DrawTiles(AGE::Mcp::FCaptureFrame* OutPicture)
		{
			TArray<FColor> Drawn;
			for (int32 Top = 0; Top < Full.Y; Top += Tile.Y)
			{
				for (int32 Left = 0; Left < Full.X; Left += Tile.X)
				{
					Panel->RestoreViewSettings(FVector2f(Min.X + Left, Min.Y + Top), 1.0f);
					Renderer->DrawWidget(Target.Get(), Panel.ToSharedRef(), FVector2D(Tile.X, Tile.Y), 0.0f);
					if (!OutPicture)
					{
						continue;
					}
					FTextureRenderTargetResource* Resource = Target->GameThread_GetRenderTargetResource();
					if (!Resource || !Resource->ReadPixels(Drawn) || Drawn.Num() != Tile.X * Tile.Y)
					{
						return false;
					}
					const int32 Width = FMath::Min(Tile.X, Full.X - Left);
					const int32 Height = FMath::Min(Tile.Y, Full.Y - Top);
					for (int32 Y = 0; Y < FMath::DivideAndRoundUp(Height, Shrink); ++Y)
					{
						for (int32 X = 0; X < FMath::DivideAndRoundUp(Width, Shrink); ++X)
						{
							uint32 Sum[3] = { 0, 0, 0 };
							uint32 Count = 0;
							for (int32 SourceY = Y * Shrink; SourceY < FMath::Min((Y + 1) * Shrink, Height); ++SourceY)
							{
								for (int32 SourceX = X * Shrink; SourceX < FMath::Min((X + 1) * Shrink, Width); ++SourceX)
								{
									const FColor& Pixel = Drawn[SourceY * Tile.X + SourceX];
									Sum[0] += Pixel.R;
									Sum[1] += Pixel.G;
									Sum[2] += Pixel.B;
									++Count;
								}
							}
							OutPicture->Pixels[(Top / Shrink + Y) * OutPicture->Width + Left / Shrink + X] = FColor(Sum[0] / Count, Sum[1] / Count, Sum[2] / Count, 255);
						}
					}
				}
			}
			return true;
		}

		/** Kept loaded while the picture waits for the editor's frames. */
		TStrongObjectPtr<UObject> Asset;
		TUniquePtr<FMaterialGraph> MaterialGraph;
		UEdGraph* Graph = nullptr;
		AGE::Mcp::FGraphPictureDone OnDone;
		TSharedPtr<SGraphPanel> Panel;
		FVector2f Min = FVector2f::ZeroVector;
		FIntPoint Full = FIntPoint::ZeroValue;
		FIntPoint Tile = FIntPoint::ZeroValue;
		int32 Shrink = 1;
		int32 Nodes = 0;
		TStrongObjectPtr<UTextureRenderTarget2D> Target;
		TUniquePtr<FWidgetRenderer> Renderer;
		uint64 ReadyFrame = 0;
		double Start = 0.0;
	};
}

bool AGE::Mcp::IsGraphPictureRunning()
{
	return AGE::McpGraphPictureDetail::FGraphPictureJob::Active().IsValid();
}

bool AGE::Mcp::RenderGraphPicture(const FString& Asset, const FString& GraphName, FGraphPictureDone OnDone, FString& OutError)
{
	using namespace AGE::McpGraphPictureDetail;
	FString PackageName = Asset;
	int32 Dot = INDEX_NONE;
	if (PackageName.FindChar(TEXT('.'), Dot))
	{
		PackageName.LeftInline(Dot);
	}
	UObject* Object = Asset.StartsWith(TEXT("/")) && FPackageName::DoesPackageExist(PackageName)
		? FSoftObjectPath(PackageName + TEXT(".") + FPackageName::GetShortName(PackageName)).TryLoad() : nullptr;
	if (!Object)
	{
		OutError = FString::Printf(TEXT("With 'graph', 'target' is the path of the asset whose graph to draw, such as /Game/Characters/BP_Hero; '%s' could not be loaded."), *Asset);
		return false;
	}

	TUniquePtr<FMaterialGraph> MaterialGraph;
	TArray<UEdGraph*> Graphs;
	if (UBlueprint* Blueprint = Cast<UBlueprint>(Object))
	{
		Blueprint->GetAllGraphs(Graphs);
	}
	else if (UMaterial* Material = Cast<UMaterial>(Object))
	{
		MaterialGraph = MakeUnique<FMaterialGraph>(*Material);
		Graphs.Add(MaterialGraph->Graph);
	}
	else
	{
		// Other assets keep their graphs inside them (a Sound Cue, a Behavior Tree, a Customizable Object).
		ForEachObjectWithOuter(Object, [&Graphs](UObject* Inner)
		{
			if (UEdGraph* Graph = Cast<UEdGraph>(Inner))
			{
				Graphs.Add(Graph);
			}
		}, /*bIncludeNestedObjects=*/true);
	}
	Graphs.RemoveAll([](const UEdGraph* Graph) { return Graph == nullptr; });

	const FString Wanted = GraphName.TrimStartAndEnd();
	TArray<UEdGraph*> Found = Graphs.FilterByPredicate([&Wanted](const UEdGraph* Graph)
	{
		const FString Path = GraphPath(*Graph);
		return Path.Equals(Wanted, ESearchCase::IgnoreCase) || Path.EndsWith(TEXT("/") + Wanted, ESearchCase::IgnoreCase);
	});
	if (Wanted.IsEmpty() && Graphs.Num() == 1)
	{
		Found = Graphs;
	}
	if (Found.Num() != 1)
	{
		TArray<FString> Paths;
		for (const UEdGraph* Graph : (Found.IsEmpty() ? Graphs : Found))
		{
			Paths.Add(GraphPath(*Graph));
		}
		Paths.Sort();
		const int32 Listed = FMath::Min(Paths.Num(), MaxGraphsListed);
		OutError = Graphs.IsEmpty() ? FString::Printf(TEXT("%s has no graph to draw."), *Object->GetPathName())
			: FString::Printf(TEXT("%s: %s Its graphs%s: %s%s"), *Object->GetPathName(),
				Found.IsEmpty() ? *FString::Printf(TEXT("no graph '%s'."), *Wanted) : *FString::Printf(TEXT("%d graphs match '%s'; give more of the path."), Found.Num(), *Wanted),
				Found.IsEmpty() ? TEXT("") : TEXT(" that match"), *FString::Join(MakeArrayView(Paths.GetData(), Listed), TEXT(", ")),
				Paths.Num() > Listed ? *FString::Printf(TEXT(" and %d more"), Paths.Num() - Listed) : TEXT(""));
		return false;
	}

	const TSharedRef<FGraphPictureJob> Job = MakeShared<FGraphPictureJob>(*Object, MoveTemp(MaterialGraph), *Found[0], MoveTemp(OnDone));
	if (!Job->Begin(OutError))
	{
		return false;
	}
	FGraphPictureJob::Active() = Job;
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateSP(Job, &FGraphPictureJob::Tick));
	return true;
}
