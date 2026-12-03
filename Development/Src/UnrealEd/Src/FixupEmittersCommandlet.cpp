/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "EnginePrivate.h"

BEGIN_COMMANDLET(FixupEmitters,Editor)
END_COMMANDLET

static_assert(sizeof(UFixupEmittersCommandlet) == 0x7c);
#else
#include "UnrealEd.h"
#endif

#include "EngineParticleClasses.h"

#if HAVE_SCC
#include "SourceControl.h"
#endif

/*-----------------------------------------------------------------------------
	UFixupEmitters commandlet.
-----------------------------------------------------------------------------*/
INT UFixupEmittersCommandlet::Main( const FString& Params )
{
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
		// Iterate over all packages.
		for (INT PackageIndex = 0; PackageIndex < PackageList.Num(); PackageIndex++)
		{
			const FFilename& Filename = PackageList(PackageIndex);
			if (Filename.GetExtension() == TEXT("U"))
			{
				warnf(NAME_Log, TEXT("Skipping script file %s"), *Filename);
				continue;
			}

			// Assert if package couldn't be opened so we have no chance of messing up saving later packages.
			UPackage* Package = CastChecked<UPackage>(UObject::LoadPackage(NULL, *Filename, 0));
			if (Package)
			{
				if (bForceCheckAll)
				{
					new(RequiredPackageList)FString(PackageList(PackageIndex));
				}
				else
				{
					TArray<UPackage*> Packages;
					Packages.AddItem(Package);

					UBOOL bIsDirty = FALSE;
					// Fix up ParticleSystems
					for (TObjectIterator<UParticleSystem> It; It && !bIsDirty; ++It)
					{
						if (It->IsIn(Package))
						{
							UParticleSystem* PartSys = Cast<UParticleSystem>(*It);
							check(PartSys->GetOuter());

							for (INT i = PartSys->Emitters.Num() - 1; (i >= 0) && !bIsDirty; i--)
							{
								UParticleEmitter* Emitter = PartSys->Emitters(i);
								if (Emitter == NULL)
									continue;

								UObject* EmitterOuter = Emitter->GetOuter();
								if (EmitterOuter != PartSys)
								{
									bIsDirty	= TRUE;
								}

								if (!bIsDirty)
								{
									for (INT LODIndex = 0; (LODIndex < Emitter->LODLevels.Num()) && !bIsDirty; LODIndex++)
									{
										UParticleLODLevel* LODLevel = Emitter->LODLevels(LODIndex);
										if (LODLevel == NULL)
										{
											continue;
										}

										UParticleModule* Module;
										Module = LODLevel->TypeDataModule;
										if (Module)
										{
											if (Module->GetOuter() != EmitterOuter)
											{
												bIsDirty	= TRUE;
											}
										}

										if (!bIsDirty)
										{
											for (INT i = 0; i < LODLevel->Modules.Num(); i++)
											{
												Module = LODLevel->Modules(i);
												if (Module)
												{
													if (Module->GetOuter() != EmitterOuter)
													{
														bIsDirty	= TRUE;
														break;
													}
												}
											}
										}
									}
								}
							}

							if (bIsDirty)
							{
								new(RequiredPackageList)FString(PackageList(PackageIndex));
							}
							else
							{
								warnf(NAME_Log, TEXT("ALREADY CONVERTED? Skipping package %32s"), *Filename);
							}
							break;
						}
					}

					// Fix up ParticleEmitters
					for (TObjectIterator<UParticleEmitter> It; It && !bIsDirty; ++It)
					{
						if (It->IsIn(Package))
						{
							UParticleEmitter* Emitter = *It;
							UParticleSystem* PartSys = Cast<UParticleSystem>(Emitter->GetOuter());
							if (PartSys == NULL)
							{
								bIsDirty	= TRUE;
							}

							if (!bIsDirty)
							{
								UObject* EmitterOuter = Emitter->GetOuter();
								if (EmitterOuter != PartSys)
								{
									bIsDirty	= TRUE;
								}

								if (!bIsDirty)
								{
									for (INT LODIndex = 0; (LODIndex < Emitter->LODLevels.Num()) && !bIsDirty; LODIndex++)
									{
										UParticleLODLevel* LODLevel = Emitter->LODLevels(LODIndex);
										if (LODLevel == NULL)
										{
											continue;
										}

										UParticleModule* Module;
										Module = LODLevel->TypeDataModule;
										if (Module)
										{
											if (Module->GetOuter() != EmitterOuter)
											{
												bIsDirty	= TRUE;
											}
										}

										if (!bIsDirty)
										{
											for (INT i = 0; i < LODLevel->Modules.Num(); i++)
											{
												Module = LODLevel->Modules(i);
												if (Module)
												{
													if (Module->GetOuter() != EmitterOuter)
													{
														bIsDirty	= TRUE;
														break;
													}
												}
											}
										}
									}
								}
							}
						}
						if (bIsDirty)
						{
							new(RequiredPackageList)FString(PackageList(PackageIndex));
						}
						else
						{
							warnf(NAME_Log, TEXT("ALREADY CONVERTED? Skipping package %32s"), *Filename);
						}
						break;
					}
				}
			}
			UObject::CollectGarbage(RF_Native);
		}
	}

	if (!RequiredPackageList.Num())
	{
		warnf(NAME_Log, TEXT("No emitter fixups required!"));
		return 0;
	}

	warnf(NAME_Log, TEXT("Emitter fixups required for %d packages..."), RequiredPackageList.Num());

