#pragma once

#include "BinkMovieDecoder.h"

class FBinkMoviePlayback
{
public:
	FBinkMoviePlayback();
	~FBinkMoviePlayback();

	int OpenFile(const wchar_t* Filename);
	int OpenMemory(void* Data, int Size);
	int Close();

	int Width() const { return Decoder.Width(); }
	int Height() const { return Decoder.Height(); }
	int FrameCount() const { return static_cast<int>(Decoder.FrameCount()); }
	double SecondsPerFrame() const { return Decoder.SecondsPerFrame(); }
	int WholeFramesPerSecond() const { return Decoder.WholeFramesPerSecond(); }
	std::span<const int> AudioTrackIDs() const { return Decoder.AudioTrackIDs(); }
	int SelectAudioTracks(std::span<const int> TrackIDs) { return Decoder.SelectAudioTracks(TrackIDs); }

	int FindKeyFrame(int Number, bool bPrevious) const;
	int Seek(int Number);
	int DecodeFrame(FBinkAudioSink* Audio);
	void AdvanceFrame(bool bLoop = false);
	bool IsFramePending() const;
	bool ShouldCatchUp() const;
	void SetPaused(bool Paused);
	bool IsPaused() const { return Paused; }

	int FrameNumber() const { return WantedFrame; }
	const FBinkVideoFrame& Video() const { return DecodedFrame; }

private:
	int Open(std::unique_ptr<FArchive> Source);

	std::unique_ptr<FArchive> Archive;
	FBinkMovieDecoder Decoder;
	FBinkVideoFrame DecodedFrame{};
	int WantedFrame = 1;
	int ClockBaseFrame = 1;
	double StartedAt = 0;
	double PausedAt = 0;
	bool RestartPending = false;
	bool HasStarted = false;
	bool Paused = false;
};
