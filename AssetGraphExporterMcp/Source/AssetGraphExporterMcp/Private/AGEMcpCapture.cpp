// Asset Graph Exporter

#include "AGEMcpCapture.h"
#include "AGECapture.h"
#include "AGEMcpGraphPicture.h"
#include "AGEMcpPreview.h"
#include "AGEMcpToolLog.h"
#include "AGEMcpVideo.h"
#include "Containers/Ticker.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Editor.h"
#include "Framework/Application/SlateApplication.h"
#include "FrameGrabber.h"
#include "Framework/Docking/TabManager.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "IAssetViewport.h"
#include "IModelContextProtocolTool.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "LevelEditor.h"
#include "Misc/Base64.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "ModelContextProtocolSession.h"
#include "ModelContextProtocolToolResults.h"
#include "Modules/ModuleManager.h"
#include "Slate/SceneViewport.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "UObject/SoftObjectPath.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWidget.h"
#include "Widgets/SWindow.h"

namespace AGE::McpCaptureDetail
{
	using UE::ModelContextProtocol::MakeErrorResult;
	using UE::ModelContextProtocol::MakeTextResult;

	/** 30 a second over MaxSeconds. The picture you get shows at most 60 of them (FCaptureRecording). */
	constexpr int32 MaxFrames = 600;
	/** A preview draws all its frames at once, in memory. */
	constexpr int32 MaxPreviewFrames = 60;
	/** Up to this many frames, the answer lists the time of each. */
	constexpr int32 MaxTimesListed = 60;
	/** 60 video frames a second at most, also for pictures taken as fast as the editor draws (interval 0). */
	constexpr double MinVideoFrameSeconds = 1.0 / 60.0;
	/** A capture answers within this, well inside a client's tool timeout. */
	constexpr double MaxSeconds = 20.0;
	constexpr int32 DefaultLongSide = 1024;
	constexpr int32 MaxLongSide = 1568;
	/** A newly opened editor tab needs a few frames before it has drawn itself. */
	constexpr double SettleSeconds = 0.5;

	using FFrame = AGE::Mcp::FCaptureFrame;

	/** Fits Width x Height into LongSide, never larger than it is. */
	FIntPoint FitSize(int32 Width, int32 Height, int32 LongSide)
	{
		const int32 Long = FMath::Max(Width, Height);
		if (Long <= LongSide)
		{
			return FIntPoint(Width, Height);
		}
		return FIntPoint(FMath::Max(1, Width * LongSide / Long), FMath::Max(1, Height * LongSide / Long));
	}

	FFrame Resized(const FFrame& Frame, FIntPoint Size)
	{
		if (Size.X == Frame.Width && Size.Y == Frame.Height)
		{
			return Frame;
		}
		FFrame Out;
		Out.Width = Size.X;
		Out.Height = Size.Y;
		Out.Seconds = Frame.Seconds;
		Out.Pixels.SetNumUninitialized(Size.X * Size.Y);
		FImageCore::ResizeImage(FImageView(Frame.Pixels.GetData(), Frame.Width, Frame.Height), FImageView(Out.Pixels.GetData(), Out.Width, Out.Height));
		return Out;
	}

	/** All frames in one picture, left to right then top to bottom, so one look shows the motion. */
	FFrame ContactSheet(const TArray<FFrame>& Frames, int32 LongSide)
	{
		const int32 Columns = FMath::CeilToInt32(FMath::Sqrt(static_cast<float>(Frames.Num())));
		const int32 Rows = FMath::DivideAndRoundUp(Frames.Num(), Columns);
		const FIntPoint Cell = FitSize(Frames[0].Width, Frames[0].Height, FMath::Max(1, LongSide / FMath::Max(Columns, Rows)));
		FFrame Sheet;
		Sheet.Width = Cell.X * Columns;
		Sheet.Height = Cell.Y * Rows;
		Sheet.Pixels.Init(FColor::Black, Sheet.Width * Sheet.Height);
		for (int32 Index = 0; Index < Frames.Num(); ++Index)
		{
			const FFrame Small = Resized(Frames[Index], Cell);
			const int32 Left = (Index % Columns) * Cell.X;
			const int32 Top = (Index / Columns) * Cell.Y;
			for (int32 Y = 0; Y < Cell.Y; ++Y)
			{
				FMemory::Memcpy(&Sheet.Pixels[(Top + Y) * Sheet.Width + Left], &Small.Pixels[Y * Cell.X], Cell.X * sizeof(FColor));
			}
		}
		return Sheet;
	}

	/** GIF89a bit stream of LZW codes, in sub-blocks of at most 255 bytes. */
	class FGifBits
	{
	public:
		explicit FGifBits(TArray<uint8>& InOut) : Out(InOut) {}

		void Write(uint32 Code, int32 Bits)
		{
			Accumulator |= Code << Count;
			Count += Bits;
			while (Count >= 8)
			{
				Block.Add(static_cast<uint8>(Accumulator & 0xFF));
				Accumulator >>= 8;
				Count -= 8;
				if (Block.Num() == 255)
				{
					FlushBlock();
				}
			}
		}

		void Finish()
		{
			if (Count > 0)
			{
				Block.Add(static_cast<uint8>(Accumulator & 0xFF));
			}
			FlushBlock();
			Out.Add(0);
		}

	private:
		void FlushBlock()
		{
			if (!Block.IsEmpty())
			{
				Out.Add(static_cast<uint8>(Block.Num()));
				Out.Append(Block);
				Block.Reset();
			}
		}

		TArray<uint8>& Out;
		TArray<uint8> Block;
		uint32 Accumulator = 0;
		int32 Count = 0;
	};

