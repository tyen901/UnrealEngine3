#pragma once

#include "../FaceFX/RetailFaceFXArchive.h"

class UFaceFXAsset;
class UFaceFXAnimSet;

namespace UE3::FaceFX
{
const FActor* GetRetailActor(const UFaceFXAsset& Asset);
void InvalidateBoneLinks(UFaceFXAsset& Asset);
const FAnimSet* GetRetailAnimSet(const UFaceFXAnimSet& Asset);
const FAnim* FindRetailAnim(const UFaceFXAsset& Asset, const FActor& Actor,
	std::string_view Group, std::string_view Name, UFaceFXAnimSet*& AnimSet);
}

namespace UE3::FaceFX
{
template<typename T, typename Read>
void SerializeRetailFaceFX(UObject& Owner, FArchive& Ar, TArray<BYTE>& Bytes, TArray<BYTE>& Session,
	FPointer& Data, INT& LoadErrors, Read ReadArchive)
{
	if (Ar.IsLoading() || Ar.IsSaving() || Ar.IsCountingMemory())
	{
		Ar << Bytes;
		Ar << Session;
	}
	if (!Ar.IsLoading())
	{
		return;
	}
	delete static_cast<T*>(Data);
	Data = NULL;
	if (Ar.IsError() || !Bytes.Num())
	{
		return;
	}
	T* Parsed = new T;
	FArchiveError Error;
	if (ReadArchive({Bytes.GetData(), static_cast<std::size_t>(Bytes.Num())}, *Parsed, Error))
	{
		Data = Parsed;
	}
	else
	{
		++LoadErrors;
		warnf(TEXT("FaceFX %s at byte %u: %s"), *Owner.GetPathName(), static_cast<UINT>(Error.Offset), ANSI_TO_TCHAR(Error.Message));
		delete Parsed;
	}
}
}
