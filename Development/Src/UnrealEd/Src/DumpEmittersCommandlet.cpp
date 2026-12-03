/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "EnginePrivate.h"

BEGIN_COMMANDLET(DumpEmitters,Editor)
END_COMMANDLET

static_assert(sizeof(UDumpEmittersCommandlet) == 0x7c);
#else
#include "UnrealEd.h"
#endif



/*-----------------------------------------------------------------------------
	UDumpEmittersCommandlet commandlet.
-----------------------------------------------------------------------------*/
#include "EngineParticleClasses.h"

static const TCHAR* GetParticleModuleAcronym(UParticleModule* Module)
{
	if (!Module)
		return TEXT("");

	if (Module->IsA(UParticleModuleAcceleration::StaticClass()))				return TEXT("IA");
	if (Module->IsA(UParticleModuleAccelerationOverLifetime::StaticClass()))	return TEXT("AOL");
	if (Module->IsA(UParticleModuleAttractorLine::StaticClass()))				return TEXT("AL");
	if (Module->IsA(UParticleModuleAttractorParticle::StaticClass()))			return TEXT("AP");
	if (Module->IsA(UParticleModuleAttractorPoint::StaticClass()))				return TEXT("APT");
	if (Module->IsA(UParticleModuleBeamNoise::StaticClass()))					return TEXT("BN");
	if (Module->IsA(UParticleModuleBeamSource::StaticClass()))					return TEXT("BS");
	if (Module->IsA(UParticleModuleBeamTarget::StaticClass()))					return TEXT("BT");
	if (Module->IsA(UParticleModuleCollision::StaticClass()))					return TEXT("CLS");
	if (Module->IsA(UParticleModuleColor::StaticClass()))						return TEXT("IC");
	if (Module->IsA(UParticleModuleColorByParameter::StaticClass()))			return TEXT("CBP");
	if (Module->IsA(UParticleModuleColorOverLife::StaticClass()))				return TEXT("COL");
	if (Module->IsA(UParticleModuleColorScaleOverLife::StaticClass()))			return TEXT("CSL");
#if !UE3_RETAIL_TD
	if (Module->IsA(UParticleModuleColorScaleOverDensity::StaticClass()))		return TEXT("CSD");
#endif
	if (Module->IsA(UParticleModuleLifetime::StaticClass()))					return TEXT("LT");
	if (Module->IsA(UParticleModuleLocation::StaticClass()))					return TEXT("IL");
	if (Module->IsA(UParticleModuleLocationDirect::StaticClass()))				return TEXT("LD");
	if (Module->IsA(UParticleModuleLocationEmitter::StaticClass()))				return TEXT("LE");
	if (Module->IsA(UParticleModuleLocationPrimitiveCylinder::StaticClass()))	return TEXT("LPC");
	if (Module->IsA(UParticleModuleLocationPrimitiveSphere::StaticClass()))		return TEXT("LPS");
	if (Module->IsA(UParticleModuleMeshRotation::StaticClass()))				return TEXT("IMR");
	if (Module->IsA(UParticleModuleMeshRotationRate::StaticClass()))			return TEXT("IMRR");
	if (Module->IsA(UParticleModuleOrientationAxisLock::StaticClass()))			return TEXT("OAL");
	if (Module->IsA(UParticleModuleRotation::StaticClass()))					return TEXT("IR");
	if (Module->IsA(UParticleModuleRotationOverLifetime::StaticClass()))		return TEXT("ROL");
	if (Module->IsA(UParticleModuleRotationRate::StaticClass()))				return TEXT("IRR");
	if (Module->IsA(UParticleModuleRotationRateMultiplyLife::StaticClass()))	return TEXT("RRML");
	if (Module->IsA(UParticleModuleSize::StaticClass()))						return TEXT("IS");
	if (Module->IsA(UParticleModuleSizeMultiplyLife::StaticClass()))			return TEXT("SML");
	if (Module->IsA(UParticleModuleSizeMultiplyVelocity::StaticClass()))		return TEXT("SMV");
	if (Module->IsA(UParticleModuleSizeScale::StaticClass()))					return TEXT("SS");
#if !UE3_RETAIL_TD
	if (Module->IsA(UParticleModuleSizeScaleOverDensity::StaticClass()))		return TEXT("SOD");
	if (Module->IsA(UParticleModuleStoreSpawnTime::StaticClass()))				return TEXT("SST");
#endif
	if (Module->IsA(UParticleModuleSubUV::StaticClass()))						return TEXT("SUV");
	if (Module->IsA(UParticleModuleSubUVDirect::StaticClass()))					return TEXT("SUVD");
	if (Module->IsA(UParticleModuleSubUVSelect::StaticClass()))					return TEXT("SUVS");
	if (Module->IsA(UParticleModuleTrailSource::StaticClass()))					return TEXT("TS");
	if (Module->IsA(UParticleModuleTrailSpawn::StaticClass()))					return TEXT("TSP");
	if (Module->IsA(UParticleModuleTrailTaper::StaticClass()))					return TEXT("TT");
	if (Module->IsA(UParticleModuleTypeDataBeam::StaticClass()))				return TEXT("TDB");
	if (Module->IsA(UParticleModuleTypeDataBeam2::StaticClass()))				return TEXT("TDB2");
	if (Module->IsA(UParticleModuleTypeDataMesh::StaticClass()))				return TEXT("TDM");
	if (Module->IsA(UParticleModuleTypeDataTrail::StaticClass()))				return TEXT("TDT");
	if (Module->IsA(UParticleModuleVelocity::StaticClass()))					return TEXT("IV");
	if (Module->IsA(UParticleModuleVelocityInheritParent::StaticClass()))		return TEXT("VIP");
	if (Module->IsA(UParticleModuleVelocityOverLifetime::StaticClass()))		return TEXT("VOL");

	return TEXT("???");
}

