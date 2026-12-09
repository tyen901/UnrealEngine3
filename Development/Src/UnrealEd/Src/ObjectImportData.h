// Typed object references and inline records shared by the editable UE3 text readers.
#pragma once
#include "../../WinDrv/Inc/PreWindowsApi.h"
#include <windows.h>
#include <wincrypt.h>
#include "../../WinDrv/Inc/PostWindowsApi.h"

namespace UE3::MapText
{
struct FReference
{
	FString Class, Path;
	FReference() {}
	UBOOL Read(const TCHAR* Line)
	{
		return Parse(Line, TEXT("Class="), Class) && Parse(Line, TEXT("Path="), Path);
	}
	UObject* Resolve(UPackage* AuthoredMap = NULL) const
	{
		UClass* Type = FindObject<UClass>(ANY_PACKAGE, *Class);
		if (!Type) return NULL;
		UObject* Value = UObject::StaticFindObject(Type, ANY_PACKAGE, *Path, TRUE);
		// Never load the source map to fix a missed local identity.
		if (!Value && AuthoredMap && Path != AuthoredMap->GetName() && !Path.StartsWith(AuthoredMap->GetName() + TEXT(".")))
			Value = UObject::StaticLoadObject(Type, NULL, *Path, NULL, LOAD_NoWarn, NULL);
		return Value && Value->GetClass() == Type && !(Value->GetOutermost()->PackageFlags & PKG_Cooked) ? Value : NULL;
	}
};

struct FBakedData
{
	FReference Owner;
	TArray<FReference> References;
	TArray<BYTE> Bytes;
	INT HasStack = 0;

	UBOOL Read(const TCHAR* Header, const TCHAR*& Text, const TCHAR* EndTag = TEXT("BakedData"))
	{
		INT Size = 0;
		Parse(Header, TEXT("HasStack="), HasStack);
		if (!Owner.Read(Header) || !Parse(Header, TEXT("Bytes="), Size) || Size <= 0)
			return FALSE;
		FString Line;
		while (ParseLine(&Text, Line, TRUE))
		{
			const TCHAR* Str = *Line;
			if (GetEND(&Str, EndTag))
				return Bytes.Num() == Size;
			if (ParseCommand(&Str, TEXT("Ref")))
			{
				if (!(new(References) FReference)->Read(Str))
					return FALSE;
			}
			else if (ParseCommand(&Str, TEXT("Data")))
			{
				while (*Str == ' ' || *Str == '\t') ++Str;
				DWORD N = 0;
				if (!CryptStringToBinaryW(Str, 0, CRYPT_STRING_BASE64, NULL, &N, NULL, NULL) || !N || N > DWORD(Size - Bytes.Num()))
					return FALSE;
				const INT Start = Bytes.Add(N);
				if (!CryptStringToBinaryW(Str, 0, CRYPT_STRING_BASE64, &Bytes(Start), &N, NULL, NULL))
					return FALSE;
			}
			else
				return FALSE;
		}
		return FALSE;
	}
};

class FBindingArchive : public FArchiveProxy
{
public:
	TArray<UObject*> Objects;
	TMap<UObject*, INT> Indices;

	explicit FBindingArchive(FArchive& Inner, UBOOL bTransaction = TRUE) : FArchiveProxy(Inner)
	{
		// The transaction representation of lighting bulk contains the samples, never package file offsets.
		ArIsTransacting = bTransaction;
	}

	FArchive& operator<<(UObject*& Object) override
	{
		INT Index = INDEX_NONE;
		if (IsSaving() && Object)
		{
			const INT* Found = Indices.Find(Object);
			Index = Found ? *Found : Indices.Set(Object, Objects.AddItem(Object));
		}
		InnerArchive << Index;
		if (IsLoading())
		{
			if (Index != INDEX_NONE && !Objects.IsValidIndex(Index))
				ArIsError = TRUE;
			Object = Objects.IsValidIndex(Index) ? Objects(Index) : NULL;
		}
		return *this;
	}
};


// The native archive reads a detached object body, never physical replication slots.
// Names keep the base and instance number separate; object indices use authored identities.
class FNativeBodyReader : public FBindingArchive
{
public:
	explicit FNativeBodyReader(FArchive& Reader) : FBindingArchive(Reader, FALSE)
	{
		SetPortFlags(PPF_Duplicate);
	}
	FArchive& operator<<(FName& Value) override
	{
		FString Base;
		INT Number = 0;
		InnerArchive << Base << Number;
		Value = FName(Base.Len() ? *Base : TEXT("None"), Number);
		return *this;
	}
};

inline UBOOL ImportNativeBody(FBakedData& Block, UObject* Object, FFeedbackContext* Warn)
{
	if (!Object || Object->GetClass()->GetPathName() != Block.Owner.Class ||
		Object->GetPathName() != Block.Owner.Path)
		return FALSE;
	FMemoryReader Reader(Block.Bytes, TRUE);
	FNativeBodyReader Ar(Reader);
	for (INT I = 0; I < Block.References.Num(); ++I)
	{
		UObject* Target = Block.References(I).Resolve(Object->GetOutermost());
		if (!Target)
		{
			Warn->Logf(NAME_Error, TEXT("%s: unresolved native reference %s %s"), *Block.Owner.Path,
				*Block.References(I).Class, *Block.References(I).Path);
			return FALSE;
		}
		Ar.Objects.AddItem(Target);
	}
	if (Block.HasStack) Object->SetFlags(RF_HasStack);
	else Object->ClearFlags(RF_HasStack);
	Object->Serialize(Ar);
	if (Ar.IsError() || Reader.IsError() || !Reader.AtEnd())
	{
		Warn->Logf(NAME_Error, TEXT("%s: native reader consumed %d/%d bytes"), *Block.Owner.Path,
			Reader.Tell(), Reader.TotalSize());
		return FALSE;
	}
	return TRUE;
}
}
