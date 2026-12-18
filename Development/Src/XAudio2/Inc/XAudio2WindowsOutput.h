#pragma once

#pragma pack(push,8)
#include <xaudio2.h>
#pragma pack(pop)
#include <string>

HRESULT OpenWindowsAudioOutput(UINT32 MaxSampleRate, IXAudio2** Engine, IXAudio2MasteringVoice** Voice,
	WAVEFORMATEXTENSIBLE& OutputFormat, std::wstring& EndpointName);
