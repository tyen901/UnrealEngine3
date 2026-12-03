/*=============================================================================
	UnArchiveString.cpp: Core FString archive serialization.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/
#include "Core.h"
#include "UnArcMemory.h"

FArchive& operator<<( FArchive& Ar, FString& A )
{
	if (Ar.IsLoading())
	{
		INT SaveNum;
		Ar << SaveNum;
		if (Ar.GetError())
			return Ar;
		const INT MaxUnits = Ar.GetMaxSerializeSize();
		const INT End = Ar.TotalSize();
		const INT Pos = Ar.Tell();
		const auto MaxBytes = static_cast<std::size_t>(Pos >= 0 && End >= Pos ? End - Pos : MAXINT);
		const auto Layout = UE3::Core::Detail::GetFStringArchiveLayout(SaveNum, MaxBytes,
			static_cast<std::size_t>(MaxUnits > 0 ? MaxUnits : MAXINT));
		if (!Layout)
		{
			Ar.ArIsError = Ar.ArIsCriticalError = TRUE;
			return Ar;
		}

		std::vector<std::byte> Payload(Layout->NumBytes());
		if (!Payload.empty())
			Ar.Serialize(Payload.data(), static_cast<INT>(Payload.size()));
		if (Ar.GetError())
			return Ar;
		const auto Value = UE3::Core::Detail::DecodeArchiveString(*Layout, Payload);
		if (!Value)
		{
			Ar.ArIsError = Ar.ArIsCriticalError = TRUE;
			return Ar;
		}
		A.Empty();
		if (!Value->empty())
		{
			A.ArrayMax = A.ArrayNum = static_cast<INT>(Value->size() + 1);
			A.AllocatorInstance.ResizeAllocation(0, A.ArrayMax, sizeof(TCHAR));
			for (INT Index = 0; Index < A.Num(); ++Index)
				A(Index) = static_cast<TCHAR>(Value->c_str()[Index]);
		}
	}
	else
	{
		std::u16string Text;
		if (A.Num() > 1)
		{
			Text.resize(static_cast<std::size_t>(A.Num() - 1));
			for (INT Index = 0; Index + 1 < A.Num(); ++Index)
				Text[static_cast<std::size_t>(Index)] = static_cast<char16_t>(A(Index));
		}
		auto Payload = UE3::Core::Detail::EncodeArchiveString(Text,
			Ar.IsForcingUnicode() || !appIsPureAnsi(*A));
		if (!Payload)
		{
			Ar.ArIsError = Ar.ArIsCriticalError = TRUE;
			return Ar;
		}
		INT SaveNum = Payload->SignedNum;
		Ar << SaveNum;
		A.CountBytes(Ar);
		if (!Payload->Bytes.empty())
			Ar.Serialize(Payload->Bytes.data(), static_cast<INT>(Payload->Bytes.size()));
	}
	return Ar;
}
