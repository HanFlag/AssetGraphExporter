// Asset Graph Exporter

#pragma once

#include "IAGEAssetHandler.h"

/** Materials and material instances: their shader statistics as the material editor's Stats panel counts them (not a property). */
class FAGEMaterialHandler : public IAGEAssetHandler
{
public:
	virtual FName GetHandlerName() const override { return TEXT("Material"); }
	virtual int32 GetPriority() const override { return 10; }
	virtual bool CanHandle(const UObject& Asset) const override;
	virtual void Export(const UObject& Asset, FAGEExportContext& Context, FJsonObject& OutAssetJson) const override;
};
