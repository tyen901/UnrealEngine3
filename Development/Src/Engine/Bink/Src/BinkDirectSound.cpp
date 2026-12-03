#include "Core.h"
#include "BinkDirectSound.h"

#include <mmsystem.h>
#include <dsound.h>

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <memory>
#include <vector>

namespace
{
struct FComRelease
{
	template<typename T>
	void operator()(T* Interface) const
	{
		Interface->Release();
	}
};

using FSoundDevice = std::unique_ptr<IDirectSound, FComRelease>;
using FSoundBuffer = std::unique_ptr<IDirectSoundBuffer, FComRelease>;

struct FTrack
{
	int TrackID;
	FSoundBuffer Buffer;
	std::int64_t OriginSample;
	std::int64_t BytesPlayed = 0;
	DWORD BufferBytes;
	DWORD LastPlayCursor = 0;
	bool IsPlaying = false;
};

static void ApplyMix(IDirectSoundBuffer& Buffer, const FBinkTrackMix& Mix)
{
	const LONG Volume = Mix.Volume > 0.0f
		? std::clamp<LONG>(static_cast<LONG>(2000.0f * std::log10(Mix.Volume)), DSBVOLUME_MIN, DSBVOLUME_MAX)
		: DSBVOLUME_MIN;
	Buffer.SetVolume(Volume);
	Buffer.SetPan(Mix.Pan);
}

static int Start(FTrack& Track)
{
	if (FAILED(Track.Buffer->Play(0, 0, DSBPLAY_LOOPING)))
	{
		return -EIO;
	}
	Track.IsPlaying = true;
	return 0;
}
}

struct FBinkDirectSound::FState
{
	FSoundDevice Device;
	std::vector<FTrack> Tracks;
	std::vector<FBinkTrackMix> Mix;
	bool IsPaused = true;
};

FBinkDirectSound::FBinkDirectSound() = default;
FBinkDirectSound::~FBinkDirectSound() = default;

int FBinkDirectSound::Open(void* Window)
{
	Close();
	auto Candidate = std::make_unique<FState>();
	IDirectSound* Device = nullptr;
	if (FAILED(DirectSoundCreate(nullptr, &Device, nullptr)))
	{
		return -EIO;
	}
	Candidate->Device.reset(Device);
	if (FAILED(Device->SetCooperativeLevel(static_cast<HWND>(Window), DSSCL_NORMAL)))
	{
		return -EIO;
	}
	State = std::move(Candidate);
	return 0;
}

void FBinkDirectSound::Close()
{
	State.reset();
}

void FBinkDirectSound::SetMix(std::span<const FBinkTrackMix> Mix)
{
	State->Mix.assign(Mix.begin(), Mix.end());
	for (const FBinkTrackMix& Settings : State->Mix)
	{
		for (const FTrack& Track : State->Tracks)
		{
			if (Track.TrackID == Settings.TrackID)
			{
				ApplyMix(*Track.Buffer, Settings);
				break;
			}
		}
	}
}

int FBinkDirectSound::SetPaused(bool Paused)
{
	if (Paused == State->IsPaused)
	{
		return 0;
	}
	for (FTrack& Track : State->Tracks)
	{
		if (Paused)
		{
			if (FAILED(Track.Buffer->Stop()))
			{
				return -EIO;
			}
			Track.IsPlaying = false;
		}
		else
		{
			const int Result = Start(Track);
			if (Result < 0)
			{
				return Result;
			}
		}
	}
	State->IsPaused = Paused;
	return 0;
}

int FBinkDirectSound::ResetPlayback()
{
	int Result = 0;
	for (FTrack& Track : State->Tracks)
	{
		if (FAILED(Track.Buffer->Stop()))
		{
			Result = -EIO;
		}
	}
	State->Tracks.clear();
	return Result;
}