	/**
	 * An animated GIF with one fixed palette (6 x 7 x 6 levels of red, green, blue): plain to write and enough to show motion.
	 * The engine's image wrappers have no GIF writer.
	 */
	TArray<uint8> MakeGif(const TArray<FFrame>& Frames, double FrameSeconds)
	{
		const int32 Width = Frames[0].Width;
		const int32 Height = Frames[0].Height;
		TArray<uint8> Out;
		const auto Add16 = [&Out](int32 Value)
		{
			Out.Add(static_cast<uint8>(Value & 0xFF));
			Out.Add(static_cast<uint8>((Value >> 8) & 0xFF));
		};
		Out.Append(reinterpret_cast<const uint8*>("GIF89a"), 6);
		Add16(Width);
		Add16(Height);
		Out.Append({ 0xF7, 0, 0 });
		for (int32 Index = 0; Index < 256; ++Index)
		{
			const int32 Red = Index / 42;
			const int32 Green = (Index / 6) % 7;
			const int32 Blue = Index % 6;
			Out.Append(Index < 252 ? TArray<uint8>{ static_cast<uint8>(Red * 51), static_cast<uint8>(Green * 255 / 6), static_cast<uint8>(Blue * 51) } : TArray<uint8>{ 0, 0, 0 });
		}
		// Loop forever.
		Out.Append({ 0x21, 0xFF, 0x0B });
		Out.Append(reinterpret_cast<const uint8*>("NETSCAPE2.0"), 11);
		Out.Append({ 0x03, 0x01, 0x00, 0x00, 0x00 });

		const int32 Delay = FMath::Clamp(FMath::RoundToInt32(FrameSeconds * 100.0), 2, 65535);
		for (const FFrame& Frame : Frames)
		{
			Out.Append({ 0x21, 0xF9, 0x04, 0x00 });
			Add16(Delay);
			Out.Append({ 0x00, 0x00, 0x2C });
			Add16(0);
			Add16(0);
			Add16(Width);
			Add16(Height);
			Out.Append({ 0x00, 0x08 });

			const auto IndexOf = [](const FColor& Color)
			{
				return static_cast<uint32>(((Color.R * 5 + 127) / 255 * 7 + (Color.G * 6 + 127) / 255) * 6 + (Color.B * 5 + 127) / 255);
			};
			constexpr uint32 ClearCode = 256;
			constexpr uint32 EndCode = 257;
			FGifBits Bits(Out);
			TMap<uint32, uint32> Codes;
			int32 CodeSize = 9;
			uint32 LastCode = EndCode;
			Bits.Write(ClearCode, CodeSize);
			uint32 Current = IndexOf(Frame.Pixels[0]);
			for (int32 Pixel = 1; Pixel < Frame.Pixels.Num(); ++Pixel)
			{
				const uint32 Next = IndexOf(Frame.Pixels[Pixel]);
				const uint32 Key = (Current << 8) | Next;
				if (const uint32* Known = Codes.Find(Key))
				{
					Current = *Known;
					continue;
				}
				Bits.Write(Current, CodeSize);
				Codes.Add(Key, ++LastCode);
				if (LastCode >= (1u << CodeSize))
				{
					++CodeSize;
				}
				if (LastCode == 4095)
				{
					Bits.Write(ClearCode, CodeSize);
					Codes.Reset();
					CodeSize = 9;
					LastCode = EndCode;
				}
				Current = Next;
			}
			Bits.Write(Current, CodeSize);
			Bits.Write(EndCode, CodeSize);
			Bits.Finish();
		}
		Out.Add(0x3B);
		return Out;
	}

	FString WindowTitles(const TArray<TSharedRef<SWindow>>& Windows)
	{
		TArray<FString> Titles;
		for (const TSharedRef<SWindow>& Window : Windows)
		{
			Titles.Add(TEXT("'") + Window->GetTitle().ToString() + TEXT("'"));
		}
		return FString::Join(Titles, TEXT(", "));
	}

	/** The widget to take pictures of. OutOpened: an asset's editor was opened or brought forward for it, so it needs time to draw. */
	TSharedPtr<SWidget> FindTarget(const FString& Target, const FString& Title, FString& OutName, bool& bOutOpened, FString& OutError)
	{
		bOutOpened = false;
		if (!GEditor || IsRunningCommandlet() || !FSlateApplication::IsInitialized())
		{
			OutError = TEXT("age_capture takes pictures of the editor's windows, so it needs the project open in the Unreal editor (the background server has no windows).");
			return nullptr;
		}
		if (Target.IsEmpty() || Target == TEXT("viewport"))
		{
			FLevelEditorModule* LevelEditor = FModuleManager::GetModulePtr<FLevelEditorModule>(TEXT("LevelEditor"));
			const TSharedPtr<IAssetViewport> Viewport = LevelEditor ? LevelEditor->GetFirstActiveViewport() : nullptr;
			if (!Viewport.IsValid())
			{
				OutError = TEXT("The level editor has no active viewport.");
				return nullptr;
			}
			OutName = GEditor->PlayWorld ? TEXT("the level viewport (Play In Editor is running)") : TEXT("the level viewport");
			return Viewport->AsWidget();
		}
		if (Target == TEXT("window"))
		{
			TArray<TSharedRef<SWindow>> Ordered;
			FSlateApplication::Get().GetAllVisibleWindowsOrdered(Ordered);
			TArray<TSharedRef<SWindow>> Windows;
			for (const TSharedRef<SWindow>& Window : Ordered)
			{
				if (Window->IsRegularWindow() && !Window->IsWindowMinimized() && !Window->GetTitle().IsEmpty())
				{
					Windows.Add(Window);
				}
			}
			TSharedPtr<SWindow> Found;
			if (Title.IsEmpty())
			{
				Found = FSlateApplication::Get().GetActiveTopLevelRegularWindow();
				if (!Found.IsValid() && !Windows.IsEmpty())
				{
					Found = Windows.Last();
				}
			}
			else
			{
				// The list is ordered back to front: the frontmost match wins.
				for (const TSharedRef<SWindow>& Window : Windows)
				{
					if (Window->GetTitle().ToString().Contains(Title, ESearchCase::IgnoreCase))
					{
						Found = Window;
					}
				}
			}
			if (!Found.IsValid())
			{
				OutError = FString::Printf(TEXT("No open editor window%s. Windows: %s."), Title.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(" has '%s' in its title"), *Title), *WindowTitles(Windows));
				return nullptr;
			}
			OutName = FString::Printf(TEXT("the window '%s'"), *Found->GetTitle().ToString());
			return Found;
		}

