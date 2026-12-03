#pragma once

#include "BinkMovieDecoder.h"

struct FBinkTrackMix
{
	int TrackID;
	float Volume;
	int Pan;
};

class FBinkDirectSound final : public FBinkAudioSink
{
public:
	FBinkDirectSound();
	~FBinkDirectSound() override;

	int Open(void* Window);
	void Close();
	void SetMix(std::span<const FBinkTrackMix> Mix);
	int SetPaused(bool Paused);
	int ResetPlayback() override;
	int Queue(const FBinkAudioBlock& Block) override;

private:
	struct FState;
	std::unique_ptr<FState> State;
};
