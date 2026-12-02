// Asset Graph Exporter

#include "AGEMaterialHandler.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "MaterialEditingLibrary.h"
#include "MaterialShared.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "RHIGlobals.h"

namespace
{
	/** The counts, or null with OutNote saying why there are none. Compiles the material's shaders first and waits for them. */
	TSharedPtr<FJsonObject> StatsJson(const UMaterialInterface& Material, FString& OutNote)
	{
		if (IsRunningCommandlet() || !FApp::CanEverRender())
		{
			OutNote = TEXT("not available here: shader statistics need the editor open (with its renderer)");
			return nullptr;
		}
		UMaterialInterface& Editable = const_cast<UMaterialInterface&>(Material);
		// As UMaterialEditingLibrary::GetStatistics compiles it, so that a failed compile gives its errors instead of zeros.
		FMaterialResource* Resource = Editable.GetMaterialResource(GMaxRHIShaderPlatform);
		if (!Resource)
		{
			OutNote = TEXT("not available: the material has no shader resource for this platform");
			return nullptr;
		}
		if (!Resource->IsGameThreadShaderMapComplete())
		{
			Resource->SubmitCompileJobs_GameThread(EShaderCompileJobPriority::High);
		}
		Resource->FinishCompilation();
		if (!Resource->GetCompileErrors().IsEmpty())
		{
			OutNote = TEXT("the material does not compile: ") + FString::Join(Resource->GetCompileErrors(), TEXT(" | "));
			return nullptr;
		}
		const FMaterialStatistics Stats = UMaterialEditingLibrary::GetStatistics(&Editable);
		const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		Json->SetNumberField(TEXT("pixelInstructions"), Stats.NumPixelShaderInstructions);
		Json->SetNumberField(TEXT("vertexInstructions"), Stats.NumVertexShaderInstructions);
		Json->SetNumberField(TEXT("samplers"), Stats.NumSamplers);
		Json->SetNumberField(TEXT("pixelTextureSamples"), Stats.NumPixelTextureSamples);
		Json->SetNumberField(TEXT("vertexTextureSamples"), Stats.NumVertexTextureSamples);
		Json->SetNumberField(TEXT("virtualTextureSamples"), Stats.NumVirtualTextureSamples);
		Json->SetNumberField(TEXT("uvScalars"), Stats.NumUVScalars);
		Json->SetNumberField(TEXT("interpolatorScalars"), Stats.NumInterpolatorScalars);
		return Json;
	}

	void SetStats(FJsonObject& OutJson, const TCHAR* Field, const TSharedPtr<FJsonObject>& Stats, const FString& Note)
	{
		if (Stats.IsValid())
		{
			OutJson.SetObjectField(Field, Stats);
		}
		else
		{
			OutJson.SetStringField(Field, Note);
		}
	}
}

bool FAGEMaterialHandler::CanHandle(const UObject& Asset) const
{
	return Asset.IsA<UMaterialInterface>();
}

void FAGEMaterialHandler::Export(const UObject& Asset, FAGEExportContext& Context, FJsonObject& OutAssetJson) const
{
	const UMaterialInterface& Material = *CastChecked<UMaterialInterface>(&Asset);
	FString Note;
	const TSharedPtr<FJsonObject> Stats = StatsJson(Material, Note);
	SetStats(OutAssetJson, TEXT("shaderStats"), Stats, Note);
	// An instance's own numbers next to its parent's, so what its overrides (static switches, say) change is plain.
	const UMaterialInstance* Instance = Cast<UMaterialInstance>(&Material);
	if (!Instance || !Instance->Parent || !Stats.IsValid())
	{
		return;
	}
	FString ParentNote;
	const TSharedPtr<FJsonObject> ParentStats = StatsJson(*Instance->Parent, ParentNote);
	SetStats(OutAssetJson, TEXT("parentShaderStats"), ParentStats, ParentNote);
	if (ParentStats.IsValid())
	{
		const TSharedRef<FJsonObject> Difference = MakeShared<FJsonObject>();
		for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : Stats->Values)
		{
			Difference->SetNumberField(Pair.Key, Pair.Value->AsNumber() - ParentStats->GetNumberField(Pair.Key));
		}
		OutAssetJson.SetObjectField(TEXT("shaderStatsMinusParent"), Difference);
	}
}
