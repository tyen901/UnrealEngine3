#pragma once

#include <cstddef>
#include <cstdint>

namespace UE3::Audio
{
enum class EFliteVoice
{
	Kal16,
	Awb,
	Rms,
	Slt,
};

struct FSpeechPCMTarget
{
	std::uint8_t*& Data;
	int& ByteCount;
	int& NumChannels;
	int& SampleRate;
	float& Duration;
};

void InitializeFlite();
}

class USoundNodeWave;

class FTextToSpeech
{
public:
	void Init();
	void CreatePCMData(USoundNodeWave* Wave);
	static bool CreatePCMData(const char* Text, UE3::Audio::EFliteVoice Voice, UE3::Audio::FSpeechPCMTarget Target,
		void* (*Allocate)(std::size_t), void (*Free)(void*));
};