		// An asset: its editor, opened or brought forward. Nothing in the asset changes.
		FString PackageName = Target;
		int32 Dot = INDEX_NONE;
		if (PackageName.FindChar(TEXT('.'), Dot))
		{
			PackageName.LeftInline(Dot);
		}
		if (!Target.StartsWith(TEXT("/")) || !FPackageName::DoesPackageExist(PackageName))
		{
			OutError = FString::Printf(TEXT("'target' must be \"viewport\", \"window\" or an asset path such as /Game/Characters/BP_Hero; '%s' is none of them."), *Target);
			return nullptr;
		}
		UObject* Asset = FSoftObjectPath(PackageName + TEXT(".") + FPackageName::GetShortName(PackageName)).TryLoad();
		UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
		if (!Asset || !Editors)
		{
			OutError = FString::Printf(TEXT("%s could not be loaded."), *Target);
			return nullptr;
		}
		IAssetEditorInstance* Instance = Editors->FindEditorForAsset(Asset, /*bFocusIfOpen=*/true);
		if (!Instance)
		{
			Editors->OpenEditorForAsset(Asset);
			Instance = Editors->FindEditorForAsset(Asset, /*bFocusIfOpen=*/true);
		}
		const TSharedPtr<FTabManager> Tabs = Instance ? Instance->GetAssociatedTabManager() : nullptr;
		const TSharedPtr<SDockTab> Tab = Tabs.IsValid() ? Tabs->GetOwnerTab() : nullptr;
		const TSharedPtr<SWindow> Window = Tab.IsValid() ? Tab->GetParentWindow() : nullptr;
		if (!Window.IsValid())
		{
			OutError = FString::Printf(TEXT("%s has no editor window to take a picture of (a %s)."), *Target, *Asset->GetClass()->GetName());
			return nullptr;
		}
		bOutOpened = true;
		OutName = FString::Printf(TEXT("the editor of %s (window '%s')"), *PackageName, *Window->GetTitle().ToString());
		return Window;
	}

	bool TakePicture(const TSharedRef<SWidget>& Widget, FFrame& OutFrame)
	{
		FIntVector Size;
		if (!FSlateApplication::Get().TakeScreenshot(Widget, OutFrame.Pixels, Size) || Size.X <= 0 || Size.Y <= 0 || OutFrame.Pixels.Num() != Size.X * Size.Y)
		{
			return false;
		}
		OutFrame.Width = Size.X;
		OutFrame.Height = Size.Y;
		for (FColor& Pixel : OutFrame.Pixels)
		{
			Pixel.A = 255;
		}
		return true;
	}

	/** The files written, as text, with the picture to look at when bImage. Lines: what the pictures are of. */
	FModelContextProtocolToolResult LinesResult(const TArray<FString>& Lines, const TArray64<uint8>& Jpeg)
	{
		FModelContextProtocolToolResult Result = MakeTextResult(FString::Join(Lines, TEXT("\n")));
		if (!Jpeg.IsEmpty())
		{
			TArray<TSharedPtr<FJsonValue>> Content = Result.JsonObject->GetArrayField(TEXT("content"));
			Content.Add(MakeShared<FJsonValueObject>(UE::ModelContextProtocol::MakeImageContentObject(TEXT("image/jpeg"), FBase64::Encode(Jpeg.GetData(), static_cast<uint32>(Jpeg.Num())))));
			Result.JsonObject->SetArrayField(TEXT("content"), Content);
		}
		return Result;
	}

	FModelContextProtocolToolResult FramesResult(const TArray<FFrame>& Frames, double Interval, int32 LongSide, bool bImage, TArray<FString> Lines)
	{
		TArray64<uint8> Jpeg;
		AGE::Mcp::WriteCaptureFrames(Frames, Interval, LongSide, Lines, bImage ? &Jpeg : nullptr);
		return LinesResult(Lines, Jpeg);
	}

	class FCapture : public TSharedFromThis<FCapture>
	{
	public:
		FCapture(TSharedRef<SWidget> InWidget, FString InName, int32 InFrames, double InInterval, int32 InLongSide, bool bInImage, double InFirstDelay,
			FJsonObject InArguments, IModelContextProtocolTool::FResultCallback InOnComplete)
			: Widget(MoveTemp(InWidget)), Name(MoveTemp(InName)), FrameCount(InFrames), Interval(InInterval), LongSide(InLongSide), bImage(bInImage), FirstDelay(InFirstDelay)
			, Arguments(MoveTemp(InArguments)), OnComplete(MoveTemp(InOnComplete)), Recording(FMath::Max(InInterval, MinVideoFrameSeconds))
		{
		}

		void Begin()
		{
			Start = FPlatformTime::Seconds();
			// An editor in the background is throttled to a few frames a second, which would spoil the timing.
			UEditorEngine::FShouldDisableCPUThrottling NoThrottle = UEditorEngine::FShouldDisableCPUThrottling::CreateLambda([]() { return true; });
			ThrottleHandle = NoThrottle.GetHandle();
			GEditor->ShouldDisableCPUThrottlingDelegates.Add(MoveTemp(NoThrottle));
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateSP(this, &FCapture::Tick));
		}

		void Cancel()
		{
			bCancelled = true;
		}

	private:
		bool Tick(float)
		{
			const double Elapsed = FPlatformTime::Seconds() - Start - FirstDelay;
			if (bCancelled)
			{
				return End(MakeErrorResult(TEXT("The capture was cancelled. No files were written.")));
			}
			if (Elapsed < Taken * Interval)
			{
				return true;
			}
			FFrame Frame;
			if (!TakePicture(Widget, Frame))
			{
				return End(MakeErrorResult(FString::Printf(TEXT("The editor could not take a picture of %s (is its window minimized or hidden?). No files were written."), *Name)));
			}
			Frame.Seconds = Elapsed;
			++Taken;
			if (FrameCount == 1)
			{
				// One frame is saved at full size.
				return End(FramesResult({ MoveTemp(Frame) }, Interval, LongSide, bImage, { FString::Printf(TEXT("Picture of %s."), *Name) }));
			}
			// Kept small from the start; a window resized in between is fitted to the first frame's size.
			Recording.Add(Resized(Frame, FitSize(Frame.Width, Frame.Height, LongSide)));
			return Taken < FrameCount ? true : End(Write());
		}

		FModelContextProtocolToolResult Write()
		{
			const TArray<double>& Times = Recording.Times();
			TArray<FString> Lines;
			Lines.Add(Times.Num() <= MaxTimesListed
				? FString::Printf(TEXT("%d pictures of %s over %.2f s (%.2f s apart; real times: %s)."), Times.Num(), *Name, Times.Last() - Times[0], Interval,
					*FString::JoinBy(Times, TEXT(", "), [&Times](double Time) { return FString::Printf(TEXT("%.2f"), Time - Times[0]); }))
				: FString::Printf(TEXT("%d pictures of %s over %.2f s (%.2f s apart asked, %.3f s on average)."), Times.Num(), *Name, Times.Last() - Times[0], Interval,
					(Times.Last() - Times[0]) / (Times.Num() - 1)));
			TArray64<uint8> Jpeg;
			Recording.Finish(Lines, bImage ? &Jpeg : nullptr);
			return LinesResult(Lines, Jpeg);
		}

		/** Always returns false: the ticker is done. The tool's reference to this object goes with it. */
		bool End(const FModelContextProtocolToolResult& Result);

		TSharedRef<SWidget> Widget;
		const FString Name;
		const int32 FrameCount;
		const double Interval;
		const int32 LongSide;
		const bool bImage;
		const double FirstDelay;
		const FJsonObject Arguments;
		IModelContextProtocolTool::FResultCallback OnComplete;
		double Start = 0.0;
		bool bCancelled = false;
		int32 Taken = 0;
		AGE::Mcp::FCaptureRecording Recording;
		FDelegateHandle ThrottleHandle;
	};

	/** One capture at a time; also keeps it alive while its ticker runs. */
	TSharedPtr<FCapture>& ActiveCapture()
	{
		static TSharedPtr<FCapture> Capture;
		return Capture;
	}

	bool FCapture::End(const FModelContextProtocolToolResult& Result)
	{
		GEditor->ShouldDisableCPUThrottlingDelegates.RemoveAll([this](const UEditorEngine::FShouldDisableCPUThrottling& Delegate)
		{
			return Delegate.GetHandle() == ThrottleHandle;
		});
		AGE::Mcp::RecordExternalToolCall(TEXT("age_capture"), Arguments, Result, (FPlatformTime::Seconds() - Start) * 1000.0);
		const IModelContextProtocolTool::FResultCallback Callback = MoveTemp(OnComplete);
		// May be the last reference to this object.
		ActiveCapture().Reset();
		Callback(Result);
		return false;
	}

	class FCaptureTool : public IModelContextProtocolTool
	{
	public:
		virtual FString GetName() const override { return TEXT("age_capture"); }

		virtual FString GetDescription() const override
		{
			return TEXT("Take a picture of the editor and get it back as an image you can look at, to check a result with your own eyes or to show the user. Changes no asset. "
				"target \"viewport\" (default): the level viewport, which shows the game while Play In Editor runs in it. "
				"target \"window\": an editor window as the user sees it (with 'title', the window whose title contains that text; otherwise the active one). "
				"target an asset path: that asset's editor, opened or brought forward first (a Blueprint or other graph, a mesh, an animation preview). "
				"Opening an editor can bring up an engine dialog (seen with an engine default material) that holds this call until the user closes it. "
				"target an asset path with 'graph': one whole graph of that asset drawn off screen at 1:1 zoom as its editor shows it, with no editor opened and no mouse "
				"(a Blueprint's \"EventGraph\" or a function, an Anim Blueprint's \"AnimGraph\", a state machine or a state as \"Locomotion/Idle\", "
				"a material's expressions with \"graph\":\"\" (an asset with one graph); a wrong name lists the graphs). The file keeps the whole graph (up to 8192 pixels on its longer side, "
				"a larger graph made 2 to 8 times smaller); your picture is fitted into 'size'. "
				"target \"preview\": 'assets' (static and skeletal meshes) drawn side by side in a scene of their own, as an asset editor's preview shows them, with no editor opened and the open map untouched; "
				"'yaw' and 'pitch' place the camera, 'animation' and 'time' pose the skeletal meshes (with frames above 1, 'interval' is animation time, so the pictures show the animation over time at once; "
				"'animation' alone uses its preview mesh). "
				"frames above 1 takes several pictures 'interval' seconds apart, to see motion (a playing game, an animation preview): "
				"you get them as one picture, left to right then top to bottom (at most 60 of them, evenly spread, so more frames cost you nothing more), "
				"and the user gets an mp4 video of all of them (H.264, on Windows) and an animated GIF of those in your picture. "
				"Files go under the project's Saved/AGE/Captures; give the user the paths. You cannot watch the video: the one picture shows the same frames.");
		}

		virtual TSharedPtr<FJsonObject> GetInputJsonSchema() const override
		{
			const auto Property = [](const TCHAR* Type, const TCHAR* Text)
			{
				const TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
				Object->SetStringField(TEXT("type"), Type);
				Object->SetStringField(TEXT("description"), Text);
				return MakeShared<FJsonValueObject>(Object);
			};
			const TSharedRef<FJsonObject> Properties = MakeShared<FJsonObject>();
			Properties->SetField(TEXT("target"), Property(TEXT("string"), TEXT("\"viewport\" (default), \"window\", \"preview\", or an asset path whose editor to show.")));
			Properties->SetField(TEXT("assets"), Property(TEXT("array"), TEXT("With target \"preview\": paths (texts) of the static and skeletal meshes to show.")));
			Properties->SetField(TEXT("animation"), Property(TEXT("string"), TEXT("With target \"preview\": an animation sequence or montage that poses the skeletal meshes of its skeleton.")));
			Properties->SetField(TEXT("time"), Property(TEXT("number"), TEXT("With 'animation': the animation time in seconds of the (first) picture, default 0.")));
			Properties->SetField(TEXT("yaw"), Property(TEXT("number"), TEXT("With target \"preview\": where the camera stands around the assets, in degrees. 0 looks at the side facing +Y (a character's front), 90 at the side facing -X, 180 at the back. Default 30.")));
			Properties->SetField(TEXT("pitch"), Property(TEXT("number"), TEXT("With target \"preview\": how far the camera is above the horizon, in degrees (90 looks straight down). Default 15.")));
			Properties->SetField(TEXT("title"), Property(TEXT("string"), TEXT("With target \"window\": part of the window's title.")));
			Properties->SetField(TEXT("graph"), Property(TEXT("string"), TEXT("With an asset path as target: the graph to draw whole, off screen (its name or the end of its path, e.g. \"EventGraph\", \"Locomotion/Idle\"; \"\" for an asset with one graph such as a material).")));
			Properties->SetField(TEXT("frames"), Property(TEXT("integer"), TEXT("How many pictures, default 1, at most 600 (with target \"preview\", 60). For a smooth video, interval 0.033 (30 a second).")));
			Properties->SetField(TEXT("interval"), Property(TEXT("number"), TEXT("Seconds between pictures, default 0.2. frames x interval is at most 20 s.")));
			Properties->SetField(TEXT("size"), Property(TEXT("integer"), TEXT("Longest side in pixels of the image returned to you and of the frames, default 1024, at most 1568. A single picture's file keeps its full size.")));
			Properties->SetField(TEXT("image"), Property(TEXT("boolean"), TEXT("false: only write the files and return their paths, without the image. Default true.")));
			const TSharedRef<FJsonObject> Schema = MakeShared<FJsonObject>();
			Schema->SetStringField(TEXT("type"), TEXT("object"));
			Schema->SetObjectField(TEXT("properties"), Properties);
			return Schema;
		}

		virtual void RunAsync(const FModelContextProtocolToolRequestId& RequestId, const TSharedPtr<FJsonObject>& Params, const FResultCallback& OnComplete) override
		{
			AGE::Mcp::NoteExternalToolStart();
			const TSharedRef<FJsonObject> NoArguments = MakeShared<FJsonObject>();
			const FJsonObject& Arguments = Params.IsValid() ? *Params : *NoArguments;
			const auto Refuse = [&Arguments, &OnComplete](const FString& Text)
			{
				const FModelContextProtocolToolResult Result = MakeErrorResult(Text);
				AGE::Mcp::RecordExternalToolCall(TEXT("age_capture"), Arguments, Result, 0.0);
				OnComplete(Result);
			};
			if (ActiveCapture().IsValid() || AGE::Mcp::IsPreviewRunning() || AGE::Mcp::IsGraphPictureRunning())
			{
				Refuse(TEXT("Another age_capture is still taking pictures. Nothing new was started."));
				return;
			}
			FString Target;
			Arguments.TryGetStringField(TEXT("target"), Target);
			FString Title;
			Arguments.TryGetStringField(TEXT("title"), Title);
			int32 Frames = 1;
			Arguments.TryGetNumberField(TEXT("frames"), Frames);
			double Interval = 0.2;
			Arguments.TryGetNumberField(TEXT("interval"), Interval);
			int32 LongSide = DefaultLongSide;
			Arguments.TryGetNumberField(TEXT("size"), LongSide);
			bool bImage = true;
			Arguments.TryGetBoolField(TEXT("image"), bImage);
			if (Frames < 1 || Frames > MaxFrames || Interval < 0.0 || (Frames - 1) * Interval > MaxSeconds)
			{
				Refuse(FString::Printf(TEXT("'frames' must be 1 to %d and the pictures must fit in %.0f s (frames x interval). Nothing was captured."), MaxFrames, MaxSeconds));
				return;
			}
			if (Target.TrimStartAndEnd() == TEXT("preview"))
			{
				if (Frames > MaxPreviewFrames)
				{
					Refuse(FString::Printf(TEXT("With target \"preview\", 'frames' is at most %d. Nothing was captured."), MaxPreviewFrames));
					return;
				}
				if (!GEditor || IsRunningCommandlet())
				{
					Refuse(TEXT("A preview is drawn by the editor, so it needs the project open in the Unreal editor. Nothing was captured."));
					return;
				}
				const double Start = FPlatformTime::Seconds();
				AGE::Mcp::FPreviewRequest Request;
				Arguments.TryGetStringArrayField(TEXT("assets"), Request.Assets);
				Arguments.TryGetStringField(TEXT("animation"), Request.Animation);
				Request.Animation.TrimStartAndEndInline();
				Arguments.TryGetNumberField(TEXT("time"), Request.Time);
				Arguments.TryGetNumberField(TEXT("yaw"), Request.Yaw);
				Arguments.TryGetNumberField(TEXT("pitch"), Request.Pitch);
				Request.Frames = Frames;
				Request.Interval = Interval;
				Request.Size = FMath::Clamp(LongSide, 64, MaxLongSide);
				// Pictures after the first come in later editor frames.
				const auto Done = [Kept = MakeShared<FJsonObject>(Arguments), OnComplete, Start, Request, bImage](TArray<FFrame> Pictures, const FString& Name, const FString& Error)
				{
					FModelContextProtocolToolResult Result = MakeErrorResult(Error + TEXT(" Nothing was captured."));
					if (Error.IsEmpty())
					{
						TArray<FString> Lines;
						Lines.Add(Request.Frames == 1 ? FString::Printf(TEXT("Picture of %s%s."), *Name, Request.Animation.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(" at %.3f s"), Request.Time))
							: FString::Printf(TEXT("%d pictures of %s (animation times: %s)."), Request.Frames, *Name,
								*FString::JoinBy(Pictures, TEXT(", "), [](const FFrame& Frame) { return FString::Printf(TEXT("%.3f"), Frame.Seconds); })));
						// In the video and the GIF each picture stays at least a tenth of a second, however close the animation times are.
						Result = FramesResult(Pictures, FMath::Max(Request.Interval, 0.1), Request.Size, bImage, MoveTemp(Lines));
					}
					AGE::Mcp::RecordExternalToolCall(TEXT("age_capture"), *Kept, Result, (FPlatformTime::Seconds() - Start) * 1000.0);
					OnComplete(Result);
				};
				FString Error;
				if (!AGE::Mcp::RenderPreview(Request, Done, Error))
				{
					Refuse(Error + TEXT(" Nothing was captured."));
				}
				return;
			}

			if (Arguments.HasField(TEXT("graph")))
			{
				if (Frames != 1 || !GEditor || IsRunningCommandlet())
				{
					Refuse(TEXT("A graph picture is one picture ('frames' 1) drawn by the editor, so it needs the project open in the Unreal editor. Nothing was captured."));
					return;
				}
				const double Start = FPlatformTime::Seconds();
				FString GraphName;
				Arguments.TryGetStringField(TEXT("graph"), GraphName);
				const int32 Size = FMath::Clamp(LongSide, 64, MaxLongSide);
				const auto Done = [Kept = MakeShared<FJsonObject>(Arguments), OnComplete, Start, Size, bImage](FFrame Picture, const FString& Name, const FString& Error)
				{
					const FModelContextProtocolToolResult Result = Error.IsEmpty()
						? FramesResult({ MoveTemp(Picture) }, 1.0, Size, bImage, { FString::Printf(TEXT("Picture of %s."), *Name) })
						: MakeErrorResult(Error + TEXT(" Nothing was captured."));
					AGE::Mcp::RecordExternalToolCall(TEXT("age_capture"), *Kept, Result, (FPlatformTime::Seconds() - Start) * 1000.0);
					OnComplete(Result);
				};
				FString Error;
				if (!AGE::Mcp::RenderGraphPicture(Target.TrimStartAndEnd(), GraphName, Done, Error))
				{
					Refuse(Error + TEXT(" Nothing was captured."));
				}
				return;
			}

			FString Name;
			FString Error;
			bool bOpened = false;
			const TSharedPtr<SWidget> Widget = FindTarget(Target.TrimStartAndEnd(), Title.TrimStartAndEnd(), Name, bOpened, Error);
			if (!Widget.IsValid())
			{
				Refuse(Error + TEXT(" Nothing was captured."));
				return;
			}
			ActiveCapture() = MakeShared<FCapture>(Widget.ToSharedRef(), MoveTemp(Name), Frames, Interval, FMath::Clamp(LongSide, 64, MaxLongSide), bImage,
				bOpened ? SettleSeconds : 0.0, FJsonObject(Arguments), OnComplete);
			ActiveCapture()->Begin();
		}

		virtual void CancelAsync(const FModelContextProtocolToolRequestId& RequestId) override
		{
			if (ActiveCapture().IsValid())
			{
				ActiveCapture()->Cancel();
			}
		}
	};
}

