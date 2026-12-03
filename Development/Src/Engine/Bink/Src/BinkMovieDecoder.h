#pragma once

#include <cstdint>
#include <memory>
#include <span>

class FArchive;

struct FBinkVideoFrame
{
	const std::uint8_t* Planes[4];
	int Stride[4];
	int Width;
	int Height;
	std::int64_t Index;
};

struct FBinkAudioBlock
{
	int TrackID;
	int SampleRate;
	int Channels;
	std::int64_t FirstSample;
	std::span<const std::int16_t> Samples;
};

class FBinkAudioSink
{
public:
	virtual ~FBinkAudioSink() = default;
	virtual int ResetPlayback() = 0;
	virtual int Queue(const FBinkAudioBlock& Block) = 0;
};

class FBinkMovieDecoder
{
public:
	FBinkMovieDecoder();
	~FBinkMovieDecoder();

	int Open(FArchive& Source, int Offset, int Length);
	void Close();

	int Width() const;
	int Height() const;
	std::int64_t FrameCount() const;
	double SecondsPerFrame() const;
	int WholeFramesPerSecond() const;
	std::span<const int> AudioTrackIDs() const;
	int FindKeyFrame(int Index, bool bPrevious) const;

	int SelectAudioTracks(std::span<const int> TrackIDs);
	int Reset();

	// Returns one for a frame, zero at end of stream or a negative FFmpeg error.
	// Frame planes remain valid until the next decode, reset or close.
	int Decode(FBinkVideoFrame& Frame, FBinkAudioSink* Audio);

private:
	struct FState;
	std::unique_ptr<FState> State;
};
