#include "Core.h"
#include "BinkMoviePlayback.h"

#include <cerrno>

FBinkMoviePlayback::FBinkMoviePlayback() = default;

FBinkMoviePlayback::~FBinkMoviePlayback() = default;

int FBinkMoviePlayback::OpenFile(const TCHAR* Filename)
{
	return Open(std::unique_ptr<FArchive>(GFileManager->CreateFileReader(Filename)));
}

int FBinkMoviePlayback::OpenMemory(void* Data, int Size)
{
	return Open(std::make_unique<FBufferReader>(Data, Size, FALSE));
}

int FBinkMoviePlayback::Open(std::unique_ptr<FArchive> Source)
{
	Close();
	if (!Source)
	{
		return -ENOENT;
	}
	const int Result = Decoder.Open(*Source, 0, Source->TotalSize());
	if (Result < 0)
	{
		return Result;
	}
	Archive = std::move(Source);
	return 0;
}

int FBinkMoviePlayback::Close()
{
	Decoder.Close();
	Archive.reset();
	DecodedFrame = {};
	DecodedFrame.Index = -1;
	WantedFrame = 1;
	RestartPending = false;
	HasStarted = false;
	Paused = false;
	return 0;
}

int FBinkMoviePlayback::FindKeyFrame(int Number, bool bPrevious) const
{
	const int Index = Decoder.FindKeyFrame(Number - 1, bPrevious);
	return Index + 1;
}

int FBinkMoviePlayback::Seek(int Number)
{
	if (Number < 1 || Number > FrameCount())
	{
		return -EINVAL;
	}
	if (Number - 1 < DecodedFrame.Index)
	{
		const int Result = Decoder.Reset();
		if (Result < 0)
		{
			return Result;
		}
		DecodedFrame = {};
		DecodedFrame.Index = -1;
	}
	WantedFrame = Number;
	RestartPending = false;
	HasStarted = false;
	return 0;
}

int FBinkMoviePlayback::DecodeFrame(FBinkAudioSink* Audio)
{
	if (RestartPending)
	{
		int Result = Decoder.Reset();
		if (Result < 0)
		{
			return Result;
		}
		DecodedFrame = {};
		DecodedFrame.Index = -1;
		if (Audio)
		{
			Result = Audio->ResetPlayback();
			if (Result < 0)
			{
				return Result;
			}
		}
		RestartPending = false;
	}
	if (!HasStarted)
	{
		ClockBaseFrame = WantedFrame;
		StartedAt = appSeconds();
		PausedAt = StartedAt;
		HasStarted = true;
	}
	const int RequestedIndex = WantedFrame - 1;
	while (DecodedFrame.Index < RequestedIndex)
	{
		const bool bDecodeRequestedFrame = DecodedFrame.Index == RequestedIndex - 1;
		const int Result = Decoder.Decode(DecodedFrame, bDecodeRequestedFrame ? Audio : nullptr);
		if (Result <= 0)
		{
			return Result;
		}
	}
	return 1;
}

void FBinkMoviePlayback::AdvanceFrame(bool bLoop)
{
	if (bLoop && WantedFrame == FrameCount())
	{
		// Keep the tail frame on screen for its full interval before resetting video and PCM.
		StartedAt += (WantedFrame + 1 - ClockBaseFrame) * SecondsPerFrame();
		ClockBaseFrame = 1;
		WantedFrame = 1;
		RestartPending = true;
	}
	else
	{
		++WantedFrame;
	}
}

bool FBinkMoviePlayback::IsFramePending() const
{
	return HasStarted && !Paused &&
		appSeconds() - StartedAt < (WantedFrame - ClockBaseFrame) * SecondsPerFrame();
}

bool FBinkMoviePlayback::ShouldCatchUp() const
{
	return HasStarted && !Paused && WantedFrame < FrameCount() &&
		appSeconds() - StartedAt >= (WantedFrame + 1 - ClockBaseFrame) * SecondsPerFrame();
}

void FBinkMoviePlayback::SetPaused(bool InPaused)
{
	if (InPaused == Paused)
	{
		return;
	}
	const double Now = appSeconds();
	if (InPaused)
	{
		PausedAt = Now;
	}
	else
	{
		StartedAt += Now - PausedAt;
	}
	Paused = InPaused;
}
