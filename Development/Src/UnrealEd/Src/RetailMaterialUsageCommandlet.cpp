#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "../Inc/SavePackageHelper.h"
#include "EngineAnimClasses.h"
#include "EngineMaterialClasses.h"
#include "EngineParticleClasses.h"
#include "EngineSequenceClassesProfile.h"
#include "RetailFoliage.h"
#include "SpeedTree.h"
#include "UnModelResources.h"
#include "UnStaticMesh.h"
#include "UnTerrain.h"

namespace UE3::RetailEditor
{
BEGIN_COMMANDLET(SetMaterialUsage,Editor)
END_COMMANDLET
IMPLEMENT_CLASS(USetMaterialUsageCommandlet)
static_assert(sizeof(USetMaterialUsageCommandlet) == 0x7c);

namespace
{
enum EUse
{
	USE_Skeletal = 1 << 0,
	USE_Sprite = 1 << 1,
	USE_BeamTrail = 1 << 2,
	USE_SubUV = 1 << 3,
	USE_StaticLighting = 1 << 4
};

const DWORD ParticleUses = USE_Sprite | USE_BeamTrail | USE_SubUV;
typedef TMap<FString, DWORD> FMaterialUseByPath;
typedef TMap<FName, FMaterialUseByPath> FMaterialUseByPackage;

void RecordUse(FMaterialUseByPackage& Packages, UMaterialInterface* Interface, DWORD Uses)
{
	UMaterial* Material = Interface ? Interface->GetMaterial() : NULL;
	if (!Material)
	{
		return;
	}
	const FName PackageName = Material->GetOutermost()->GetFName();
	FMaterialUseByPath* Package = Packages.Find(PackageName);
	if (!Package)
	{
		Package = &Packages.Set(PackageName, FMaterialUseByPath());
	}
	const FString Path = Material->GetPathName();
	Package->Set(Path, Package->FindRef(Path) | Uses);
}

UMaterialInterface* GetFirstMeshMaterial(UStaticMesh* Mesh)
{
	if (Mesh && Mesh->LODModels.Num() && Mesh->LODModels(0).Elements.Num())
	{
		return Mesh->LODModels(0).Elements(0).Material;
	}
	return NULL;
}

void ScanObject(FMaterialUseByPackage& Packages, UObject& Object)
{
	if (USkeletalMeshComponent* Component = Cast<USkeletalMeshComponent>(&Object))
	{
		for (INT Index = 0; Index < Component->Materials.Num(); ++Index)
		{
			RecordUse(Packages, Component->Materials(Index), USE_Skeletal);
		}
	}
	else if (USkeletalMesh* Mesh = Cast<USkeletalMesh>(&Object))
	{
		for (INT Index = 0; Index < Mesh->Materials.Num(); ++Index)
		{
			RecordUse(Packages, Mesh->Materials(Index), USE_Skeletal);
		}
	}
	else if (UParticleSpriteEmitter* Emitter = Cast<UParticleSpriteEmitter>(&Object))
	{
		DWORD Uses = 0;
		for (INT Index = 0; Index < Emitter->LODLevels.Num(); ++Index)
		{
			UParticleLODLevel* LOD = Emitter->LODLevels(Index);
			if (!LOD || !LOD->RequiredModule || !LOD->RequiredModule->Material)
			{
				continue;
			}
			if (Cast<UParticleModuleTypeDataBeam2>(LOD->TypeDataModule) ||
				Cast<UParticleModuleTypeDataTrail2>(LOD->TypeDataModule))
			{
				Uses |= USE_BeamTrail;
			}
			else if (LOD->RequiredModule->InterpolationMethod != PSUVIM_None)
			{
				Uses |= USE_SubUV;
			}
			else
			{
				Uses |= USE_Sprite;
			}
			RecordUse(Packages, LOD->RequiredModule->Material, Uses);
		}
	}
	else if (UModelComponent* Model = Cast<UModelComponent>(&Object))
	{
		for (INT Index = 0; Index < Model->GetElements().Num(); ++Index)
		{
			RecordUse(Packages, Model->GetElements()(Index).Material, USE_StaticLighting);
		}
	}
	else if (UStaticMeshComponent* Static = Cast<UStaticMeshComponent>(&Object))
	{
		if (!Static->IsValidComponent())
		{
			return;
		}
		for (INT LODIndex = 0; LODIndex < Static->LODData.Num(); ++LODIndex)
		{
			const FStaticMeshComponentLODInfo& LOD = Static->LODData(LODIndex);
			if (IsValidRef(LOD.LightMap) || LOD.ShadowMaps.Num() || LOD.ShadowVertexBuffers.Num())
			{
				for (INT Element = 0; Element < Static->GetNumElements(); ++Element)
				{
					RecordUse(Packages, Static->GetMaterial(Element), USE_StaticLighting);
				}
				break;
			}
		}
	}
	else if (UTerrainMaterial* TerrainMaterial = Cast<UTerrainMaterial>(&Object))
	{
		for (INT Index = 0; Index < TerrainMaterial->FoliageMeshes.Num(); ++Index)
		{
			const FTerrainFoliageMesh& Foliage = TerrainMaterial->FoliageMeshes(Index);
			RecordUse(Packages, Foliage.Material ? Foliage.Material : GetFirstMeshMaterial(Foliage.StaticMesh), USE_StaticLighting);
		}
	}
	else if (UFoliageComponent* Foliage = Cast<UFoliageComponent>(&Object))
	{
		if (Foliage->IsValidComponent())
		{
			RecordUse(Packages, Foliage->Material ? Foliage->Material : GetFirstMeshMaterial(Foliage->InstanceStaticMesh),
				USE_StaticLighting);
		}
	}
	else if (!Cast<USpeedTreeComponent>(&Object))
	{
		if (USeqAct_SetMaterial* Action = Cast<USeqAct_SetMaterial>(&Object))
		{
			for (INT Index = 0; Index < Action->Targets.Num(); ++Index)
			{
				if (Cast<ASkeletalMeshActor>(Action->Targets(Index)))
				{
					RecordUse(Packages, Action->NewMaterial, USE_Skeletal);
					break;
				}
			}
		}
	}
}

void ApplyUses(UMaterial& Material, DWORD Uses)
{
	const DWORD OldParticleUses = (Material.bUsedWithParticleSprites ? USE_Sprite : 0) |
		(Material.bUsedWithBeamTrails ? USE_BeamTrail : 0) |
		(Material.bUsedWithParticleSubUV ? USE_SubUV : 0);
	if ((OldParticleUses & ~Uses & ParticleUses) &&
		Material.GetPathName() != TEXT("EngineMaterials.DefaultParticle"))
	{
		Material.bUsedWithParticleSprites = FALSE;
		Material.bUsedWithBeamTrails = FALSE;
		Material.bUsedWithParticleSubUV = FALSE;
		Material.MarkPackageDirty();
	}

	const struct
	{
		DWORD Bit;
		EMaterialUsage Usage;
	} Flags[] = {
		{ USE_Skeletal, MATUSAGE_SkeletalMesh },
		{ USE_Sprite, MATUSAGE_ParticleSprites },
		{ USE_BeamTrail, MATUSAGE_BeamTrails },
		{ USE_SubUV, MATUSAGE_ParticleSubUV },
		{ USE_StaticLighting, MATUSAGE_StaticLighting },
	};
	for (const auto& Flag : Flags)
	{
		if (Uses & Flag.Bit)
		{
			Material.CheckMaterialUsage(Flag.Usage);
		}
	}
}
}

INT USetMaterialUsageCommandlet::Main(const FString&)
{
	const TArray<FString> Files = GPackageFileCache->GetPackageFileList();
	FMaterialUseByPackage Packages;
	INT Result = 0;
	for (INT FileIndex = 0; FileIndex < Files.Num(); ++FileIndex)
	{
		UPackage* Package = LoadPackage(NULL, *Files(FileIndex), LOAD_None);
		if (!Package)
		{
			warnf(NAME_Error, TEXT("Could not load %s for the material usage scan"), *Files(FileIndex));
			Result = 1;
			continue;
		}
		for (FObjectIterator It; It; ++It)
		{
			if (It->IsIn(Package))
			{
				ScanObject(Packages, **It);
			}
		}
		CollectGarbage(RF_Native);
	}

	for (FMaterialUseByPackage::TConstIterator It(Packages); It; ++It)
	{
		FString Filename;
		if (!GPackageFileCache->FindPackageFile(*It.Key().ToString(), NULL, Filename))
		{
			warnf(NAME_Error, TEXT("No source package for %s"), *It.Key().ToString());
			Result = 1;
			continue;
		}
		UPackage* Package = LoadPackage(NULL, *Filename, LOAD_None);
		if (!Package)
		{
			Result = 1;
			continue;
		}
		for (TObjectIterator<UMaterial> Mat; Mat; ++Mat)
		{
			if (Mat->IsIn(Package))
			{
				ApplyUses(**Mat, It.Value().FindRef(Mat->GetPathName()));
			}
		}
		if (Package->IsDirty() && !SavePackageHelper(Package, Filename))
		{
			warnf(NAME_Error, TEXT("Could not save material usage changes to %s"), *Filename);
			Result = 1;
		}
		CollectGarbage(RF_Native);
	}
	return Result;
}

UClass* StaticClassSetMaterialUsageCommandlet() { return USetMaterialUsageCommandlet::StaticClass(); }
}
#endif
