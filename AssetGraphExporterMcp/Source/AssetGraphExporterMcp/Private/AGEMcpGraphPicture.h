// Asset Graph Exporter

#pragma once

#include "AGECapture.h"
#include "CoreMinimal.h"

namespace AGE::Mcp
{
	/** The picture with its name for the answer, or an error. */
	using FGraphPictureDone = TFunction<void(FCaptureFrame Picture, const FString& Name, const FString& Error)>;

	/**
	 * A whole graph of an asset (a Blueprint's or Anim Blueprint's graphs, state machines and states, a material's expressions, other
	 * assets' graphs) drawn off screen at 1:1 zoom, as the editor shows it, with no editor opened. GraphName is the graph's name or the
	 * end of its path ("Locomotion/Idle"); empty for an asset with one graph. A graph larger than the picture is made smaller to fit.
	 * OnDone comes a few editor frames later; false with OutError when nothing was started. Game thread, editor only.
	 */
	bool RenderGraphPicture(const FString& Asset, const FString& GraphName, FGraphPictureDone OnDone, FString& OutError);

	/** A graph picture waits for its editor frames. */
	bool IsGraphPictureRunning();
}