bool AGE::Mcp::CaptureLevelViewport(int32 LongSide, FCaptureFrame& OutFrame, FString& OutError)
{
	using namespace AGE::McpCaptureDetail;
	FString Name;
	bool bOpened = false;
	const TSharedPtr<SWidget> Widget = FindTarget(TEXT("viewport"), FString(), Name, bOpened, OutError);
	FCaptureFrame Full;
	if (!Widget.IsValid())
	{
		return false;
	}
	if (!TakePicture(Widget.ToSharedRef(), Full))
	{
		OutError = TEXT("The editor could not take a picture of the level viewport (is its window minimized or hidden?).");
		return false;
	}
	OutFrame = Resized(Full, FitSize(Full.Width, Full.Height, FMath::Clamp(LongSide, 64, MaxLongSide)));
	return true;
}

namespace AGE::McpCaptureDetail
{
	/** The time a picture was asked for, carried through the frame grabber. */
	struct FTimePayload : IFramePayload
	{
		double Seconds = 0.0;
	};
}

struct AGE::Mcp::FViewportGrabber::FImpl
{
	int32 LongSide = 0;
	TUniquePtr<FFrameGrabber> Grabber;
	TWeakPtr<FSceneViewport> Viewport;
	FIntPoint ViewportSize = FIntPoint::ZeroValue;
	/** Asked for and not collected yet. */
	int32 Waiting = 0;
	/** Arrived from a grabber that was replaced, not collected yet. */
	TArray<FCaptureFrame> Arrived;

