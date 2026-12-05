#include "FliteSpeech.h"

#pragma pack(push,8)
#include <flite.h>
#pragma pack(pop)

#include <array>
#include <cstring>
#include <limits>
#include <memory>

extern "C"
{
cst_voice* register_cmu_us_kal16(const char* VoiceDirectory);
cst_voice* register_cmu_us_awb(const char* VoiceDirectory);
cst_voice* register_cmu_us_rms(const char* VoiceDirectory);
cst_voice* register_cmu_us_slt(const char* VoiceDirectory);
void unregister_cmu_us_kal16(cst_voice* Voice);
void unregister_cmu_us_awb(cst_voice* Voice);
void unregister_cmu_us_rms(cst_voice* Voice);
void unregister_cmu_us_slt(cst_voice* Voice);
}

namespace UE3::Audio
{
namespace
{
constexpr int SpeechChannels = 1;

struct FFliteVoices
{
	using FReleaseVoice = void (*)(cst_voice*);
	using FVoice = std::unique_ptr<cst_voice, FReleaseVoice>;

	static std::array<FVoice, 4> Register()
	{
		flite_init();
		return {{
			{register_cmu_us_kal16(nullptr), unregister_cmu_us_kal16},
			{register_cmu_us_awb(nullptr), unregister_cmu_us_awb},
			{register_cmu_us_rms(nullptr), unregister_cmu_us_rms},
			{register_cmu_us_slt(nullptr), unregister_cmu_us_slt},
		}};
	}

	const std::array<FVoice, 4> Voices = Register();
};

const FFliteVoices& GetVoices()
{
	static const FFliteVoices Voices;
	return Voices;
}
}

void InitializeFlite()
{
	(void)GetVoices();
}

bool CopySpeechPCM(const std::int16_t* Samples, int SampleCount, FSpeechPCMTarget Target,
	FSpeechAllocate Allocate, FSpeechFree Free)
{
	if (!Samples || SampleCount <= 0 || SampleCount > (std::numeric_limits<int>::max)() / int(sizeof(*Samples)))
	{
		return false;
	}
	const int ByteCount = SampleCount * sizeof(*Samples);
	auto* Data = static_cast<std::uint8_t*>(Allocate(ByteCount));
	if (!Data)
	{
		return false;
	}

	std::memcpy(Data, Samples, ByteCount);
	if (Target.Data)
	{
		Free(Target.Data);
	}
	Target.Data = Data;
	Target.ByteCount = ByteCount;
	Target.NumChannels = SpeechChannels;
	Target.SampleRate = SpeechSampleRate;
	Target.Duration = static_cast<float>(SampleCount) / SpeechSampleRate;
	return true;
}
}

bool FTextToSpeech::CreatePCMData(const char* Text, UE3::Audio::EFliteVoice Voice, UE3::Audio::FSpeechPCMTarget Target,
	void* (*Allocate)(std::size_t), void (*Free)(void*))
{
	using namespace UE3::Audio;
	static_assert(sizeof(short) == sizeof(std::int16_t));
	if (!Text || !*Text)
	{
		return false;
	}

	const auto& Voices = GetVoices().Voices;
	auto* SelectedVoice = Voices[static_cast<std::size_t>(Voice)].get();
	if (!SelectedVoice)
	{
		return false;
	}
	std::unique_ptr<cst_wave, decltype(&delete_wave)> Speech(flite_text_to_wave(Text, SelectedVoice), delete_wave);
	if (!Speech || Speech->num_channels != SpeechChannels || Speech->sample_rate <= 0 || Speech->num_samples <= 0)
	{
		return false;
	}

	cst_wave_resample(Speech.get(), SpeechSampleRate);
	return Speech->sample_rate == SpeechSampleRate && CopySpeechPCM(Speech->samples, Speech->num_samples, Target, Allocate, Free);
}
