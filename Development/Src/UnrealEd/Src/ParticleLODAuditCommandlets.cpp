/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "EnginePrivate.h"

BEGIN_COMMANDLET(FindEmitterMismatchedLODs,Editor)
END_COMMANDLET

BEGIN_COMMANDLET(FindEmitterModifiedLODs,Editor)
END_COMMANDLET

static_assert(sizeof(UFindEmitterMismatchedLODsCommandlet) == 0x7c);
static_assert(sizeof(UFindEmitterModifiedLODsCommandlet) == 0x7c);
#else
#include "UnrealEd.h"
#endif

#include "EngineParticleClasses.h"

#if UE3_RETAIL_TD
namespace
{
INT ParseEmitterPackageSelection(FString& SelectedPackage)
{
    const TCHAR* CommandLine = appCmdLine();
    FString Token;
    while (ParseToken(CommandLine, Token, TRUE))
    {
        if (Token != TEXT("-FORCEALL"))
        {
            FString PackageName;
            if (!GPackageFileCache->FindPackageFile(*Token, NULL, PackageName))
            {
                debugf(TEXT("Package %s Not Found."), *Token);
                return -1;
            }
            SelectedPackage = FFilename(Token).GetBaseFilename();
        }
    }
    return 0;
}

UBOOL IsEmitterAuditPackage(const FFilename& Filename)
{
    return Filename.GetExtension() != TEXT("U") && !appStristr(*Filename, TEXT("ShaderCache"));
}

void CheckPackageForMismatchedLODs(const FFilename& Filename)
{
    UPackage* Package = UObject::LoadPackage(NULL, *Filename, LOAD_None);
    if (!Package)
    {
        return;
    }

    for (TObjectIterator<UParticleSystem> It; It; ++It)
    {
        if (!It->IsIn(Package))
        {
            continue;
        }
        INT LevelCount = INDEX_NONE;
        for (INT Index = It->Emitters.Num() - 1; Index >= 0; --Index)
        {
            const UParticleEmitter* Emitter = It->Emitters(Index);
            if (Emitter)
            {
                const INT Count = Emitter->LODLevels.Num();
                if (LevelCount != INDEX_NONE && LevelCount != Count)
                {
                    warnf(NAME_Log, TEXT("\t*** PSys with mismatched LODs - %s"), *It->GetPathName());
                    break;
                }
                LevelCount = Count;
            }
        }
    }
    UObject::CollectGarbage(RF_Native);
}
}