	void TakeArrived()
	{
		if (!Grabber)
		{
			return;
		}
		for (FCapturedFrameData& Data : Grabber->GetCapturedFrames())
		{
			FCaptureFrame Frame;
			Frame.Width = Data.BufferSize.X;
			Frame.Height = Data.BufferSize.Y;
			Frame.Pixels = MoveTemp(Data.ColorBuffer);
			Frame.Seconds = Data.GetPayload<AGE::McpCaptureDetail::FTimePayload>()->Seconds;
			for (FColor& Pixel : Frame.Pixels)
			{
				Pixel.A = 255;
			}
			--Waiting;
			Arrived.Add(AGE::McpCaptureDetail::Resized(Frame, AGE::McpCaptureDetail::FitSize(Frame.Width, Frame.Height, LongSide)));
		}
	}

	void Stop()
	{
		if (Grabber)
		{
			Grabber->StopCapturingFrames();
			Grabber->Shutdown();
			Grabber.Reset();
		}
	}
};

AGE::Mcp::FViewportGrabber::FViewportGrabber(int32 LongSide)
	: Impl(MakePimpl<FImpl>())
{
	Impl->LongSide = FMath::Clamp(LongSide, 64, AGE::McpCaptureDetail::MaxLongSide);
}

AGE::Mcp::FViewportGrabber::~FViewportGrabber()
{
	Impl->Stop();
}

