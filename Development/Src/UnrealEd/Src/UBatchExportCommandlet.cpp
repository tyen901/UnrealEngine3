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
#if UE3_RETAIL_TD
	ParseToken(Parms,Pkg,0);
	ParseToken(Parms,Cls,0);
	ParseToken(Parms,Ext,0);
#else
	if( !ParseToken(Parms,Pkg,0) )
	{
		appErrorf(*LocalizeUnrealEd("Error_PackageFileNotSpecified"));
	}
	if( !ParseToken(Parms,Cls,0) )
	{
		appErrorf(*LocalizeUnrealEd("Error_ExporterNotSpecified"));
	}
	if( !ParseToken(Parms,Ext,0) )
	{
		appErrorf(*LocalizeUnrealEd("Error_FileExtensionNotSpecified"));
	}
#endif
	if( !ParseToken(Parms,Path,0) )
	{
		Path=TEXT(".");
	}
	if( Ext.Left(1)==TEXT(".") )
	{
		Ext = Ext.Mid(1);
	}

	UClass* Class = FindObjectChecked<UClass>( ANY_PACKAGE, *Cls );

#if !UE3_RETAIL_TD
	warnf( TEXT("Loading package %s..."), *Pkg );
#endif
	UObject* Package = LoadPackage(NULL,*Pkg,LOAD_None);
#if !UE3_RETAIL_TD
	if ( !Package )
	{
		appErrorf( LocalizeSecure(LocalizeUnrealEd("Error_FailedToLoadPackage"), *Pkg) );
	}

#endif
	if( !GFileManager->MakeDirectory( *Path, 1 ) )
	{
#if !UE3_RETAIL_TD
		warnf( NAME_Warning, LocalizeSecure(LocalizeUnrealEd("Error_FailedToMakeDirectory"), *Path) );
#endif
		return 1;
	}

	for( TObjectIterator<UObject> It; It; ++It )
	{
		if( It->IsA(Class) && It->IsIn(Package) )
		{
			const FString Filename = Path * *It->GetName() + TEXT(".") + Ext;
#if UE3_RETAIL_TD
			UExporter::ExportToFile(*It, NULL, *Filename, 1, 0);
#else
			const INT Result = UExporter::ExportToFile(*It, NULL, *Filename, 1, 0);
			if ( Result > 0 )
			{
				warnf( TEXT("Exported %s to %s"), *It->GetFullName(), *Filename );
			}
			else if ( Result == 0 )
			{
				appErrorf(LocalizeSecure(LocalizeUnrealEd("Error_CantExportNameToFile"), *It->GetFullName(),*Filename));
			}
#endif
		}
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