INT UFindEmitterMismatchedLODsCommandlet::Main(const FString&)
{
    FString SelectedPackage;
    const INT Result = ParseEmitterPackageSelection(SelectedPackage);
    if (Result != 0)
    {
        return Result;
    }

    const TArray<FString> Packages = GPackageFileCache->GetPackageFileList();
    for (INT Index = 0; Index < Packages.Num(); ++Index)
    {
        const FFilename Filename(Packages(Index));
        if (SelectedPackage.Len() ? Filename.GetBaseFilename() == SelectedPackage
                                  : IsEmitterAuditPackage(Filename))
        {
            CheckPackageForMismatchedLODs(Filename);
        }
    }
    return 0;
}
#else
/*-----------------------------------------------------------------------------
	UFindEmitterMismatchedLODs commandlet.
	Used to list particle systems containing emitters with LOD level counts
	that are different than other emitters in the same particle system.
-----------------------------------------------------------------------------*/
void UFindEmitterMismatchedLODsCommandlet::CheckPackageForMismatchedLODs( const FFilename& Filename, UBOOL bFixup )
{
	UPackage* Package = CastChecked<UPackage>(UObject::LoadPackage(NULL, *Filename, 0));
	if (Package)
	{
		UBOOL bSaveIt = FALSE;

		warnf( NAME_Log, TEXT( "Checking package for mismatched LODs: %s" ), *(Package->GetPathName()));
		// Check all ParticleSystems
		for (TObjectIterator<UParticleSystem> It; It; ++It)
		{
			if (It->IsIn(Package))
			{
				UBOOL bIsMismatched = FALSE;

				UParticleSystem* PartSys = Cast<UParticleSystem>(*It);

				INT LODLevelCount = -1;
				INT EmitterZeroLevelCount = (PartSys->Emitters.Num() > 0) ? PartSys->Emitters(0)->LODLevels.Num() : 0;
				for (INT i = PartSys->Emitters.Num() - 1; (i >= 0) && (!bIsMismatched || bFixup); i--)
				{
					UParticleEmitter* Emitter = PartSys->Emitters(i);
					if (Emitter == NULL)
					{
						continue;
					}

					INT CheckLODLevelCount = Emitter->LODLevels.Num();
					if (LODLevelCount == -1)
					{
						// First emitter in system...
						LODLevelCount = CheckLODLevelCount;
					}
					else
					{
						if (LODLevelCount != CheckLODLevelCount)
						{
							bIsMismatched = TRUE;
						}
					}
				}

				if (bIsMismatched == TRUE)
				{
					warnf( NAME_Log, TEXT("\t*** PSys with mismatched LODs - %s"), *(PartSys->GetPathName()));
					if ((bFixup == TRUE) && (EmitterZeroLevelCount > 0))
					{
						UBOOL bFixedIt = TRUE;
						for (INT EmitterIndex = 0; EmitterIndex < PartSys->Emitters.Num(); EmitterIndex++)
						{
							UParticleEmitter* Emitter = PartSys->Emitters(EmitterIndex);
							if (Emitter == NULL)
							{
								continue;
							}

							if (Emitter->LODLevels.Num() != EmitterZeroLevelCount)
							{
								// Need to fix this up...
								warnf( NAME_Log, TEXT("\t\tEmitter %2d: Has %2d levels, needs %2d"),
									EmitterIndex, Emitter->LODLevels.Num(), EmitterZeroLevelCount);

								if (Emitter->LODLevels.Num() < EmitterZeroLevelCount)
								{
									for (INT LODInsertIndex = Emitter->LODLevels.Num(); LODInsertIndex < EmitterZeroLevelCount; LODInsertIndex++)
									{
										if (Emitter->CreateLODLevel(LODInsertIndex) != LODInsertIndex)
										{
											bFixedIt = FALSE;
										}
									}
								}
								else
								if (Emitter->LODLevels.Num() > EmitterZeroLevelCount)
								{
									for (INT LODRemoveIndex = Emitter->LODLevels.Num() - 1; LODRemoveIndex >= EmitterZeroLevelCount; LODRemoveIndex--)
									{
										Emitter->LODLevels.Remove(LODRemoveIndex);
									}
								}
							}
						}

						warnf( NAME_Log, TEXT("\t\tFix up - %s"), bFixedIt ? TEXT("COMPLETED") : TEXT("FAILED"));

						bSaveIt = TRUE;
					}
				}
			}
		}

		if (bSaveIt)
		{
			Package->FullyLoad();
			UWorld* World = FindObject<UWorld>( Package, TEXT("TheWorld") );
			if( World )
			{
				UObject::SavePackage( Package, World, 0, *Filename, GWarn );
			}
			else
			{
				UObject::SavePackage( Package, NULL, RF_Standalone, *Filename, GWarn );
			}
		}

		UObject::CollectGarbage(RF_Native);
	}
}

