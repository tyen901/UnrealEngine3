/*=============================================================================
	UBatchExportCommandlet.cpp: Unreal file exporting commandlet.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "../Inc/BatchExportCommandlet.h"
namespace UE3::RetailEditor
{
void CreateAssetOnlyEngine();
void BindBatchT3DExporterDefaults();
}

void UBatchExportCommandlet::CreateCustomEngine()
{
#if !CONSOLE
	GForceMinimalShaderCompilation = TRUE;
#endif
	UE3::RetailEditor::CreateAssetOnlyEngine();
}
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
	#if UE3_RETAIL_TD
	if (!appStricmp(*Ext, TEXT("T3D")) || !appStricmp(*Ext, TEXT("T3DPKG")))
		UE3::RetailEditor::BindBatchT3DExporterDefaults();
	#endif

	// Snapshot matches before exporters allocate transient helper objects.
	TArray<UObject*> Objects;
	if (ExportClass == UPackage::StaticClass() && !appStricmp(*Ext, TEXT("T3DPKG")))
	{
		Objects.AddItem(Package);
	}
	else
	{
		for (TObjectIterator<UObject> It; It; ++It)
		{
			if (It->IsA(ExportClass) && It->IsIn(Package))
				Objects.AddItem(*It);
		}
	}
	if (!Objects.Num())
	{
		warnf(NAME_Error, TEXT("No %s objects in %s"), *Cls, *Pkg);
		return 1;
	}

	for (INT Index = 0; Index < Objects.Num(); ++Index)
	{
		UObject* Object = Objects(Index);
		FString Directory = Path;
		TArray<UObject*> Outers;
		for (UObject* Outer = Object->GetOuter(); Outer && Outer != Package; Outer = Outer->GetOuter())
			Outers.AddItem(Outer);
		for (INT OuterIndex = Outers.Num() - 1; OuterIndex >= 0; --OuterIndex)
			Directory = Directory * *Outers(OuterIndex)->GetName();
		if (!GFileManager->MakeDirectory(*Directory, TRUE))
		{
			warnf(NAME_Error, TEXT("Could not create export directory %s"), *Directory);
			return 1;
		}
		const FString Filename = Directory * *Object->GetName() + TEXT(".") + Ext;
		for (FObjectIterator It; It; ++It)
			It->ClearFlags(RF_TagImp | RF_TagExp);
		UExporter::FExportToFileParams ExportParams = {};
		ExportParams.Object = Object;
		ExportParams.Filename = *Filename;
		if (UExporter::ExportToFileEx(ExportParams) != 1)
		{
			warnf(NAME_Error, TEXT("Could not export %s to %s"), *Object->GetFullName(), *Filename);
			return 1;
		}
		warnf(TEXT("Exported %s to %s"), *Object->GetFullName(), *Filename);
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
