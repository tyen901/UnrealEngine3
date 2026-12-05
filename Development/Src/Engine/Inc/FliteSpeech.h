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

using FSpeechAllocate = void* (*)(std::size_t);
using FSpeechFree = void (*)(void*);
constexpr int SpeechSampleRate = 11025;

bool CopySpeechPCM(const std::int16_t* Samples, int SampleCount, FSpeechPCMTarget Target,
	FSpeechAllocate Allocate, FSpeechFree Free);

enum class ESpeechResult { Synthesized, NoVoice, Failed };
ESpeechResult SynthesizeWindowsSpeech(const wchar_t* Locale, const wchar_t* Text, bool Female, FSpeechPCMTarget Target,
	FSpeechAllocate Allocate, FSpeechFree Free);
}

class USoundNodeWave;

class FTextToSpeech
{
public:
	void Init();
	void CreatePCMData(USoundNodeWave* Wave);
	static bool CreatePCMData(const char* Text, UE3::Audio::EFliteVoice Voice, UE3::Audio::FSpeechPCMTarget Target,
		UE3::Audio::FSpeechAllocate Allocate, UE3::Audio::FSpeechFree Free);
private:
	const wchar_t* VoiceLocale = nullptr;
};
