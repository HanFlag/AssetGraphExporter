// Asset Graph Exporter

#pragma once

#include "CoreMinimal.h"
#include "Templates/PimplPtr.h"

/** Pictures of the editor, for tools that other plugins add to the same MCP server. */
namespace AGE::Mcp
{
	struct FCaptureFrame
	{
		/** Rows from the top, opaque. */
		TArray<FColor> Pixels;
		int32 Width = 0;
		int32 Height = 0;
		/** When it was taken, on the clock of whoever took it. */
		double Seconds = 0.0;
	};

	/** A picture of the level viewport as it is now (the game, while Play In Editor runs in it), made to fit into LongSide. Game thread. */
	ASSETGRAPHEXPORTERMCP_API bool CaptureLevelViewport(int32 LongSide, FCaptureFrame& OutFrame, FString& OutError);

	/**
	 * Writes frames of one size into a new folder under the project's Saved/AGE/Captures. One frame: capture.png. Several: as FCaptureRecording
	 * does, each frame shown for FrameSeconds. OutLines gets what was written; OutJpeg, when given, the picture to look at (the frame fitted
	 * into LongSide, or the sheet).
	 */
	ASSETGRAPHEXPORTERMCP_API void WriteCaptureFrames(const TArray<FCaptureFrame>& Frames, double FrameSeconds, int32 LongSide, TArray<FString>& OutLines, TArray64<uint8>* OutJpeg);

	/**
	 * Pictures taken over time, written as they come into a new folder under the project's Saved/AGE/Captures. capture.mp4 (Windows) has
	 * a steady FrameSeconds a frame, and each frame shows the newest picture taken by then (one repeated when they come slower, the earlier
	 * left out when two fall into one frame), so the video plays at the speed they were taken. Only an even spread of at most 60 stays in
	 * memory, for sheet.jpg (those in one picture), capture.gif and frame_NNN.png (NNN: the picture's place among them all), so a
	 * recording can be longer than memory would hold. A single picture is written as capture.png instead. Game thread.
	 */
	class ASSETGRAPHEXPORTERMCP_API FCaptureRecording
	{
	public:
		/** FrameSeconds: the video's frame time, about how far apart the pictures are asked to be. */
		explicit FCaptureRecording(double FrameSeconds);
		/** Seconds must grow from picture to picture. A picture of another size than the first is resized to it. */
		void Add(FCaptureFrame Frame);
		/** Each added picture's Seconds, in order. */
		const TArray<double>& Times() const;
		/** Where the files go, made with the first picture: for files of the caller's own beside the video. */
		const FString& Folder() const;
		/** Writes the rest. OutLines gets what was written; OutJpeg, when given, the picture to look at. */
		void Finish(TArray<FString>& OutLines, TArray64<uint8>* OutJpeg);

	private:
		struct FImpl;
		TPimplPtr<FImpl> Impl;
	};
}