#if HAVE_SCC
	FSourceControl::Init();
#endif

	// Iterate over all packages.
	for (INT PackageIndex = 0; PackageIndex < RequiredPackageList.Num(); PackageIndex++)
	{
		const FFilename& Filename = RequiredPackageList(PackageIndex);

		// Assert if package couldn't be opened so we have no chance of messing up saving later packages.
		UPackage* Package = CastChecked<UPackage>(UObject::LoadPackage(NULL, *Filename, 0));
		check(Package);

		TArray<UPackage*> Packages;
		Packages.AddItem(Package);

		if (GFileManager->IsReadOnly( *Filename))
		{
#if HAVE_SCC
			// update scc status
			FSourceControl::UpdatePackageStatus(Packages);

			// can we check it out?
			INT SCCState = GPackageFileCache->GetSourceControlState(*Package->GetName());
			if (SCCState == SCC_ReadOnly)
			{
				// The package is still available, so do the check out.
				FSourceControl::CheckOut(Package);
			}
#endif

			// if the checkout failed for any reason, this will still be readonly, so we can't clean it up
			const INT	FailCount	= 3;
			INT			iCount		= 0;
			while (GFileManager->IsReadOnly( *Filename) && (iCount < FailCount))
			{
				if (iCount == (FailCount - 1))
				{
					// No warning
				}
				else
				if ((iCount + 1) == (FailCount - 1))
				{
					appMsgf(AMT_OK, TEXT("LAST CHANCE - ABOUT TO SKIP!\nCouldn't check out %s, manually do it, sorry!"), *Filename);
				}
				else
				{
					appMsgf(AMT_OK, TEXT("Couldn't check out %s, manually do it, sorry!"), *Filename);
				}
				iCount++;
			}

			if (iCount >= FailCount)
			{
				appMsgf(AMT_OK, TEXT("Skipping %s"), *Filename);
				continue;
			}
		}

		warnf(NAME_Log, TEXT("Loading %s"), *Filename);

		if (Package)
		{
			UBOOL	bIsDirty = FALSE;

			// Fix up ParticleSystems
			for (TObjectIterator<UParticleSystem> It; It; ++It)
			{
				if (It->IsIn(Package))
				{
					UParticleSystem* PartSys = Cast<UParticleSystem>(*It);
					check(PartSys->GetOuter());

					UBOOL bResetTabs = FALSE;

					for (INT EmitterIndex = PartSys->Emitters.Num() - 1; EmitterIndex >= 0; EmitterIndex--)
					{
						UParticleEmitter* Emitter = PartSys->Emitters(EmitterIndex);
						if (Emitter == NULL)
							continue;

						UObject* EmitterOuter = Emitter->GetOuter();
						if (EmitterOuter != PartSys)
						{
							// Replace the outer...
							Emitter->Rename(NULL, PartSys, REN_ForceNoResetLoaders);
							debugf(TEXT("Renaming particle emitter %32s from Outer %32s to Outer %32s"),
								*(Emitter->GetName()), *(EmitterOuter->GetName()), *(GetName()));
							bResetTabs = TRUE;
							bIsDirty = TRUE;
						}

						UParticleModule* Module;
						UParticleLODLevel* LODLevel;

						for (INT LODIndex = 0; LODIndex < Emitter->LODLevels.Num(); LODIndex++)
						{
							LODLevel = Emitter->LODLevels(LODIndex);
							if (LODLevel == NULL)
							{
								continue;
							}

							Module = LODLevel->TypeDataModule;
							if (Module)
							{
								UObject* ModuleOuter = Module->GetOuter();
								if (ModuleOuter != EmitterOuter)
								{
									// Replace the outer...
									debugf(TEXT("  Renaming particle module %32s from Outer %32s to Outer %32s"),
										*(Module->GetName()), *(ModuleOuter->GetName()), *(EmitterOuter->GetName()));
									Module->Rename(NULL, EmitterOuter, REN_ForceNoResetLoaders);
									bResetTabs = TRUE;
									bIsDirty = TRUE;
								}
							}

							for (INT ModuleIndex = 0; ModuleIndex < LODLevel->Modules.Num(); ModuleIndex++)
							{
								Module = LODLevel->Modules(ModuleIndex);
								if (Module)
								{
									UObject* ModuleOuter = Module->GetOuter();
									if (ModuleOuter != EmitterOuter)
									{
										// Replace the outer...
										debugf(TEXT("  Renaming particle module %32s from Outer %32s to Outer %32s"),
											*(Module->GetName()), *(ModuleOuter->GetName()),
											*(EmitterOuter->GetName()));
										Module->Rename(NULL, EmitterOuter, REN_ForceNoResetLoaders);
										bResetTabs = TRUE;
										bIsDirty = TRUE;
									}
								}
							}
						}
					}
					if (bResetTabs)
					{
						if (PartSys->CurveEdSetup)
						{
							PartSys->CurveEdSetup->ResetTabs();
						}
					}
				}
			}

			// Fix up ParticleEmitters
			for (TObjectIterator<UParticleEmitter> It; It; ++It)
			{
				if (It->IsIn(Package))
				{
					UParticleEmitter* Emitter = *It;
					UParticleSystem* PartSys = Cast<UParticleSystem>(Emitter->GetOuter());
					UObject* EmitterOuter = Emitter->GetOuter();

					UParticleModule* Module;
					UParticleLODLevel* LODLevel;
					for (INT LODIndex = 0; LODIndex < Emitter->LODLevels.Num(); LODIndex++)
					{
						LODLevel = Emitter->LODLevels(LODIndex);
						if (LODLevel == NULL)
						{
							continue;
						}

						Module = LODLevel->TypeDataModule;
						if (Module)
						{
							UObject* ModuleOuter = Module->GetOuter();
							if (ModuleOuter != EmitterOuter)
							{
								// Replace the outer...
								debugf(TEXT("  Renaming particle module %32s from Outer %32s to Outer %32s"),
									*(Module->GetName()), *(ModuleOuter->GetName()), *(EmitterOuter->GetName()));
								Module->Rename(NULL, EmitterOuter, REN_ForceNoResetLoaders);
								bIsDirty = TRUE;
							}
						}

						for (INT ModuleIndex = 0; ModuleIndex < LODLevel->Modules.Num(); ModuleIndex++)
						{
							Module = LODLevel->Modules(ModuleIndex);
							if (Module)
							{
								UObject* ModuleOuter = Module->GetOuter();
								if (ModuleOuter != EmitterOuter)
								{
									// Replace the outer...
									debugf(TEXT("  Renaming particle module %32s from Outer %32s to Outer %32s"),
										*(Module->GetName()), *(ModuleOuter->GetName()),
										*(EmitterOuter->GetName()));
									Module->Rename(NULL, EmitterOuter, REN_ForceNoResetLoaders);
									bIsDirty = TRUE;
								}
							}
						}
					}
				}
			}

			if (bIsDirty)
			{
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
		}
		UObject::CollectGarbage(RF_Native);
	}

#if HAVE_SCC
	FSourceControl::Close();
#endif

	return 0;
}
IMPLEMENT_CLASS(UFixupEmittersCommandlet)

#if UE3_RETAIL_TD
namespace UE3::RetailEditor
{
UClass* StaticClassFixupEmittersCommandlet()
{
    return UFixupEmittersCommandlet::StaticClass();
}
}
#endif