int FBinkDirectSound::Queue(const FBinkAudioBlock& Block)
{
	auto Mixer = std::find_if(State->Mix.begin(), State->Mix.end(), [&](const auto& Value)
	{
		return Value.TrackID == Block.TrackID;
	});
	if (Mixer == State->Mix.end())
	{
		return -EINVAL;
	}
	const WORD BytesPerFrame = static_cast<WORD>(Block.Channels * sizeof(std::int16_t));
	auto TrackIt = std::find_if(State->Tracks.begin(), State->Tracks.end(), [&](const auto& Value)
	{
		return Value.TrackID == Block.TrackID;
	});
	const bool NewTrack = TrackIt == State->Tracks.end();
	if (NewTrack)
	{
		WAVEFORMATEX Format = {};
		Format.wFormatTag = WAVE_FORMAT_PCM;
		Format.nChannels = static_cast<WORD>(Block.Channels);
		Format.nSamplesPerSec = static_cast<DWORD>(Block.SampleRate);
		Format.wBitsPerSample = 8 * sizeof(std::int16_t);
		Format.nBlockAlign = BytesPerFrame;
		Format.nAvgBytesPerSec = Format.nSamplesPerSec * Format.nBlockAlign;

		DSBUFFERDESC Desc = {};
		Desc.dwSize = sizeof(Desc);
		Desc.dwFlags = DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN;
		Desc.dwBufferBytes = Format.nAvgBytesPerSec;
		Desc.lpwfxFormat = &Format;
		IDirectSoundBuffer* Buffer = nullptr;
		if (FAILED(State->Device->CreateSoundBuffer(&Desc, &Buffer, nullptr)))
		{
			return -EIO;
		}

		FSoundBuffer Candidate(Buffer);
		void* Clear = nullptr;
		DWORD ClearBytes = 0;
		if (FAILED(Buffer->Lock(0, 0, &Clear, &ClearBytes, nullptr, nullptr, DSBLOCK_ENTIREBUFFER)))
		{
			return -EIO;
		}
		appMemzero(Clear, ClearBytes);
		if (FAILED(Buffer->Unlock(Clear, ClearBytes, nullptr, 0)))
		{
			return -EIO;
		}
		ApplyMix(*Buffer, *Mixer);
		State->Tracks.push_back({Block.TrackID, std::move(Candidate), Block.FirstSample, 0, Desc.dwBufferBytes});
		TrackIt = State->Tracks.end() - 1;
	}
	FTrack& Track = *TrackIt;

	std::int64_t Offset = (Block.FirstSample - Track.OriginSample) * BytesPerFrame;
	auto Bytes = std::as_bytes(Block.Samples);
	if (Offset < 0 || Bytes.size() > Track.BufferBytes)
	{
		return -ERANGE;
	}
	if (Track.IsPlaying)
	{
		DWORD PlayCursor = 0;
		DWORD WriteCursor = 0;
		if (FAILED(Track.Buffer->GetCurrentPosition(&PlayCursor, &WriteCursor)))
		{
			return -EIO;
		}
		Track.BytesPlayed += (PlayCursor + Track.BufferBytes - Track.LastPlayCursor) % Track.BufferBytes;
		Track.LastPlayCursor = PlayCursor;
		const auto SafeOffset = Track.BytesPlayed + (WriteCursor + Track.BufferBytes - PlayCursor) % Track.BufferBytes;
		if (Offset < SafeOffset)
		{
			const auto Missed = static_cast<std::size_t>(SafeOffset - Offset);
			const auto Skip = (Missed + BytesPerFrame - 1) / BytesPerFrame * BytesPerFrame;
			if (Skip >= Bytes.size())
			{
				return 0;
			}
			Bytes = Bytes.subspan(Skip);
			Offset += Skip;
		}
	}
	if (Offset + static_cast<std::int64_t>(Bytes.size()) > Track.BytesPlayed + Track.BufferBytes)
	{
		return -EAGAIN;
	}

	void* First = nullptr;
	void* Second = nullptr;
	DWORD FirstBytes = 0;
	DWORD SecondBytes = 0;
	if (FAILED(Track.Buffer->Lock(static_cast<DWORD>(Offset % Track.BufferBytes), static_cast<DWORD>(Bytes.size()),
		&First, &FirstBytes, &Second, &SecondBytes, 0)))
	{
		return -EIO;
	}
	if (FirstBytes)
	{
		appMemcpy(First, Bytes.data(), FirstBytes);
	}
	if (SecondBytes)
	{
		appMemcpy(Second, Bytes.data() + FirstBytes, SecondBytes);
	}
	if (FAILED(Track.Buffer->Unlock(First, FirstBytes, Second, SecondBytes)))
	{
		return -EIO;
	}
	return NewTrack && !State->IsPaused ? Start(Track) : 0;
}