bool AGE::Mcp::FViewportGrabber::Request(double Seconds, FString& OutError)
{
	using namespace AGE::McpCaptureDetail;
	FLevelEditorModule* LevelEditor = FModuleManager::GetModulePtr<FLevelEditorModule>(TEXT("LevelEditor"));
	const TSharedPtr<IAssetViewport> AssetViewport = LevelEditor ? LevelEditor->GetFirstActiveViewport() : nullptr;
	// While Play In Editor runs in it, its active viewport is the game's.
	const TSharedPtr<FSceneViewport> Scene = AssetViewport.IsValid() ? AssetViewport->GetSharedActiveViewport() : nullptr;
	const TSharedPtr<SViewport> Widget = Scene.IsValid() ? Scene->GetViewportWidget().Pin() : nullptr;
	const TSharedPtr<SWindow> Window = Widget.IsValid() ? FSlateApplication::Get().FindWidgetWindow(Widget.ToSharedRef()) : nullptr;
	const FIntPoint Size = Scene.IsValid() ? Scene->GetSizeXY() : FIntPoint::ZeroValue;
	if (!Window.IsValid() || Window->IsWindowMinimized() || !Window->IsVisible() || Size.X <= 0 || Size.Y <= 0)
	{
		OutError = TEXT("the level viewport is not on screen (its window minimized or hidden)");
		return false;
	}
	// The grabber copies a fixed rectangle of the window: a new one when the viewport changed.
	if (!Impl->Grabber || Impl->Viewport.Pin() != Scene || Impl->ViewportSize != Size)
	{
		Impl->TakeArrived();
		Impl->Stop();
		Impl->Waiting = 0;
		// At the viewport's own size: the grabber copies its rectangle 1:1 into the buffer (FrameGrabber.cpp ResolveRenderTarget), a smaller
		// buffer would hold only its top left part. TakeArrived makes the pictures smaller.
		Impl->Grabber = MakeUnique<FFrameGrabber>(Scene.ToSharedRef(), Size);
		Impl->Grabber->StartCapturingFrames();
		Impl->Viewport = Scene;
		Impl->ViewportSize = Size;
	}
	const TSharedRef<FTimePayload, ESPMode::ThreadSafe> Payload = MakeShared<FTimePayload, ESPMode::ThreadSafe>();
	Payload->Seconds = Seconds;
	Impl->Grabber->CaptureThisFrame(Payload);
	++Impl->Waiting;
	return true;
}

