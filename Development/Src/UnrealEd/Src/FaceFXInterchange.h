#pragma once

#include "UnRetailFaceFX.h"

namespace UE3::FaceFX
{
inline void ExportInterchange(UObject* Object, const FString& TextFile, FString& Attributes, FFeedbackContext* Warn)
{
	const UFaceFXAsset* Actor = Cast<UFaceFXAsset>(Object);
	const UFaceFXAnimSet* Set = Cast<UFaceFXAnimSet>(Object);
	if ((!Actor && !Set) || TextFile.Len() == 0)
		return;
	const TArray<BYTE>& Bytes = Actor ? Actor->RawFaceFXActorBytes : Set->RawFaceFXAnimSetBytes;
	const TArray<BYTE>& Session = Actor ? Actor->RawFaceFXSessionBytes : Set->RawFaceFXMiniSessionBytes;
	if (!Bytes.Num() && !Session.Num())
		return;

	const FString Base = Object->GetPathName().Replace(TEXT(":"), TEXT("/")).Replace(TEXT("."), TEXT("/"));
	const FString Source = Base + (Actor ? TEXT(".fxa") : TEXT(".fxe"));
	const FString Directory = FFilename(TextFile).GetPath();
	const FString Filename = Directory * Source;
	GFileManager->MakeDirectory(*FFilename(Filename).GetPath(), TRUE);
	if (!appSaveArrayToFile(Bytes, *Filename))
	{
		Warn->Logf(NAME_Error, TEXT("Could not export FaceFX archive %s"), *Filename);
		return;
	}
	Attributes = FString::Printf(TEXT(" SourceFile=\"%s\""), *Source);
	if (Session.Num())
	{
		const FString Relative = Base + (Actor ? TEXT(".fxs") : TEXT(".fxm"));
		if (!appSaveArrayToFile(Session, *(Directory * Relative)))
			Warn->Logf(NAME_Error, TEXT("Could not export FaceFX session %s"), *Relative);
		else
			Attributes += FString::Printf(TEXT(" SessionFile=\"%s\""), *Relative);
	}
}

inline UObject* ImportInterchange(UClass* Class, UObject* Outer, FName Name, EObjectFlags Flags,
	const FString& Filename, const TCHAR* Attributes, FFeedbackContext* Warn)
{
	const UBOOL IsActor = Class->IsChildOf(UFaceFXAsset::StaticClass());
	if (!IsActor && !Class->IsChildOf(UFaceFXAnimSet::StaticClass()))
		return NULL;
	TArray<BYTE> Bytes, Session;
	if (!appLoadFileToArray(Bytes, *Filename))
		return NULL;
	FString SessionFile;
	if (Parse(Attributes, TEXT("SessionFile="), SessionFile, FALSE))
	{
		FString Source;
		if (!Parse(Attributes, TEXT("SourceFile="), Source, FALSE) ||
			SessionFile != FFilename(Source).GetBaseFilename(FALSE) + (IsActor ? TEXT(".fxs") : TEXT(".fxm")) ||
			!appLoadFileToArray(Session, *(FFilename(UFactory::CurrentFilename).GetPath() * SessionFile)))
			return NULL;
	}
	if (!Bytes.Num() && !Session.Num())
		return NULL;
	UObject* Object = UObject::StaticFindObjectFast(Class, Outer, Name, TRUE);
	if (!Object)
		Object = UObject::StaticConstructObject(Class, Outer, Name, Flags);
	auto* Actor = Cast<UFaceFXAsset>(Object);
	auto* Set = Actor ? NULL : Cast<UFaceFXAnimSet>(Object);
	if (!Actor && !Set)
		return NULL;
	FArchiveError Error;
	const bool Loaded = Actor ? LoadRetailFaceFX<FActor>(Bytes, Actor->FaceFXActor, ReadActor, Error)
		: LoadRetailFaceFX<FAnimSet>(Bytes, Set->InternalFaceFXAnimSet, ReadAnimSet, Error);
	if (!Loaded)
	{
		Warn->Logf(NAME_Error, TEXT("FaceFX %s at byte %u: %s"), *Filename, static_cast<UINT>(Error.Offset), ANSI_TO_TCHAR(Error.Message));
		return NULL;
	}
	Exchange<BYTE>(Actor ? Actor->RawFaceFXActorBytes : Set->RawFaceFXAnimSetBytes, Bytes);
	Exchange<BYTE>(Actor ? Actor->RawFaceFXSessionBytes : Set->RawFaceFXMiniSessionBytes, Session);
	return Object;
}
}
