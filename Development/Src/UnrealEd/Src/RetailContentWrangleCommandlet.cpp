#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "EngineSoundClasses.h"
#include "../Inc/SavePackageHelper.h"

namespace UE3::RetailEditor
{
BEGIN_COMMANDLET(WrangleContent,Editor)
END_COMMANDLET

IMPLEMENT_CLASS(UWrangleContentCommandlet)
static_assert(sizeof(UWrangleContentCommandlet) == 0x7c);

namespace
{
struct FUnreferencedObject
{
	FString PackageName;
	FString ObjectName;
	INT SerialSize;

	FUnreferencedObject(const FString& InPackageName, const FString& InObjectName, INT InSerialSize)
	: PackageName(InPackageName)
	, ObjectName(InObjectName)
	, SerialSize(InSerialSize)
	{
	}
};

struct FPackageObjects
{
	TMap<FString, UClass*> ReferencedObjects;

	UBOOL bIsFullyLoadedPackage;

	FPackageObjects()
	: bIsFullyLoadedPackage(FALSE)
	{
	}

};

FArchive& operator<<(FArchive& Ar, FPackageObjects& PackageObjects)
{
	Ar << PackageObjects.bIsFullyLoadedPackage;

	if (Ar.IsLoading())
	{
		INT NumObjects;
		FString ObjectName;
		FString ClassName;

		Ar << NumObjects;
		for (INT ObjIndex = 0; ObjIndex < NumObjects; ObjIndex++)
		{
			Ar << ObjectName << ClassName;
			UClass* Class = UObject::StaticLoadClass(UObject::StaticClass(), NULL, *ClassName, NULL, LOAD_None, NULL);
			if (Class)
			{
				Class->AddToRoot();
			}
			PackageObjects.ReferencedObjects.Set(*ObjectName, Class);
		}
	}
	else if (Ar.IsSaving())
	{
		INT NumObjects = PackageObjects.ReferencedObjects.Num();
		Ar << NumObjects;
		for (TMap<FString, UClass*>::TIterator It(PackageObjects.ReferencedObjects); It; ++It)
		{
			FString ObjectName, ClassName;
			ObjectName = It.Key();
			ClassName = It.Value()->GetPathName();

			Ar << ObjectName << ClassName;
		}

	}

	return Ar;
}

void ReferenceObjectInner(const FString& PackageName, const FString& ObjectName, UClass* ObjectClass, TMap<FString, FPackageObjects>& ObjectRefs, UBOOL bIsFullyLoadedPackage)
{
	FPackageObjects* PackageObjs = ObjectRefs.Find(*PackageName);
	if (PackageObjs == NULL)
	{
		PackageObjs = &ObjectRefs.Set(*PackageName, FPackageObjects());
	}

	PackageObjs->bIsFullyLoadedPackage = PackageObjs->bIsFullyLoadedPackage || bIsFullyLoadedPackage;

	PackageObjs->ReferencedObjects.Set(*ObjectName, ObjectClass);

	// make sure the class is in the root set so it doesn't get GC'd, making the pointer we cached invalid
	ObjectClass->AddToRoot();
}

void ReferenceObject(UObject* Object, TMap<FString, FPackageObjects>& ObjectRefs, UBOOL bIsFullyLoadedPackage)
{
	FString PackageName = Object->GetOutermost()->GetName();

	// find the outermost non-upackage object, as it will be loaded later with all its subobjects
	while (Object->GetOuter() && Object->GetOuter()->GetClass() != UPackage::StaticClass())
	{
		Object = Object->GetOuter();
	}

	// make sure this object is valid (it's not in a script or native-only package)
	UBOOL bIsValid = TRUE;
	if ((Object->GetOutermost()->PackageFlags & PKG_ContainsScript) ||
		Object->IsA(UField::StaticClass()) ||
		Object->IsTemplate(RF_ClassDefaultObject) ||
		Object->GetOuter() == NULL ||
		Object->IsIn(UObject::GetTransientPackage()))
	{
		bIsValid = FALSE;
	}

	if (bIsValid)
	{
		ReferenceObjectInner(PackageName, Object->GetFullName(), Object->GetClass(), ObjectRefs, bIsFullyLoadedPackage);

		const TArray<FString>& KnownLanguageExtensions = appGetKnownLanguageExtensions();

		for (INT LangIndex = 0; LangIndex < KnownLanguageExtensions.Num(); LangIndex++)
		{
			FString LocPath;
			FString LocPackageName = PackageName + TEXT("_") + KnownLanguageExtensions(LangIndex);
			if (GPackageFileCache->FindPackageFile(*LocPackageName, NULL, LocPath))
			{
				// make the localized object name (it doesn't even have to exist)
				FString LocObjectName = FString::Printf(TEXT("%s %s.%s"), *Object->GetClass()->GetName(), *LocPackageName, *Object->GetPathName(Object->GetOutermost()));

				ReferenceObjectInner(LocPackageName, LocObjectName, Object->GetClass(), ObjectRefs, FALSE);
			}
		}
	}
}

FFilename MakeCutdownFilename(const FFilename& Filename, const TCHAR* OutputFolder=TEXT("CutdownPackages"))
{
	const FString SourcePath = Filename.GetPath().Replace(TEXT("/"), TEXT("\\"));
	FString DestPath = appGameDir() * OutputFolder;
	// Keep the package's relative hierarchy below the native cutdown directory.
	const FString GameName = FString(appGetGameName()) + TEXT("Game\\");
	const INT GameDirIndex = SourcePath.InStr(*GameName, FALSE, TRUE);
	if (GameDirIndex != INDEX_NONE)
	{
		DestPath = DestPath * SourcePath.Mid(GameDirIndex + GameName.Len());
	}
	else if (SourcePath.StartsWith(TEXT("..\\")))
	{
		FString Relative = SourcePath;
		while (Relative.StartsWith(TEXT("..\\")))
		{
			Relative = Relative.Mid(3);
		}
		DestPath = DestPath * Relative;
	}
	GFileManager->MakeDirectory(*DestPath, TRUE);
	return DestPath * Filename.GetCleanFilename();
}

void WrangleAwayData(UPackage* Package, UBOOL bStripTextures, UBOOL bStripSounds, UBOOL bRemoveEditorOnly)
{
	if (!bRemoveEditorOnly && !bStripTextures && !bStripSounds)
	{
		return;
	}
	for (TObjectIterator<UObject> It; It; ++It)
	{
		if (It->IsIn(Package) && (bRemoveEditorOnly ||
			(bStripTextures && It->IsA(UTexture::StaticClass())) ||
			(bStripSounds && It->IsA(USoundNodeWave::StaticClass()))))
		{
			It->StripData(UE3::PLATFORM_Windows, TRUE);
		}
	}
	Package->SetDirtyFlag(TRUE);
}
}

INT UWrangleContentCommandlet::Main(const FString& Params)
{
	const UBOOL bShouldRestoreFromPreviousRun = ParseParam(*Params, TEXT("restore"));
	const UBOOL bShouldSavePackages = !ParseParam(*Params, TEXT("nosave"));
	const UBOOL bShouldSaveUnreferencedContent = !ParseParam(*Params, TEXT("nosaveunreferenced"));
	const UBOOL bShouldDumpUnreferencedContent = ParseParam(*Params, TEXT("reportunreferenced"));
	const UBOOL bRemoveEditorOnly = ParseParam(*Params, TEXT("removeeditoronly"));
	const UBOOL bStripTextures = ParseParam(*Params, TEXT("striptextures"));
	const UBOOL bStripSounds = ParseParam(*Params, TEXT("stripsounds"));
	const UBOOL bDemo = ParseParam(*Params, TEXT("demosection"));
	const UBOOL bRuntime = ParseParam(*Params, TEXT("runtimesection"));
	const TCHAR* SectionToUse = bDemo ? TEXT("WrangleContent.DemoPackagesToFullyLoad") :
		bRuntime ? TEXT("WrangleContent.RuntimePackagesToFullyLoad") :
		TEXT("WrangleContent.PackagesToFullyLoad");

	const FString& MapExtension = FURL::DefaultMapExt;

	TMap<FString, FPackageObjects> AllReferencedPublicObjects;

	const FString ReferenceFilename = appGameDir() * TEXT("Wrangle.bin");
	UBOOL bRestored = FALSE;
	if (bShouldRestoreFromPreviousRun)
	{
		if (FArchive* Ar = GFileManager->CreateFileReader(*ReferenceFilename))
		{
			*Ar << AllReferencedPublicObjects;
			bRestored = !Ar->IsError();
			delete Ar;
			for (TMap<FString, FPackageObjects>::TConstIterator Package(AllReferencedPublicObjects); bRestored && Package; ++Package)
			{
				for (TMap<FString,UClass*>::TConstIterator Object(Package.Value().ReferencedObjects); bRestored && Object; ++Object)
				{
					bRestored = Object.Value() != NULL;
				}
			}
			if (!bRestored)
			{
				AllReferencedPublicObjects.Empty();
			}
		}
		if (!bRestored)
		{
			warnf(TEXT("Could not read in Wrangle.bin so not restoring and doing a full wrangle"));
		}
	}

	if (!bRestored)
	{
		const FString WrangleContentIniName = appGameConfigDir() * TEXT("WrangleContent.ini");
		const FConfigSection* PackagesToFullyLoadSection = GConfig->GetSectionPrivate( SectionToUse, 0, 1, *WrangleContentIniName );
		const FConfigSection* PackagesToAlwaysCook = GConfig->GetSectionPrivate( TEXT("Engine.PackagesToAlwaysCook"), 0, 1, GEngineIni );
		const FConfigSection* StartupPackages = GConfig->GetSectionPrivate( TEXT("Engine.StartupPackages"), 0, 1, GEngineIni );

		if (!PackagesToFullyLoadSection)
		{
			warnf(NAME_Error, TEXT("This commandlet needs a WrangleContent.ini in the Config directory with a [%s] section"), SectionToUse);
			return 1;
		}

		FConfigSectionMap PackagesToFullyLoad(*PackagesToFullyLoadSection);

		if (PackagesToAlwaysCook)
		{
			for (FConfigSectionMap::TConstIterator It(*PackagesToAlwaysCook); It; ++It)
			{
				if (It.Key() == TEXT("Package") || It.Key() == TEXT("SeekFreePackage"))
				{
					PackagesToFullyLoad.Add(*It.Key().ToString(), *It.Value());
				}
			}
		}

		if (StartupPackages)
		{
			for (FConfigSectionMap::TConstIterator It(*StartupPackages); It; ++It)
			{
				if (It.Key() == TEXT("Package"))
				{
					PackagesToFullyLoad.Add(*It.Key().ToString(), *It.Value());
				}
			}
		}

		TMap<FString, TArray<FString> > PerMapCookPackages;
		GConfig->Parse1ToNSectionOfStrings(TEXT("Engine.PackagesToForceCookPerMap"), TEXT("Map"), TEXT("Package"), PerMapCookPackages, GEngineIni);

		TArray<FString> PerMapPackagesToLoad;
		for (FConfigSectionMap::TIterator It(PackagesToFullyLoad); It; ++It)
		{
			TArray<FString>* Packages = PerMapCookPackages.Find(It.Value());
			if (Packages != NULL)
			{
				for (INT PackageIndex = 0; PackageIndex < Packages->Num(); PackageIndex++)
				{
					PerMapPackagesToLoad.AddItem(*(*Packages)(PackageIndex));
				}
			}
		}

		for (INT PackageIndex = 0; PackageIndex < PerMapPackagesToLoad.Num(); PackageIndex++)
		{
			PackagesToFullyLoad.Add(TEXT("Package"), *PerMapPackagesToLoad(PackageIndex));
		}

		TArray<FString> PackageNames;
		appGetScriptPackageNames(PackageNames, SPT_AllScript);
		for (INT PackageIndex = 0; PackageIndex < PackageNames.Num(); PackageIndex++)
		{
			warnf(TEXT("Loading script package %s..."), *PackageNames(PackageIndex));
			UObject::LoadPackage(NULL, *PackageNames(PackageIndex), LOAD_None);
		}

		for(FObjectIterator ObjectIt;ObjectIt;++ObjectIt)
		{
			ReferenceObject(*ObjectIt, AllReferencedPublicObjects, FALSE);
		}

		for (FConfigSectionMap::TIterator It(PackagesToFullyLoad); It; ++It)
		{
			TArray<FString> PackagesToLoad;
			PackagesToLoad.AddItem(*It.Value());

			for (INT PackageIndex = 0; PackageIndex < PackagesToLoad.Num(); PackageIndex++)
			{
				FString PackageName = PackagesToLoad(PackageIndex);
				FFilename PackageFilename;

				if( GPackageFileCache->FindPackageFile( *PackageName, NULL, PackageFilename ) == TRUE )
				{
					SET_WARN_COLOR(COLOR_WHITE);
					warnf(TEXT("Fully loading %s..."), *PackageFilename);
					CLEAR_WARN_COLOR();

					UPackage* Package = UObject::LoadPackage(NULL, *PackageFilename, LOAD_None);

					UObject::BeginLoad();
					ULinkerLoad* Linker = UObject::GetPackageLinker( NULL, *PackageFilename, LOAD_Quiet|LOAD_NoWarn|LOAD_NoVerify, NULL, NULL );
					UObject::EndLoad();

					if (!Package || !Linker)
					{
						continue;
					}
					UBOOL bIsMap = Package->ContainsMap();
					UBOOL bIsScriptPackage = (Package->PackageFlags & PKG_ContainsScript) != 0;

					for(FObjectIterator ObjectIt; ObjectIt; ++ObjectIt)
					{
						UObject* Object = *ObjectIt;

						if (Object->GetOuter() != NULL)
						{
							UBOOL bIsObjectInFullyLoadedPackage = Object->IsIn(Package);

							if (bIsMap && bIsObjectInFullyLoadedPackage && Object->HasAnyFlags(RF_Public))
							{
								warnf(NAME_Warning, TEXT("Clearing public flag on map object %s"), *Object->GetFullName());
								Object->ClearFlags(RF_Public);
								Object->MarkPackageDirty();
							}
							else
							{
								ReferenceObject(Object, AllReferencedPublicObjects, bIsObjectInFullyLoadedPackage);
							}
						}
					}

					WrangleAwayData(Package, bStripTextures, bStripSounds, bRemoveEditorOnly);

					for( TObjectIterator<UWorld> It; It; ++It )
					{
						UWorld*		World		= *It;
						AWorldInfo* WorldInfo	= World->GetWorldInfo();
						for( INT LevelIndex=0; LevelIndex<WorldInfo->StreamingLevels.Num(); LevelIndex++ )
						{
							ULevelStreaming* StreamingLevel = WorldInfo->StreamingLevels(LevelIndex);
							if( StreamingLevel )
							{
								FString SubLevelName = StreamingLevel->PackageName.ToString();
								if (PackagesToFullyLoad.FindKey(SubLevelName) == NULL)
								{
									PackagesToLoad.AddUniqueItem(SubLevelName);
								}
							}
						}
					}

					// not cutdown, so we always use original script code)
					if (bShouldSavePackages && !bIsScriptPackage)
					{
						FString CutdownPackageName = MakeCutdownFilename(PackageFilename);

						if (Package->IsDirty())
						{
							warnf(TEXT("Saving fully loaded package %s..."), *CutdownPackageName);
							if (!SavePackageHelper(Package, CutdownPackageName))
							{
								warnf(NAME_Error, TEXT("Failed to save package %s..."), *CutdownPackageName);
							}
						}
						else
						{
							warnf(TEXT("Copying fully loaded package %s..."), *CutdownPackageName);
							if (GFileManager->Copy(*CutdownPackageName, *PackageFilename) != 0)
							{
								warnf(NAME_Error, TEXT("Failed to copy package to %s..."), *CutdownPackageName);
							}
						}
					}

					UObject::CollectGarbage(RF_Native);
				}
			}
		}

		if (FArchive* Ar = GFileManager->CreateFileWriter(*ReferenceFilename))
		{
			*Ar << AllReferencedPublicObjects;
			const UBOOL bSaved = Ar->Close();
			delete Ar;
			if (!bSaved)
			{
				warnf(NAME_Error, TEXT("Failed to write %s"), *ReferenceFilename);
			}
		}
		else
		{
			warnf(NAME_Error, TEXT("Failed to open %s"), *ReferenceFilename);
		}
	}

	TArray<FUnreferencedObject> UnnecessaryPublicObjects;
	TMap<FFilename, FPackageObjects> UnnecessaryObjectsByPackage;
	TMap<FString, UBOOL> UnnecessaryObjects;

	const TArray<FString> AllPackages(GPackageFileCache->GetPackageFileList());

	if (bShouldDumpUnreferencedContent || bShouldSaveUnreferencedContent)
	{
		SET_WARN_COLOR(COLOR_WHITE);
		warnf(TEXT(""));
		warnf(TEXT("Looking for unreferenced objects:"));
		CLEAR_WARN_COLOR();

		for (INT PackageIndex = 0; PackageIndex < AllPackages.Num(); PackageIndex++)
		{
			FFilename PackageFilename(AllPackages(PackageIndex));
			FString PackageName = PackageFilename.GetBaseFilename();

			if(	PackageFilename.GetBaseFilename().InStr( TEXT("LocalShaderCache") )	!= INDEX_NONE
				||	PackageFilename.GetBaseFilename().InStr( TEXT("RefShaderCache") )	!= INDEX_NONE )
			{
				continue;
			}

			FPackageObjects* PackageObjs = NULL;

			UBOOL bAreAllObjectsUnnecessary = FALSE;

			if (PackageFilename.GetExtension() == MapExtension )
			{
				warnf(TEXT("Skipping map %s..."), *PackageFilename);
				continue;
			}
			else if (PackageFilename.GetExtension() == TEXT("u"))
			{
				warnf(TEXT("Skipping script package %s..."), *PackageFilename);
				continue;
			}
			else if (PackageFilename.ToUpper().InStr(TEXT("SHADERCACHE")) != -1)
			{
				warnf(TEXT("Skipping shader cache package %s..."), *PackageFilename);
				continue;
			}
			else
			{
				PackageObjs = AllReferencedPublicObjects.Find(*PackageName);

				if (PackageObjs == NULL)
				{
					warnf(TEXT("No objects in %s were referenced..."), *PackageFilename);
					new(UnnecessaryPublicObjects) FUnreferencedObject(PackageName,
						TEXT("ENTIRE PACKAGE"), GFileManager->FileSize(*PackageFilename));

					bAreAllObjectsUnnecessary = TRUE;
				}
				else if (PackageObjs->bIsFullyLoadedPackage)
				{
					warnf(TEXT("Skipping fully loaded package %s..."), *PackageFilename);
					continue;
				}
				else
				{
					warnf(TEXT("Scanning %s..."), *PackageFilename);
				}
			}

			UObject::BeginLoad();
			ULinkerLoad* Linker = UObject::GetPackageLinker( NULL, *PackageFilename, LOAD_Quiet|LOAD_NoWarn|LOAD_NoVerify, NULL, NULL );
			UObject::EndLoad();
			if (!Linker)
			{
				continue;
			}

			for (INT ExportIndex = 0; ExportIndex < Linker->ExportMap.Num(); ExportIndex++)
			{
				FObjectExport& Export = Linker->ExportMap(ExportIndex);
				FString ExportName = Linker->GetExportFullName(ExportIndex);

				if( Export.ObjectName == NAME_None )
				{
					warnf( TEXT( "    Export.ObjectName == NAME_None  for Package: %s " ), *PackageFilename );
					continue;
				}

				if (Linker->GetExportClassName(ExportIndex) == NAME_Package ||
					(Export.OuterIndex != 0 && Linker->GetExportClassName(Export.OuterIndex - 1) != NAME_Package))
				{
					continue;
				}

				if (bAreAllObjectsUnnecessary || PackageObjs->ReferencedObjects.Find(ExportName) == NULL)
				{
					if ((Export.ObjectFlags & RF_Public) != 0 && !bAreAllObjectsUnnecessary)
					{
						new(UnnecessaryPublicObjects) FUnreferencedObject(PackageFilename.GetBaseFilename(), ExportName, Export.SerialSize);
					}

					FPackageObjects* ObjectsInPackage = UnnecessaryObjectsByPackage.Find(*PackageFilename);
					if (ObjectsInPackage == NULL)
					{
						ObjectsInPackage = &UnnecessaryObjectsByPackage.Set(*PackageFilename, FPackageObjects());
					}

					check(IS_IMPORT_INDEX(Export.ClassIndex));
					FString ClassName = Linker->GetImportPathName(- Export.ClassIndex - 1);
					UClass* Class = StaticLoadClass(UObject::StaticClass(), NULL, *ClassName, NULL, LOAD_None, NULL);
					check(Class);

					Class->AddToRoot();

					ObjectsInPackage->ReferencedObjects.Set(*ExportName, Class);

					UnnecessaryObjects.Set(*ExportName, TRUE);
				}
			}

			// collect garbage every 20 packages (we aren't fully loading, so it doesn't need to be often)
			if ((PackageIndex % 20) == 0)
			{
				UObject::CollectGarbage(RF_Native);
			}
		}
	}

	if (bShouldSavePackages)
	{
		INT NumPackages = AllReferencedPublicObjects.Num();

		SET_WARN_COLOR(COLOR_WHITE);
		warnf(TEXT(""));
		warnf(TEXT("Saving referenced objects in %d Packages:"), NumPackages);
		CLEAR_WARN_COLOR();
		INT PackageIndex = 0;
		for (TMap<FString, FPackageObjects>::TIterator It(AllReferencedPublicObjects); It; ++It, PackageIndex++ )
		{
			if(	It.Key().InStr( TEXT("LocalShaderCache"), FALSE, TRUE ) != INDEX_NONE
				|| It.Key().InStr( TEXT("RefShaderCache"), FALSE, TRUE ) != INDEX_NONE )
			{
				continue;
			}

			if (It.Value().bIsFullyLoadedPackage)
			{
				continue;
			}

			UPackage* Package = NULL;

			for (TMap<FString, UClass*>::TIterator It2(It.Value().ReferencedObjects); It2; ++It2)
			{
				FString ObjectPathName = It2.Key();

				INT Space = ObjectPathName.InStr(TEXT(" "));
				check(Space > 0);

				ObjectPathName = ObjectPathName.Right(ObjectPathName.Len() - (Space + 1));

				UObject* Object = UObject::StaticLoadObject(It2.Value(), NULL, *ObjectPathName, NULL, LOAD_NoWarn, NULL);

				if (Object)
				{
					check(Object->GetPathName() == ObjectPathName);

					if (Package == NULL)
					{
						Package = Object->GetOutermost();
					}
					else
					{
						check(Package == Object->GetOutermost());
					}
				}
			}

			if (Package)
			{
				Package->MarkAsFullyLoaded();

				FFilename OriginalPackageFilename;

				if( GPackageFileCache->FindPackageFile(*It.Key(), NULL, OriginalPackageFilename) == FALSE )
				{
					appErrorf( TEXT( "Could not find file in file cache: %s"), *It.Key() );
				}

				// any maps need to be fully referenced
				check( OriginalPackageFilename.GetExtension() != MapExtension );

				FString CutdownPackageName = MakeCutdownFilename(OriginalPackageFilename);

				warnf(TEXT("Saving %s... [%d/%d]"), *CutdownPackageName, PackageIndex + 1, NumPackages);

				WrangleAwayData(Package, bStripTextures, bStripSounds, bRemoveEditorOnly);

				SavePackageHelper(Package, *CutdownPackageName, RF_AllFlags);

				UObject::CollectGarbage(RF_Native);
			}
		}
	}

	if (bShouldDumpUnreferencedContent)
	{
		SET_WARN_COLOR(COLOR_WHITE);
		warnf(TEXT(""));
		warnf(TEXT("Unreferenced Public Objects:"));
		CLEAR_WARN_COLOR();

		INT Year, Month, DayOfWeek, Day, Hour, Min, Sec, MSec;
		appSystemTime( Year, Month, DayOfWeek, Day, Hour, Min, Sec, MSec );
		FString	CurrentTime = FString::Printf(TEXT("%i.%02i.%02i-%02i.%02i.%02i"), Year, Month, Day, Hour, Min, Sec );

		FString CSVFilename = FString::Printf(TEXT("%sUnreferencedObjects-%s.csv"), *appGameLogDir(), *CurrentTime);
		FArchive* CSVFile = GFileManager->CreateFileWriter(*CSVFilename);
		if (!CSVFile)
		{
			warnf(NAME_Error, TEXT("Failed to open output file %s"), *CSVFilename);
		}

		for (INT ObjectIndex = 0; ObjectIndex < UnnecessaryPublicObjects.Num(); ObjectIndex++)
		{
			FUnreferencedObject& Object = UnnecessaryPublicObjects(ObjectIndex);
			warnf(TEXT("%s"), *Object.ObjectName);

			FString CSVLine = FString::Printf(TEXT("%s,%s,%d%s"), *Object.PackageName, *Object.ObjectName, Object.SerialSize, LINE_TERMINATOR);
			if (CSVFile)
			{
				CSVFile->Serialize(TCHAR_TO_ANSI(*CSVLine), CSVLine.Len());
			}
		}
		delete CSVFile;
	}

	if (bShouldSaveUnreferencedContent)
	{
		INT NumPackages = UnnecessaryObjectsByPackage.Num();
		SET_WARN_COLOR(COLOR_WHITE);
		warnf(TEXT(""));
		warnf(TEXT("Saving unreferenced objects [%d packages]:"), NumPackages);
		CLEAR_WARN_COLOR();

		INT PackageIndex = 0;
		for (TMap<FFilename, FPackageObjects>::TIterator PackageIt(UnnecessaryObjectsByPackage); PackageIt; ++PackageIt, PackageIndex++)
		{
			if(	PackageIt.Key().InStr( TEXT("LocalShaderCache") ) != INDEX_NONE
				|| PackageIt.Key().InStr( TEXT("RefShaderCache") ) != INDEX_NONE )
			{
				continue;
			}

			if (PackageIt.Value().ReferencedObjects.Num() == 0)
			{
				UObject::LoadPackage(NULL, *PackageIt.Key(), LOAD_None);
			}
			else
			{
				for (TMap<FString, UClass*>::TIterator ObjectIt(PackageIt.Value().ReferencedObjects); ObjectIt; ++ObjectIt)
				{
					FString ObjectPathName = ObjectIt.Key();

					INT Space = ObjectPathName.InStr(TEXT(" "));
					check(Space > 0);

					ObjectPathName = ObjectPathName.Right(ObjectPathName.Len() - (Space + 1));

					UObject* Object = UObject::StaticLoadObject(ObjectIt.Value(), NULL, *ObjectPathName, NULL, LOAD_NoWarn, NULL);

					if (!Object)
					{
						warnf(NAME_Error, TEXT("Failed to load object %s, it will be deleted permanently!"), *ObjectPathName);
					}
				}
			}

			for (TObjectIterator<UObject> It; It; ++It)
			{
				if (UnnecessaryObjects.Find(*It->GetFullName()))
				{
					if (!It->IsA(UPackage::StaticClass()) &&
						It->GetOuter() &&
						It->GetOuter()->IsA(UPackage::StaticClass()) &&
						It->GetOutermost()->GetName().Left(4) != TEXT("NFS_"))
					{
						UPackage* NewPackage = UObject::CreatePackage(NULL, *(FString(TEXT("NFS_")) + It->GetOuter()->GetPathName()));

						if (It->Rename(*It->GetName(), NewPackage, REN_Test))
						{
							It->Rename(*It->GetName(), NewPackage, REN_None);
						}
					}

				}
			}

			FFilename PackagePath = PackageIt.Key();
			FString PackageName = PackagePath.GetBaseFilename();
			UPackage* MovedPackage = UObject::FindPackage(NULL, *(FString(TEXT("NFS_")) + PackageName));
			if (!MovedPackage)
			{
				UObject::CollectGarbage(RF_Native);
				continue;
			}

			FFilename MovedFilename = MakeCutdownFilename(FString::Printf(TEXT("%s\\NFS_%s"), *PackagePath.GetPath(), *PackagePath.GetCleanFilename()), TEXT("NFSContent"));
			warnf(TEXT("Saving package %s [%d/%d]"), *MovedFilename, PackageIndex, NumPackages);
			SavePackageHelper(MovedPackage, *MovedFilename);

			UObject::CollectGarbage(RF_Native);
		}
	}

	return 0;
}


UClass* StaticClassWrangleContentCommandlet()
{
	return UWrangleContentCommandlet::StaticClass();
}
}
#endif
