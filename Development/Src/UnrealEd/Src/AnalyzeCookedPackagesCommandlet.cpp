/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "../Inc/AnalyzeCookedPackagesCommandlet.h"

static_assert(sizeof(UAnalyzeCookedPackagesCommandlet) == 0x7c);
#else
#include "UnrealEd.h"
#endif

/*-----------------------------------------------------------------------------
	UAnalyzeCookedPackages commandlet.
-----------------------------------------------------------------------------*/

INT UAnalyzeCookedPackagesCommandlet::Main( const FString& Params )
{
	// Parse command line.
	TArray<FString> Tokens;
	TArray<FString> Switches;

	const TCHAR* Parms = *Params;
	ParseCommandLine(Parms, Tokens, Switches);

	// Tokens on the command line are package wildcards.
	for( INT TokenIndex=0; TokenIndex<Tokens.Num(); TokenIndex++ )
	{
		// Find all files matching current wildcard.
		FFilename		Wildcard = Tokens(TokenIndex);
		TArray<FString> Filenames;
		GFileManager->FindFiles( Filenames, *Wildcard, TRUE, FALSE );

		// Iterate over all found files.
		for( INT FileIndex = 0; FileIndex < Filenames.Num(); FileIndex++ )
		{
			const FString& Filename = Wildcard.GetPath() + PATH_SEPARATOR + Filenames(FileIndex);

			UObject::BeginLoad();
			ULinkerLoad* Linker = UObject::GetPackageLinker( NULL, *Filename, LOAD_None, NULL, NULL );
			UObject::EndLoad();

			if( Linker )
			{
				check(Linker->LinkerRoot);
				check(Linker->Summary.PackageFlags & PKG_Cooked);

				// Display information about the package.
				FName LinkerName = Linker->LinkerRoot->GetFName();

				// Display summary info.
				GWarn->Logf( TEXT("********************************************") );
				GWarn->Logf( TEXT("Package '%s' Summary"), *LinkerName.ToString() );
				GWarn->Logf( TEXT("--------------------------------------------") );

				GWarn->Logf( TEXT("\t     Version: %i"), Linker->Ver() );
				GWarn->Logf( TEXT("\tPackageFlags: %x"), Linker->Summary.PackageFlags );
				GWarn->Logf( TEXT("\t   NameCount: %d"), Linker->Summary.NameCount );
				GWarn->Logf( TEXT("\t  NameOffset: %d"), Linker->Summary.NameOffset );
				GWarn->Logf( TEXT("\t ImportCount: %d"), Linker->Summary.ImportCount );
				GWarn->Logf( TEXT("\tImportOffset: %d"), Linker->Summary.ImportOffset );
				GWarn->Logf( TEXT("\t ExportCount: %d"), Linker->Summary.ExportCount );
				GWarn->Logf( TEXT("\tExportOffset: %d"), Linker->Summary.ExportOffset );

				FString szGUID = Linker->Summary.Guid.String();
				GWarn->Logf( TEXT("\t        Guid: %s"), *szGUID );
				GWarn->Logf( TEXT("\t Generations:"));
				for( INT i=0; i<Linker->Summary.Generations.Num(); i++ )
				{
					const FGenerationInfo& GenerationInfo = Linker->Summary.Generations( i );
					GWarn->Logf( TEXT("\t\t%d) ExportCount=%d, NameCount=%d"), i, GenerationInfo.ExportCount, GenerationInfo.NameCount );
				}

				GWarn->Logf( TEXT("") );
				GWarn->Logf( TEXT("Exports:") );
				GWarn->Logf( TEXT("Class Outer Name Size Offset ExportFlags ObjectFlags") );

				for( INT i = 0; i < Linker->ExportMap.Num(); ++i )
				{
					FObjectExport& Export = Linker->ExportMap( i );

					// Find the name of this object's class.
					INT ClassIndex	= Export.ClassIndex;
					FName ClassName = NAME_Class;
					if( ClassIndex > 0 )
					{
						ClassName = Linker->ExportMap(ClassIndex-1).ObjectName;
					}
					else if( ClassIndex < 0 )
					{
						ClassName = Linker->ImportMap(-ClassIndex-1).ObjectName;
					}

					// Find the name of this object's Outer.  For UClasses, this will generally be the
					// top-level package itself.  For properties, a UClass, etc.
					FName OuterName = NAME_None;
					if ( Export.OuterIndex > 0 )
					{
						FObjectExport& OuterExport = Linker->ExportMap(Export.OuterIndex-1);
						OuterName = OuterExport.ObjectName;
					}
					else if ( Export.OuterIndex < 0 )
					{
						FObjectImport& OuterImport = Linker->ImportMap(-Export.OuterIndex-1);
						OuterName = OuterImport.ObjectName;
					}

					//GWarn->Logf( TEXT("Class Outer Name Size Offset ExportFlags ObjectFlags") );
					GWarn->Logf( TEXT("%s %s %s %i %i %x 0x%016I64X"),
						*ClassName.ToString(),
						*OuterName.ToString(),
						*Export.ObjectName.ToString(),
						Export.SerialSize,
						Export.SerialOffset,
						Export.ExportFlags,
						Export.ObjectFlags );
				}
			}

			UObject::CollectGarbage(RF_Native);
		}
	}
	return 0;
}
IMPLEMENT_CLASS(UAnalyzeCookedPackagesCommandlet)

#if UE3_RETAIL_TD
namespace UE3::RetailEditor
{
UClass* StaticClassAnalyzeCookedPackagesCommandlet()
{
	return UAnalyzeCookedPackagesCommandlet::StaticClass();
}
}
#endif
