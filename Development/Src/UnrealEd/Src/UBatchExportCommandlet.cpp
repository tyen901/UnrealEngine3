/*=============================================================================
	UBatchExportCommandlet.cpp: Unreal file exporting commandlet.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "../Inc/BatchExportCommandlet.h"
#else
#include "UnrealEd.h"
#endif

/*-----------------------------------------------------------------------------
	UBatchExportCommandlet.
-----------------------------------------------------------------------------*/

INT UBatchExportCommandlet::Main( const FString& Params )
{
	const TCHAR* Parms = *Params;
	
	FString Pkg, Cls, Ext, Path;
	if (!ParseToken(Parms, Pkg, FALSE) || !ParseToken(Parms, Cls, FALSE) || !ParseToken(Parms, Ext, FALSE))
	{
		warnf(NAME_Error, TEXT("Usage: BatchExport <package> <class> <extension> [directory]"));
		return 1;
	}
	if (!ParseToken(Parms, Path, FALSE))
	{
		Path = TEXT(".");
	}
	if (Ext.Left(1) == TEXT("."))
	{
		Ext = Ext.Mid(1);
	}

	UClass* ExportClass = FindObject<UClass>(ANY_PACKAGE, *Cls);
	if (!ExportClass)
	{
		warnf(NAME_Error, TEXT("Unknown export class %s"), *Cls);
		return 1;
	}

	UPackage* Package = LoadPackage(NULL, *Pkg, LOAD_None);
	if (!Package || !GFileManager->MakeDirectory(*Path, TRUE))
	{
		warnf(NAME_Error, TEXT("Could not open %s or create export directory %s"), *Pkg, *Path);
		return 1;
	}

	INT Exported = 0;
	for (TObjectIterator<UObject> It; It; ++It)
	{
		if (It->IsA(ExportClass) && It->IsIn(Package))
		{
			const FString Filename = Path * *It->GetName() + TEXT(".") + Ext;
			if (UExporter::ExportToFile(*It, NULL, *Filename, FALSE, FALSE, FALSE) != 1)
			{
				warnf(NAME_Error, TEXT("Could not export %s to %s"), *It->GetFullName(), *Filename);
				return 1;
			}
			warnf(TEXT("Exported %s to %s"), *It->GetFullName(), *Filename);
			++Exported;
		}
	}
	if (!Exported)
	{
		warnf(NAME_Error, TEXT("Package %s has no exportable %s objects"), *Pkg, *Cls);
		return 1;
	}
	GIsRequestingExit=1;
	return 0;
}
IMPLEMENT_CLASS(UBatchExportCommandlet)

#if UE3_RETAIL_TD
static_assert(sizeof(UBatchExportCommandlet) == 0x7c);

namespace UE3::RetailEditor
{
UClass* StaticClassBatchExportCommandlet()
{
	return UBatchExportCommandlet::StaticClass();
}
}
#endif