INT UFindEmitterMismatchedLODsCommandlet::Main( const FString& Params )
{
	//
	FString			Token;
	const TCHAR*	CommandLine = appCmdLine();
	UBOOL			bForceCheckAll = FALSE;
	FString			FileToFixup(TEXT(""));
	UBOOL			bFixup = FALSE;
	UBOOL			bProcessMaps = FALSE;

	while (ParseToken(CommandLine, Token, 1))
	{
		if (Token == TEXT("-FIXUP"))
		{
			bFixup = TRUE;
		}
		else
		if (Token == TEXT("-MAPS"))
		{
			bProcessMaps = TRUE;
		}
		else
		if (Token == TEXT("-FORCEALL"))
		{
			bForceCheckAll = TRUE;
		}
		else
		{
			FString PackageName;
			if (GPackageFileCache->FindPackageFile(*Token, NULL, PackageName))
			{
				FileToFixup = FFilename(Token).GetBaseFilename();
			}
			else
			{
				debugf(TEXT("Package %s Not Found."), *Token);
				return -1;
			}
		}
	}


	// Retrieve list of all packages in .ini paths.
	TArray<FString> PackageList = GPackageFileCache->GetPackageFileList();
	if (!PackageList.Num())
		return 0;

	// Determine the list of packages we have to touch...
	TArray<FString> RequiredPackageList;
	RequiredPackageList.Empty(PackageList.Num());

	if (FileToFixup != TEXT(""))
	{
		for (INT PackageIndex = 0; PackageIndex < PackageList.Num(); PackageIndex++)
		{
			const FFilename& Filename = PackageList(PackageIndex);
			if (appStricmp(*Filename.GetBaseFilename(), *FileToFixup) == 0)
			{
				CheckPackageForMismatchedLODs(Filename, bFixup);
			}
		}
	}
	else
	{
		// Iterate over all packages.
		for (INT PackageIndex = 0; PackageIndex < PackageList.Num(); PackageIndex++)
		{
			const FFilename& Filename = PackageList(PackageIndex);
			if (Filename.GetExtension() == TEXT("U"))
			{
				warnf(NAME_Log, TEXT("Skipping script file %s"), *Filename);
				continue;
			}
			if (appStristr(*(Filename), TEXT("ShaderCache")) != NULL)
			{
				warnf(NAME_Log, TEXT("Skipping ShaderCache file %s"), *Filename);
				continue;
			}
			if (appStristr(*(Filename.GetPath()), TEXT("Autosave")) != NULL)
			{
				warnf(NAME_Log, TEXT("Skipping Autosave file %s"), *Filename);
				continue;
			}
			// if we don't want to load maps
			if ((bProcessMaps == FALSE) && (Filename.GetExtension() == FURL::DefaultMapExt))
			{
				warnf(NAME_Log, TEXT("Skipping map file %s"), *Filename);
				continue;
			}

			CheckPackageForMismatchedLODs(Filename, bFixup);
		}
	}
	return 0;
}

#endif

IMPLEMENT_CLASS(UFindEmitterMismatchedLODsCommandlet)

