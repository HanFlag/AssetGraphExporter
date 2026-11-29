// Asset Graph Exporter

#pragma once

#include "CoreMinimal.h"

/** What Live Coding left in the running editor, for other plugins. */
namespace AGE::Mcp
{
	/**
	 * True once a Live Coding patch changed UCLASS/USTRUCT layouts while re-instancing was off, until the editor restarts:
	 * objects of those types may hold wrong values, so saving them could write those values.
	 */
	ASSETGRAPHEXPORTERMCP_API bool HasIgnoredLiveCodingLayoutChange();

	/** Project headers (.h under the Source folders of the project and its plugins) written since the editor started, relative to the project folder, sorted. */
	ASSETGRAPHEXPORTERMCP_API TArray<FString> ProjectHeadersChangedSinceStart();

	/** When a console command of this name exists (the editing plugin adds it), the layout warning offers a button that runs it. */
	inline constexpr const TCHAR* RebuildAndRestartCommand = TEXT("AGE.RebuildAndRestart");
}
