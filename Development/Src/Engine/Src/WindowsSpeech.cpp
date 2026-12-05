#include "FliteSpeech.h"

#include <windows.h>
#include <sapi.h>
#include <sperror.h>
#include <wrl/client.h>
#include <cwchar>
#include <limits>

namespace UE3::Audio
{
namespace
{
using Microsoft::WRL::ComPtr;

struct FComApartment
{
	const HRESULT Result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	~FComApartment()
	{
		if (SUCCEEDED(Result))
		{
			CoUninitialize();
		}
	}
};

HRESULT FindVoice(LANGID Language, bool Female, ComPtr<ISpObjectToken>& Selected)
{
	ComPtr<ISpObjectTokenCategory> Category;
	HRESULT Result = CoCreateInstance(CLSID_SpObjectTokenCategory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&Category));
	if (FAILED(Result))
	{
		return Result;
	}
	Result = Category->SetId(SPCAT_VOICES, FALSE);
	if (FAILED(Result))
	{
		return Result;
	}
	ComPtr<IEnumSpObjectTokens> Voices;
	Result = Category->EnumTokens(nullptr, Female ? L"Gender=Female" : L"Gender=Male", &Voices);
	if (FAILED(Result))
	{
		return Result;
	}

	ComPtr<ISpObjectToken> Voice;
	while ((Result = Voices->Next(1, Voice.ReleaseAndGetAddressOf(), nullptr)) == S_OK)
	{
		ComPtr<ISpDataKey> Attributes;
		wchar_t* Languages = nullptr;
		if (FAILED(Voice->OpenKey(SPTOKENKEY_ATTRIBUTES, &Attributes)) ||
			FAILED(Attributes->GetStringValue(L"Language", &Languages)))
		{
			continue;
		}
		bool Exact = false;
		const wchar_t* Start = Languages;
		while (*Start)
		{
			wchar_t* End;
			const unsigned long Id = std::wcstoul(Start, &End, 16);
			if (End == Start || (*End && *End != L';'))
			{
				break;
			}
			if (Id == Language)
			{
				Exact = true;
				Selected = Voice;
				break;
			}
			if (!Selected && PRIMARYLANGID(Id) == PRIMARYLANGID(Language))
			{
				Selected = Voice;
			}
			Start = *End ? End + 1 : End;
		}
		CoTaskMemFree(Languages);
		if (Exact)
		{
			return S_OK;
		}
	}
	return FAILED(Result) ? Result : Selected ? S_OK : S_FALSE;
}
}

ESpeechResult SynthesizeWindowsSpeech(const wchar_t* Locale, const wchar_t* Text, bool Female, FSpeechPCMTarget Target,
	FSpeechAllocate Allocate, FSpeechFree Free)
{
	FComApartment Apartment;
	if (FAILED(Apartment.Result) && Apartment.Result != RPC_E_CHANGED_MODE)
	{
		return ESpeechResult::Failed;
	}

	ComPtr<ISpObjectToken> Token;
	const HRESULT Match = FindVoice(LANGIDFROMLCID(LocaleNameToLCID(Locale, 0)), Female, Token);
	if (Match == S_FALSE || Match == SPERR_NOT_FOUND || Match == REGDB_E_CLASSNOTREG ||
		Match == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND))
	{
		return ESpeechResult::NoVoice;
	}
	ComPtr<ISpVoice> Voice;
	ComPtr<IStream> Memory;
	ComPtr<ISpStream> Stream;
	const WAVEFORMATEX Format = {WAVE_FORMAT_PCM, 1, SpeechSampleRate, SpeechSampleRate * 2, 2, 16, 0};
	if (FAILED(Match) ||
		FAILED(CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&Voice))) ||
		FAILED(Voice->SetVoice(Token.Get())) ||
		FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &Memory)) ||
		FAILED(CoCreateInstance(CLSID_SpStream, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&Stream))) ||
		FAILED(Stream->SetBaseStream(Memory.Get(), SPDFID_WaveFormatEx, &Format)) ||
		FAILED(Voice->SetOutput(Stream.Get(), FALSE)) ||
		FAILED(Voice->Speak(Text, SPF_IS_NOT_XML, nullptr)))
	{
		return ESpeechResult::Failed;
	}
	STATSTG Stat = {};
	HGLOBAL Buffer = nullptr;
	if (FAILED(Memory->Stat(&Stat, STATFLAG_NONAME)) || !Stat.cbSize.QuadPart ||
		Stat.cbSize.QuadPart > (std::numeric_limits<int>::max)() || Stat.cbSize.QuadPart % sizeof(std::int16_t) ||
		FAILED(GetHGlobalFromStream(Memory.Get(), &Buffer)))
	{
		return ESpeechResult::Failed;
	}
	const auto* Samples = static_cast<const std::int16_t*>(GlobalLock(Buffer));
	if (!Samples)
	{
		return ESpeechResult::Failed;
	}
	const bool Stored = CopySpeechPCM(Samples, static_cast<int>(Stat.cbSize.LowPart / sizeof(*Samples)), Target, Allocate, Free);
	GlobalUnlock(Buffer);
	return Stored ? ESpeechResult::Synthesized : ESpeechResult::Failed;
}
}