INT UDumpEmittersCommandlet::Main(const FString& Params)
{
	const TCHAR* Parms = *Params;

	FString						PackageWildcard;
	TArray<UParticleSystem*>	ParticleSystems;
	TArray<UPackage*>			ParticlePackages;
	TArray<FString>				UberModuleList;

	const TCHAR*	CmdLine		= appCmdLine();
	UBOOL			bAllRefs	= FALSE;

	if (ParseParam(CmdLine, TEXT("ALLREFS")))
	{
		bAllRefs	= TRUE;
	}

	while (ParseToken(Parms, PackageWildcard, 0))
	{
		TArray<FString> FilesInPath;

		if (PackageWildcard.Left(1) == TEXT("-"))
		{
			// this is a command-line parameter - skip it
			continue;
		}

		GFileManager->FindFiles(FilesInPath, *PackageWildcard, 1, 0);
		if( FilesInPath.Num() == 0 )
		{
			// if no files were found, it might be an unqualified path; try prepending the .u output path
			// if one were going to make it so that you could use unqualified paths for package types other
			// than ".u", here is where you would do it
			GFileManager->FindFiles(FilesInPath, *(appScriptOutputDir() * PackageWildcard), 1, 0);
		}

		if (FilesInPath.Num() == 0)
		{
			warnf(TEXT("No packages found using '%s'!"), *PackageWildcard);
			continue;
		}

		for (INT FileIndex = 0; FileIndex < FilesInPath.Num(); FileIndex++)
		{
			const FString &Filename = FilesInPath(FileIndex);

			BeginLoad();
			// Assert if package couldn't be opened so we have no chance of messing up saving later packages.
			UPackage* Package = CastChecked<UPackage>(UObject::LoadPackage(NULL, *Filename, 0));
			check(Package);
			EndLoad();

			// Check for particle systems
			if (Package)
			{
				debugf(TEXT("Examining Package %s"), *Package->GetName());

				// Dump the particle systems
				for (TObjectIterator<UParticleSystem> It; It; ++It)
				{
					UParticleSystem* PartSys = Cast<UParticleSystem>(*It);
					check(PartSys->GetOuter());

					// Determine the package it is in...
					UObject*	Outer			= PartSys->GetOuter();
					UPackage*	ParticlePackage = Cast<UPackage>(Outer);
					while (ParticlePackage == NULL)
					{
						Outer			= Outer->GetOuter();
						ParticlePackage = Cast<UPackage>(Outer);
						if (Outer == NULL)
						{
							warnf(TEXT("No package??? %s"), *PartSys->GetName());
							break;
						}
					}

					if (bAllRefs)
					{
						// Find the package the particle is in...
						ParticleSystems.AddUniqueItem(PartSys);
						ParticlePackages.AddUniqueItem(ParticlePackage);
					}
					else
					{
						if (It->IsIn(Package))
						{
							ParticleSystems.AddUniqueItem(PartSys);
							ParticlePackages.AddUniqueItem(Package);
						}
					}
				}
			}

			// Now, dump out the particle systems and the package list.
			debugf(TEXT("**********************************************************************************************\n"));
			debugf(TEXT("                                     PARTICLE SYSTEM LIST                                     \n"));
			debugf(TEXT("**********************************************************************************************\n"));
			debugf(TEXT("ParticleSystem Count %d"), ParticleSystems.Num());
			for (INT PSysIndex = 0; PSysIndex < ParticleSystems.Num(); PSysIndex++)
			{
				UParticleSystem* PSys = ParticleSystems(PSysIndex);
				if (PSys)
				{
					debugf(TEXT("\tParticleSystem %s"), *PSys->GetFullName());

					for (INT EmitterIndex = 0; EmitterIndex < PSys->Emitters.Num(); EmitterIndex++)
					{
						UParticleEmitter* Emitter = PSys->Emitters(EmitterIndex);
						if (Emitter == NULL)
							continue;

						debugf(TEXT("\t\tParticleEmitter %s"), *Emitter->GetName());

						if (Emitter->LODLevels.Num() > 0)
						{
							UParticleLODLevel* LODLevel = Emitter->LODLevels(0);
							if (LODLevel)
							{
								FString	AcronymCollection;

								UParticleModule* Module;
								for (INT ModuleIndex = 0; ModuleIndex < LODLevel->Modules.Num(); ModuleIndex++)
								{
									Module = LODLevel->Modules(ModuleIndex);
									if (Module)
									{
										debugf(TEXT("\t\t\tModule %2d - %48s - %s"), ModuleIndex, *Module->GetName(), GetParticleModuleAcronym(Module));
										AcronymCollection += GetParticleModuleAcronym(Module);
									}
								}

								UberModuleList.AddUniqueItem(AcronymCollection);
							}
						}
					}
				}
			}

			debugf(TEXT("**********************************************************************************************\n"));
			debugf(TEXT("                                         PACKAGE LIST                                         \n"));
			debugf(TEXT("**********************************************************************************************\n"));
			debugf(TEXT("Package Count %d"), ParticlePackages.Num());
			for (INT PackageIndex = 0; PackageIndex < ParticlePackages.Num(); PackageIndex++)
			{
				UPackage* OutPackage	= ParticlePackages(PackageIndex);
				debugf(TEXT("\t%s"), *OutPackage->GetName());
			}

			UObject::CollectGarbage(RF_Native);

			debugf(TEXT("**********************************************************************************************\n"));
			debugf(TEXT("                                       UBER-MODULE LIST                                       \n"));
			debugf(TEXT("**********************************************************************************************\n"));
			debugf(TEXT("UberModule Count %d"), UberModuleList.Num());
			for (INT UberIndex = 0; UberIndex < UberModuleList.Num(); UberIndex++)
			{
				debugf(TEXT("\t%3d - %s"), UberIndex, *UberModuleList(UberIndex));
			}
		}
	}

	return 0;
}

IMPLEMENT_CLASS(UDumpEmittersCommandlet)

#if UE3_RETAIL_TD
namespace UE3::RetailEditor
{
UClass* StaticClassDumpEmittersCommandlet()
{
    return UDumpEmittersCommandlet::StaticClass();
}
}
#endif
