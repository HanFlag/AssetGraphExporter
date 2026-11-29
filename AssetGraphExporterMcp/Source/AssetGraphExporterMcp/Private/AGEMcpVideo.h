// Asset Graph Exporter

#pragma once

#include "AGECapture.h"
#include "CoreMinimal.h"
#include "Templates/PimplPtr.h"

namespace AGE::Mcp
{
	/**
	 * An H.264 video in an mp4 file, written a frame at a time with the encoder that comes with Windows (Media Foundation), so nothing has
	 * to be installed. A video not closed, or one that failed, is deleted. Same thread throughout.
	 */
	class FMp4Writer
	{
	public:
		/** FrameSeconds: about how far apart the frames are, for the bit rate. False with the reason on other platforms or when Windows has no encoder. */
		bool Open(const FString& Path, int32 Width, int32 Height, double FrameSeconds, FString& OutError);
		/** The frame, of the size given to Open, shown from Seconds for Duration (video time). */
		bool Add(const FCaptureFrame& Frame, double Seconds, double Duration, FString& OutError);
		bool Close(FString& OutError);

	private:
		struct FImpl;
		TPimplPtr<FImpl> Impl;
	};
}