TArray<AGE::Mcp::FCaptureFrame> AGE::Mcp::FViewportGrabber::Collect()
{
	Impl->TakeArrived();
	return MoveTemp(Impl->Arrived);
}

int32 AGE::Mcp::FViewportGrabber::Waiting() const
{
	return Impl->Waiting;
}

namespace AGE::McpCaptureDetail
{
	FString NewCaptureFolder()
	{
		const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AGE") / TEXT("Captures") / FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S_%s")));
		IFileManager::Get().MakeDirectory(*Folder, /*Tree=*/true);
		return Folder;
	}

	void SavePicture(const FString& Path, const FFrame& Picture, const FString& What, TArray<FString>& OutLines)
	{
		const bool bSaved = FImageUtils::SaveImageByExtension(*Path, FImageView(Picture.Pixels.GetData(), Picture.Width, Picture.Height));
		OutLines.Add(FString::Printf(TEXT("%s: %s (%d x %d)%s"), *What, *Path, Picture.Width, Picture.Height, bSaved ? TEXT("") : TEXT(" -- COULD NOT BE WRITTEN")));
	}

	void CompressShown(const FFrame& Shown, TArray64<uint8>* OutJpeg)
	{
		if (OutJpeg)
		{
			FImageUtils::CompressImage(*OutJpeg, TEXT("jpg"), FImageView(Shown.Pixels.GetData(), Shown.Width, Shown.Height), 85);
		}
	}
}

void AGE::Mcp::WriteCaptureFrames(const TArray<FCaptureFrame>& Frames, double FrameSeconds, int32 LongSide, TArray<FString>& OutLines, TArray64<uint8>* OutJpeg)
{
	using namespace AGE::McpCaptureDetail;
	if (Frames.Num() == 1)
	{
		SavePicture(NewCaptureFolder() / TEXT("capture.png"), Frames[0], TEXT("file"), OutLines);
		CompressShown(Resized(Frames[0], FitSize(Frames[0].Width, Frames[0].Height, FMath::Clamp(LongSide, 64, MaxLongSide))), OutJpeg);
		return;
	}
	FCaptureRecording Recording(FrameSeconds);
	for (int32 Index = 0; Index < Frames.Num(); ++Index)
	{
		FCaptureFrame Frame = Frames[Index];
		Frame.Seconds = Index * FrameSeconds;
		Recording.Add(MoveTemp(Frame));
	}
	Recording.Finish(OutLines, OutJpeg);
}

struct AGE::Mcp::FCaptureRecording::FImpl
{
	/** At most this many pictures stay in memory, for the sheet, the GIF and the single pictures. */
	static constexpr int32 MaxKept = 60;

	/**
	 * The video's frames, from the first picture's time on: the Windows encoder keeps to the frame rate it was given and drops
	 * pictures that come between its frames, so they are put on its frames here.
	 */
	double FrameSeconds = 0.0;
	int32 VideoFrames = 0;
	FString Folder;
	TArray<double> Times;
	/** The newest picture: it goes into the video frames up to the next one. */
	FCaptureFrame Last;
	FMp4Writer Video;
	bool bVideo = false;
	FString VideoError;
	/** Every Stride-th picture, with its place among them all. */
	TArray<FCaptureFrame> Kept;
	TArray<int32> KeptIndex;
	int32 Stride = 1;

