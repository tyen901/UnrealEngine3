/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnNet.h"
#include "../Inc/CookPackageIO.h"
#include "../Inc/CookPackagesOptions.h"

namespace UE3::RetailEditor
{
void CollectCookerGarbage()
{
	GWorld->ClearComponents();
	UObject::CollectGarbage(RF_Native);
	for (TObjectIterator<UWorld> It; It; ++It)
	{
		UWorld* World = *It;
		if (World != GWorld)
		{
			UObject::StaticExec(*FString::Printf(TEXT("OBJ REFS CLASS=WORLD NAME=%s.TheWorld"),
				*World->GetOutermost()->GetName()));
			const TMap<UObject*,UProperty*> Route = FArchiveTraceRoute::FindShortestRootPath(
				World, TRUE, GARBAGE_COLLECTION_KEEPFLAGS);
			FArchiveTraceRoute::PrintRootPath(Route, World);
		}
	}
}

UPackage* LoadPackageForCooking(const TCHAR* Filename, const FCookPackagesOptions& Options, UGuidCache& GuidCache)
{
	UPackage* Package = UObject::LoadPackage(NULL, Filename, LOAD_None);
	const DWORD DebugScriptFlags = PKG_ContainsScript | PKG_ContainsDebugInfo;
	if (Package && (Package->PackageFlags & DebugScriptFlags) != DebugScriptFlags)
	{
		GuidCache.SetPackageGuid(Package->GetFName(), Package->GetGuid());
		const UBOOL bConsoleCook = Options.Platform == PLATFORM_Xbox360 || Options.Platform == PLATFORM_PS3;
		GuidCache.SaveToDisk(bConsoleCook);
		if (bConsoleCook)
		{
			UObject::BeginLoad();
			UObject::GetPackageLinker(Package, NULL, LOAD_None, NULL, NULL);
			UObject::EndLoad();
		}
		return Package;
	}
	return NULL;
}
}
