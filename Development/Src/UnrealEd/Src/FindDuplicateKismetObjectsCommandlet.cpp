/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "EnginePrivate.h"

BEGIN_COMMANDLET(FindDuplicateKismetObjects,Editor)
END_COMMANDLET

static_assert(sizeof(UFindDuplicateKismetObjectsCommandlet) == 0x7c);
#else
#include "UnrealEd.h"
#endif

#include "EngineSequenceClassesProfile.h"
#include "../Inc/PackageHelperFunctions.h"

/*-----------------------------------------------------------------------------
	UFindDuplicateKismetObjectsCommandlet.
-----------------------------------------------------------------------------*/
INT UFindDuplicateKismetObjectsCommandlet::Main( const FString& Params )
{
	const TCHAR* Parms = *Params;

	// skip the assert when a package can not be opened
	UBOOL bDeleteDuplicates		= ParseParam(Parms,TEXT("clean"));
	UBOOL bMapsOnly				= ParseParam(Parms,TEXT("mapsonly"));
	UBOOL bNonMapsOnly			= ParseParam(Parms,TEXT("nonmapsonly"));

	// Retrieve list of all packages in .ini paths.
	TArray<FString> PackageList = GPackageFileCache->GetPackageFileList();
	if( !PackageList.Num() )
		return 0;

	INT GCIndex = 0;

	// Iterate over all packages.
	for( INT PackageIndex = 0; PackageIndex < PackageList.Num(); PackageIndex++ )
	{
		const FFilename& Filename = PackageList(PackageIndex);
		// if we only want maps, skip non-maps
		if (bMapsOnly && Filename.GetExtension() != FURL::DefaultMapExt)
		{
			continue;
		}
		if (bNonMapsOnly && Filename.GetExtension() == FURL::DefaultMapExt)
		{
			continue;
		}

		UObject::BeginLoad();
		ULinkerLoad* Linker = UObject::GetPackageLinker( NULL, *Filename, LOAD_Quiet|LOAD_NoWarn|LOAD_NoVerify, NULL, NULL );
		UObject::EndLoad();

		// see if we have any sequences
		UBOOL bHasSequences = FALSE;
		FName SequenceName(TEXT("Sequence"));
		for (INT ExportIndex = 0; ExportIndex < Linker->ExportMap.Num(); ExportIndex++)
		{
			if (Linker->GetExportClassName(ExportIndex) == SequenceName)
			{
				bHasSequences = TRUE;
				break;
			}
		}

		if (!bHasSequences)
		{
			SET_WARN_COLOR(COLOR_DARK_YELLOW);
			warnf(TEXT("Skipping %s (no sequences)"), *Filename);
			CLEAR_WARN_COLOR();
			continue;
		}

		warnf(TEXT("Processing %s"), *Filename);
		// open the package
		UPackage* Package = UObject::LoadPackage( NULL, *Filename, LOAD_NoWarn|LOAD_Quiet );
		if( Package == NULL )
		{
			warnf( NAME_Error, TEXT("Error loading %s!"), *Filename );
		}

		UBOOL bDirty = FALSE;
		// look for kismet sequences
		for (TObjectIterator<USequence> It; It; ++It)
		{
			if (!It->IsIn(Package))
			{
				continue;
			}
			TArray<USequenceObject*>& Objects = It->SequenceObjects;

			// n^2 operation looking for duplicate
			for (INT ObjIndex1 = 0; ObjIndex1 < Objects.Num(); ObjIndex1++)
			{
				USequenceObject* Obj1 = Objects(ObjIndex1);
				for (INT ObjIndex2 = ObjIndex1 + 1; ObjIndex2 < Objects.Num(); ObjIndex2++)
				{
					USequenceObject* Obj2 = Objects(ObjIndex2);
					if (Obj1->ObjPosX == Obj2->ObjPosX && Obj1->ObjPosY == Obj2->ObjPosY && 
						Obj1->DrawWidth == Obj2->DrawWidth && Obj1->DrawHeight == Obj2->DrawHeight &&
						Obj1->GetClass() == Obj2->GetClass())
					{
						SET_WARN_COLOR(COLOR_GREEN);
						warnf(TEXT("Two duplicate sequence objects: '%s' and '%s'"), *Obj1->GetFullName(), *Obj2->GetPathName());
						CLEAR_WARN_COLOR();
						if (bDeleteDuplicates)
						{
							Objects.RemoveItem(Obj2);
							bDirty = TRUE;
						}
					}
				}
			}
		}

		if (bDirty)
		{
			SavePackageHelper(Package, Filename);
		}

//		if (bDirty || (PackageIndex % 10) == 0)
		{
			UObject::CollectGarbage(RF_Native);
		}
	}
	return 0;
}
IMPLEMENT_CLASS(UFindDuplicateKismetObjectsCommandlet);

#if UE3_RETAIL_TD
namespace UE3::RetailEditor
{
UClass* StaticClassFindDuplicateKismetObjectsCommandlet()
{
    return UFindDuplicateKismetObjectsCommandlet::StaticClass();
}
}
#endif