/*-----------------------------------------------------------------------------
	UFindEmitterModifiedLODs commandlet.
	Used to list particle systems containing emitters with LOD levels that are
	marked as modified. (Indicating they should be examined to ensure they are
	'in-sync' with the high-lod level.)
-----------------------------------------------------------------------------*/
INT UFindEmitterModifiedLODsCommandlet::Main( const FString& Params )
{
#if UE3_RETAIL_TD
    FString SelectedPackage;
    const INT Result = ParseEmitterPackageSelection(SelectedPackage);
    if (Result != 0 || SelectedPackage.Len())
    {
        return Result;
    }
    const TArray<FString> PackageList = GPackageFileCache->GetPackageFileList();
    {
#else
	//
	FString			Token;
	const TCHAR*	CommandLine		= appCmdLine();
	UBOOL			bForceCheckAll	= FALSE;
	FString			FileToFixup(TEXT(""));

	while (ParseToken(CommandLine, Token, 1))
	{
		if (Token == TEXT("-FORCEALL"))
		{
			bForceCheckAll = TRUE;
		}
		else
		{
			FString PackageName;
			if (GPackageFileCache->FindPackageFile(*Token, NULL, PackageName))
			{
				FileToFixup = FFilename(Token).GetBaseFilename();
			}
			else
			{
				debugf(TEXT("Package %s Not Found."), *Token);
				return -1;
			}
		}
	}


	// Retrieve list of all packages in .ini paths.
	TArray<FString> PackageList = GPackageFileCache->GetPackageFileList();
	if (!PackageList.Num())
		return 0;

	// Determine the list of packages we have to touch...
	TArray<FString> RequiredPackageList;
	RequiredPackageList.Empty(PackageList.Num());

	if (FileToFixup != TEXT(""))
	{
		for (INT PackageIndex = 0; PackageIndex < PackageList.Num(); PackageIndex++)
		{
			const FFilename& Filename = PackageList(PackageIndex);
			if (appStricmp(*Filename.GetBaseFilename(), *FileToFixup) == 0)
			{
				new(RequiredPackageList)FString(PackageList(PackageIndex));
				break;
			}
		}
	}
	else
	{
#endif
		// Iterate over all packages.
		for (INT PackageIndex = 0; PackageIndex < PackageList.Num(); PackageIndex++)
		{
			const FFilename& Filename = PackageList(PackageIndex);
#if UE3_RETAIL_TD
            if (!IsEmitterAuditPackage(Filename))
            {
                continue;
            }
            UPackage* Package = UObject::LoadPackage(NULL, *Filename, LOAD_None);
#else
			if (Filename.GetExtension() == TEXT("U"))
			{
				warnf(NAME_Log, TEXT("Skipping script file %s"), *Filename);
				continue;
			}
			if (appStristr(*(Filename), TEXT("ShaderCache")) != NULL)
			{
				warnf(NAME_Log, TEXT("Skipping ShaderCache file %s"), *Filename);
				continue;
			}

			// Assert if package couldn't be opened so we have no chance of messing up saving later packages.
			UPackage* Package = CastChecked<UPackage>(UObject::LoadPackage(NULL, *Filename, 0));
#endif
			if (Package)
			{
				// Check all ParticleSystems
				for (TObjectIterator<UParticleSystem> It; It; ++It)
				{
					if (It->IsIn(Package))
					{
						UBOOL bIsEditable = FALSE;

						UParticleSystem* PartSys = Cast<UParticleSystem>(*It);

						for (INT i = PartSys->Emitters.Num() - 1; (i >= 0) && !bIsEditable; i--)
						{
							UParticleEmitter* Emitter = PartSys->Emitters(i);
							if (Emitter == NULL)
							{
								continue;
							}

							if (Emitter->LODLevels.Num() > 2)
							{
								bIsEditable = TRUE;
							}

							for (INT LODIndex = 1; (LODIndex < Emitter->LODLevels.Num()) && !bIsEditable; LODIndex++)
							{
								UParticleLODLevel* LODLevel = Emitter->LODLevels(LODIndex);
								if (LODLevel == NULL)
								{
									continue;
								}

								UParticleModule* Module;
								Module = LODLevel->TypeDataModule;
								if (Module && (Module->bEditable == TRUE))
								{
									bIsEditable = TRUE;
									break;
								}

								for (INT i = 0; (i < LODLevel->Modules.Num()) && !bIsEditable; i++)
								{
									Module = LODLevel->Modules(i);
									if (Module && (Module->bEditable == TRUE))
									{
										bIsEditable = TRUE;
										break;
									}
								}
							}
						}

						if (bIsEditable == TRUE)
						{
							debugf(TEXT("\t*** PSys with modified LODs - %s"), *(PartSys->GetPathName()));
						}
					}
				}

				UObject::CollectGarbage(RF_Native);
			}
		}
	}
	return 0;
}
IMPLEMENT_CLASS(UFindEmitterModifiedLODsCommandlet)


#if UE3_RETAIL_TD
namespace UE3::RetailEditor
{
UClass* StaticClassFindEmitterMismatchedLODsCommandlet()
{
    return UFindEmitterMismatchedLODsCommandlet::StaticClass();
}

UClass* StaticClassFindEmitterModifiedLODsCommandlet()
{
    return UFindEmitterModifiedLODsCommandlet::StaticClass();
}
}
#endif