	/** The video frames whose middle comes before Before show the newest picture so far. */
	void WriteVideoFrames(double Before)
	{
		while (bVideo && Times[0] + (VideoFrames + 0.5) * FrameSeconds < Before)
		{
			bVideo = Video.Add(Last, VideoFrames * FrameSeconds, FrameSeconds, VideoError);
			++VideoFrames;
		}
	}
};

AGE::Mcp::FCaptureRecording::FCaptureRecording(double FrameSeconds)
	: Impl(MakePimpl<FImpl>())
{
	Impl->FrameSeconds = FMath::Max(FrameSeconds, 0.001);
}

void AGE::Mcp::FCaptureRecording::Add(FCaptureFrame Frame)
{
	using namespace AGE::McpCaptureDetail;
	FImpl& Rec = *Impl;
	if (Rec.Times.IsEmpty())
	{
		Rec.Folder = NewCaptureFolder();
	}
	else
	{
		if (Frame.Width != Rec.Last.Width || Frame.Height != Rec.Last.Height)
		{
			Frame = Resized(Frame, FIntPoint(Rec.Last.Width, Rec.Last.Height));
		}
		// The video starts with the second picture: a single one is no video.
		if (Rec.Times.Num() == 1)
		{
			Rec.bVideo = Rec.Video.Open(Rec.Folder / TEXT("capture.mp4"), Rec.Last.Width, Rec.Last.Height, Rec.FrameSeconds, Rec.VideoError);
		}
		Rec.WriteVideoFrames(Frame.Seconds);
	}
	const int32 Index = Rec.Times.Num();
	Rec.Times.Add(Frame.Seconds);
	if (Index % Rec.Stride == 0)
	{
		Rec.Kept.Add(Frame);
		Rec.KeptIndex.Add(Index);
		if (Rec.Kept.Num() > FImpl::MaxKept)
		{
			// Every other one goes, so those kept stay evenly spread over all the frames so far.
			for (int32 From = 2, To = 1; From < Rec.Kept.Num(); From += 2, ++To)
			{
				Rec.Kept[To] = MoveTemp(Rec.Kept[From]);
				Rec.KeptIndex[To] = Rec.KeptIndex[From];
			}
			const int32 Count = (Rec.Kept.Num() + 1) / 2;
			Rec.Kept.SetNum(Count);
			Rec.KeptIndex.SetNum(Count);
			Rec.Stride *= 2;
		}
	}
	Rec.Last = MoveTemp(Frame);
}

const TArray<double>& AGE::Mcp::FCaptureRecording::Times() const
{
	return Impl->Times;
}

const FString& AGE::Mcp::FCaptureRecording::Folder() const
{
	return Impl->Folder;
}

void AGE::Mcp::FCaptureRecording::Finish(TArray<FString>& OutLines, TArray64<uint8>* OutJpeg)
{
	using namespace AGE::McpCaptureDetail;
	FImpl& Rec = *Impl;
	if (Rec.Times.Num() == 1)
	{
		SavePicture(Rec.Folder / TEXT("capture.png"), Rec.Last, TEXT("file"), OutLines);
		CompressShown(Rec.Last, OutJpeg);
		return;
	}
	if (Rec.Times.IsEmpty())
	{
		return;
	}
	// The last picture gets the frame it falls into.
	Rec.WriteVideoFrames(Rec.Last.Seconds + Rec.FrameSeconds);
	if (Rec.bVideo)
	{
		Rec.bVideo = Rec.Video.Close(Rec.VideoError);
	}
	const bool bSpread = Rec.Kept.Num() < Rec.Times.Num();
	const FFrame Sheet = ContactSheet(Rec.Kept, MaxLongSide);
	SavePicture(Rec.Folder / TEXT("sheet.jpg"), Sheet, bSpread
		? FString::Printf(TEXT("%d of the %d frames, evenly spread, in one picture, left to right then top to bottom"), Rec.Kept.Num(), Rec.Times.Num())
		: FString(TEXT("all frames in one picture, left to right then top to bottom")), OutLines);

	const FString GifPath = Rec.Folder / TEXT("capture.gif");
	const double GifSeconds = (Rec.Times[Rec.KeptIndex.Last()] - Rec.Times[Rec.KeptIndex[0]]) / (Rec.Kept.Num() - 1);
	const bool bGif = FFileHelper::SaveArrayToFile(MakeGif(Rec.Kept, GifSeconds), *GifPath);
	OutLines.Add(FString::Printf(TEXT("animation for the user to open (256 colors%s): %s%s"), bSpread ? TEXT(", the frames of the one picture") : TEXT(""), *GifPath, bGif ? TEXT("") : TEXT(" -- COULD NOT BE WRITTEN")));
	OutLines.Add(Rec.bVideo
		? FString::Printf(TEXT("video for the user to open (H.264 mp4, %d frames, %.1f a second, each picture at the time it was taken): %s"), Rec.VideoFrames, 1.0 / Rec.FrameSeconds, *(Rec.Folder / TEXT("capture.mp4")))
		: FString::Printf(TEXT("video: not written (%s); the GIF has the frames of the one picture"), *Rec.VideoError));

	for (int32 Index = 0; Index < Rec.Kept.Num(); ++Index)
	{
		FImageUtils::SaveImageByExtension(*(Rec.Folder / FString::Printf(TEXT("frame_%03d.png"), Rec.KeptIndex[Index])), FImageView(Rec.Kept[Index].Pixels.GetData(), Rec.Kept[Index].Width, Rec.Kept[Index].Height));
	}
	OutLines.Add(FString::Printf(TEXT("single frames: %s (%d x %d%s)"), *(Rec.Folder / TEXT("frame_000.png ...")), Rec.Last.Width, Rec.Last.Height,
		bSpread ? TEXT("; those of the one picture, numbered by their place in the video") : TEXT("")));
	CompressShown(Sheet, OutJpeg);
}

TSharedRef<IModelContextProtocolTool> AGE::Mcp::CreateCaptureTool()
{
	return MakeShared<AGE::McpCaptureDetail::FCaptureTool>();
}
