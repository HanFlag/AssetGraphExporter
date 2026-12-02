// Asset Graph Exporter

#include "AGEBlueprintHandler.h"
#include "AGECustomizableObjectHandler.h"
#include "AGEHandlerRegistry.h"
#include "AGELog.h"
#include "AGEMaterialHandler.h"
#include "AGESkeletonHandler.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogAssetGraphExporter);

class FAssetGraphExporterModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		FAGEHandlerRegistry::Get().Register(MakeShared<FAGEBlueprintHandler>());
		FAGEHandlerRegistry::Get().Register(MakeShared<FAGEAnimBlueprintHandler>());
		FAGEHandlerRegistry::Get().Register(MakeShared<FAGESkeletonHandler>());
		FAGEHandlerRegistry::Get().Register(MakeShared<FAGECustomizableObjectHandler>());
		FAGEHandlerRegistry::Get().Register(MakeShared<FAGEMaterialHandler>());
	}

	virtual void ShutdownModule() override
	{
		FAGEHandlerRegistry::Get().Unregister(TEXT("Blueprint"));
		FAGEHandlerRegistry::Get().Unregister(TEXT("AnimBlueprint"));
		FAGEHandlerRegistry::Get().Unregister(TEXT("Skeleton"));
		FAGEHandlerRegistry::Get().Unregister(TEXT("CustomizableObject"));
		FAGEHandlerRegistry::Get().Unregister(TEXT("Material"));
	}
};

IMPLEMENT_MODULE(FAssetGraphExporterModule, AssetGraphExporter)
