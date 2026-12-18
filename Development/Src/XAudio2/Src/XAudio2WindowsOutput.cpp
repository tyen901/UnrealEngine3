#include "Engine.h"

#if _WINDOWS
#include "XAudio2WindowsOutput.h"
#pragma pack(push,8)
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <functiondiscoverykeys_devpkey.h>
#include <wrl/client.h>
#pragma pack(pop)
#include <memory>

namespace
{
	struct FTaskMemory
	{
		void operator()(void* Memory) const { CoTaskMemFree(Memory); }
	};
}

HRESULT OpenWindowsAudioOutput(UINT32 MaxSampleRate, IXAudio2** Engine, IXAudio2MasteringVoice** Voice,
	WAVEFORMATEXTENSIBLE& OutputFormat, std::wstring& EndpointName)
{
	using Microsoft::WRL::ComPtr;

	ComPtr<IMMDeviceEnumerator> Enumerator;
	HRESULT Result = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
		IID_PPV_ARGS(Enumerator.GetAddressOf()));
	if (FAILED(Result))
		return Result;

	ComPtr<IMMDevice> Endpoint;
	Result = Enumerator->GetDefaultAudioEndpoint(eRender, eConsole, Endpoint.GetAddressOf());
	if (FAILED(Result))
		return Result;

	LPWSTR EndpointId = nullptr;
	Result = Endpoint->GetId(&EndpointId);
	if (FAILED(Result))
		return Result;
	const std::unique_ptr<WCHAR, FTaskMemory> Id(EndpointId);
	EndpointName = Id.get();

	ComPtr<IPropertyStore> Properties;
	if (SUCCEEDED(Endpoint->OpenPropertyStore(STGM_READ, Properties.GetAddressOf())))
	{
		PROPVARIANT DisplayName = {};
		if (SUCCEEDED(Properties->GetValue(PKEY_Device_FriendlyName, &DisplayName)) && DisplayName.vt == VT_LPWSTR)
			EndpointName = DisplayName.pwszVal;
		PropVariantClear(&DisplayName);
	}

	ComPtr<IAudioClient> AudioClient;
	Result = Endpoint->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
		reinterpret_cast<void**>(AudioClient.GetAddressOf()));
	if (FAILED(Result))
		return Result;

	WAVEFORMATEX* MixFormat = nullptr;
	Result = AudioClient->GetMixFormat(&MixFormat);
	if (FAILED(Result))
		return Result;
	const std::unique_ptr<WAVEFORMATEX, FTaskMemory> Format(MixFormat);
	if (Format->wFormatTag != WAVE_FORMAT_EXTENSIBLE || Format->cbSize < sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX))
		return AUDCLNT_E_UNSUPPORTED_FORMAT;
	OutputFormat = *reinterpret_cast<const WAVEFORMATEXTENSIBLE*>(Format.get());
	if (OutputFormat.Format.nSamplesPerSec > MaxSampleRate)
	{
		OutputFormat.Format.nSamplesPerSec = MaxSampleRate;
		OutputFormat.Format.nAvgBytesPerSec = MaxSampleRate * OutputFormat.Format.nBlockAlign;
	}

	ComPtr<IXAudio2> NewEngine;
	Result = XAudio2Create(NewEngine.GetAddressOf(), 0, XAUDIO2_DEFAULT_PROCESSOR);
	if (FAILED(Result))
		return Result;

	IXAudio2MasteringVoice* NewVoice = nullptr;
	Result = NewEngine->CreateMasteringVoice(&NewVoice, OutputFormat.Format.nChannels,
		OutputFormat.Format.nSamplesPerSec, 0, Id.get(), nullptr, AudioCategory_GameEffects);
	if (FAILED(Result))
		return Result;

	*Voice = NewVoice;
	*Engine = NewEngine.Detach();
	return S_OK;
}
#endif
