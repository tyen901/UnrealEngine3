#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "EngineMaterialClasses.h"
#include "EngineParticleClasses.h"
#include "../Inc/AnalyzeReferencedContentRetail.h"

using Analysis = UAnalyzeReferencedContentCommandlet;

namespace
{
void AddUsage(Analysis::FUsage& Row, const UObject* Object, UPackage* LevelPackage, UBOOL bScriptReferenced)
{
	if (Row.ResourceType.Len() == 0)
	{
		Row.ResourceType = Object->GetClass()->GetName();
		Row.ResourceName = Object->GetPathName();
	}
	if (LevelPackage)
	{
		Row.Maps.AddUniqueItem(LevelPackage->GetFName());
	}
	Row.bScriptReferenced |= bScriptReferenced;
}

void AddMaterial(TArray<UMaterial*>& Materials, UMaterialInterface* Interface)
{
	if (Interface)
	{
		if (UMaterial* Material = Interface->GetMaterial())
		{
			Materials.AddUniqueItem(Material);
		}
	}
}

INT InstructionCount(const FMeshMaterialShaderMap* MeshMap, FShaderType* Type)
{
	if (MeshMap && Type)
	{
		if (const FShader* Shader = MeshMap->GetShader(Type))
		{
			return Shader->GetNumInstructions();
		}
	}
	return 0;
}

const TCHAR* CompressionFormatName(BYTE Format)
{
	switch (Format)
	{
	case ACF_None: return TEXT("ACF_None");
	case ACF_Float96NoW: return TEXT("ACF_Float96NoW");
	case ACF_Fixed48NoW: return TEXT("ACF_Fixed48NoW");
	case ACF_IntervalFixed32NoW: return TEXT("ACF_IntervalFixed32NoW");
	case ACF_Fixed32NoW: return TEXT("ACF_Fixed32NoW");
	case ACF_Float32NoW: return TEXT("ACF_Float32NoW");
	default: return TEXT("Unknown");
	}
}
}

Analysis::FStaticMeshStats& Analysis::GetStaticMeshStats(UStaticMesh* Mesh, UPackage* LevelPackage, UBOOL bScriptReferenced)
{
	FStaticMeshStats& Row = StaticMeshes.FindOrAdd(Mesh->GetFullName());
	if (!Row.ResourceType.Len())
	{
		if (Mesh->LODModels.Num())
		{
			const TArray<FStaticMeshElement>& Sections = Mesh->LODModels(0).Elements;
			Row.SectionCount = Sections.Num();
			for (INT Index = 0; Index < Sections.Num(); ++Index)
			{
				Row.TriangleCount += Sections(Index).NumTriangles;
				Row.CollisionSectionCount += Sections(Index).EnableCollision != FALSE;
			}
		}
		Row.CollisionPrimitiveCount = Mesh->BodySetup ? Mesh->BodySetup->AggGeom.ConvexElems.Num() : 0;
		Row.ResourceSize = Mesh->GetResourceSize();
	}
	AddUsage(Row, Mesh, LevelPackage, bScriptReferenced);
	return Row;
}

Analysis::FTextureStats& Analysis::GetTextureStats(UTexture* Texture, UPackage* LevelPackage, UBOOL bScriptReferenced)
{
	FTextureStats& Row = Textures.FindOrAdd(Texture->GetFullName());
	if (!Row.ResourceType.Len())
	{
		Row.ResourceSize = Texture->GetResourceSize();
		Row.LODBias = Texture->LODBias;
		Row.LODGroup = Texture->LODGroup;
		const UTexture2D* Texture2D = Cast<UTexture2D>(Texture);
		Row.Format = Texture2D ? GPixelFormats[Texture2D->Format].Name : TEXT("UNKOWN");
	}
	AddUsage(Row, Texture, LevelPackage, bScriptReferenced);
	return Row;
}

Analysis::FMaterialStats& Analysis::GetMaterialStats(UMaterial* Material, UPackage* LevelPackage, UBOOL bScriptReferenced)
{
	const FString Name = Material->GetFullName();
	FMaterialStats& Row = Materials.FindOrAdd(Name);
	if (!Row.ResourceType.Len())
	{
		TArray<UTexture*> MaterialTextures;
#if UE3_RETAIL_TD
		if (const FMaterialResource* Resource = Material->GetMaterialResource(MSQ_HIGH))
		{
			Resource->AppendUsedTextures(Material, MaterialTextures, TRUE);
		}
#else
		Material->GetUsedTextures(MaterialTextures, MSQ_HIGH);
#endif
		TArray<UTexture*> UniqueTextures;
		for (INT Index = 0; Index < MaterialTextures.Num(); ++Index)
		{
			UniqueTextures.AddUniqueItem(MaterialTextures(Index));
		}
		Row.TextureCount = UniqueTextures.Num();
		for (INT Index = 0; Index < UniqueTextures.Num(); ++Index)
		{
			if (UTexture* Texture = UniqueTextures(Index))
			{
				Row.TextureResourceSize += Texture->GetResourceSize();
			}
		}

		if (const FMaterialResource* Resource = Material->GetMaterialResource(MSQ_HIGH))
		{
			Row.TextureSampleCount = Resource->GetUniform2DTextureExpressions().Num()
				+ Resource->GetUniformCubeTextureExpressions().Num();
			Row.MaxTextureDependencyLength = Resource->GetMaxTextureDependencyLength();
			if (const FMaterialShaderMap* ShaderMap = Resource->GetShaderMap())
			{
				const FMeshMaterialShaderMap* MeshMap = ShaderMap->GetMeshShaderMap(&FLocalVertexFactory::StaticType);
				Row.BasePassInstructions = InstructionCount(MeshMap, BasePassShader);
				Row.BasePassLightmapInstructions = InstructionCount(MeshMap, BasePassLightmapShader);
				Row.PointLightShadowMapInstructions = InstructionCount(MeshMap, PointLightShadowMapShader);
			}
		}
	}
	AddUsage(Row, Material, LevelPackage, bScriptReferenced);
	return Row;
}

void Analysis::HandleLighting(AStaticMeshActor* Actor)
{
	const FString Key = Actor->GetFullName();
	if (LightMaps.Find(Key))
	{
		return;
	}
	UStaticMeshComponent* Component = Actor->StaticMeshComponent;
	if (!Component || !Component->StaticMesh || !Component->HasStaticShadowing())
	{
		return;
	}

	UStaticMesh* Mesh = Component->StaticMesh;
	FLightMapStats Row;
	Row.LevelName = Actor->GetOutermost()->GetName();
	Row.StaticMeshActor = Actor->GetName();
	Row.StaticMesh = Mesh->GetName();
	for (INT Index = 0; Index < Min(Mesh->LODModels.Num(), Component->LODData.Num()); ++Index)
	{
		const FLightMapRef& LightMap = Component->LODData(Index).LightMap;
		if (!IsValidRef(LightMap))
		{
			continue;
		}

		const INT Vertices = Mesh->LODModels(Index).NumVertices;
		const INT Coefficients = GSystemSettings.bAllowDirectionalLightMaps
			? NUM_DIRECTIONAL_LIGHTMAP_COEF : NUM_SIMPLE_LIGHTMAP_COEF;
		const INT VertexBytes = Vertices * sizeof(FColor) * Coefficients;
		const auto TextureBytes = [Vertices, Coefficients](INT Width, INT Height)
		{
			constexpr FLOAT Dxt1BytesPerTexel = 0.5f;
			constexpr FLOAT FullMipChainFactor = 4.0f / 3.0f;
			return Width > 0 && Height > 0 && Vertices > 0
				? INT(Width * Height * (Dxt1BytesPerTexel * FullMipChainFactor * Coefficients)) : 0;
		};

		const ELightMapInteractionType Type = LightMap->GetInteraction().GetType();
		if (Type == LMIT_Vertex)
		{
			Row.CurrentLightingType = TEXT("Vertex");
			Row.CurrentBytes = VertexBytes;
		}
		else if (Type == LMIT_Texture)
		{
			INT Width = 0;
			INT Height = 0;
			Component->GetLightMapResolution(Width, Height);
			Row.CurrentLightingType = FString::Printf(TEXT("%d-Texture"), Width);
			Row.CurrentBytes = TextureBytes(Width, Height);
		}
		else
		{
			continue;
		}

		for (INT Resolution = 0; Resolution < FLightMapStats::NumTextureResolutions; ++Resolution)
		{
			const INT Size = FLightMapStats::TextureResolutions[Resolution];
			Row.SavingsByLightingType[Resolution] = Row.CurrentBytes - TextureBytes(Size, Size);
		}
		Row.SavingsByLightingType[FLightMapStats::NumTextureResolutions] = Row.CurrentBytes - VertexBytes;
	}
	LightMaps.Set(Key, Row);
}

void Analysis::HandleParticleSystem(UParticleSystem* System, UPackage* LevelPackage, UBOOL bScriptReferenced)
{
	FParticleStats& Row = Particles.FindOrAdd(System->GetFullName());
	const UBOOL bFirstUse = Row.ResourceType.Len() == 0;
	AddUsage(Row, System, LevelPackage, bScriptReferenced);
	if (bFirstUse)
	{
		FArchiveCountMem Count(System);
		Row.ResourceSize = Count.GetMax();
	}
	const auto UseTextures = [this, &Row](UMaterialInterface* Material)
	{
		if (!Material)
		{
			return;
		}
		TArray<UTexture*> Used;
		Material->GetUsedTextures(Used);
		for (INT Index = 0; Index < Used.Num(); ++Index)
		{
			UTexture* Texture = Used(Index);
			if (!Texture)
			{
				continue;
			}
			Texture->ConditionalPostLoad();
			FTextureToParticleStats& Usage = TextureToParticles.FindOrAdd(Texture->GetFullName());
			if (!Usage.ResourceName.Len())
			{
				Usage.ResourceName = Texture->GetPathName();
				if (const UTexture2D* Texture2D = Cast<UTexture2D>(Texture))
				{
					Usage.Size = FString::Printf(TEXT("%d x %d"), INT(Texture2D->GetSurfaceWidth()), INT(Texture2D->GetSurfaceHeight()));
					Usage.Format = GPixelFormats[Texture2D->Format].Name;
				}
				else
				{
					Usage.Size = TEXT("???");
					Usage.Format = Usage.Size;
				}
			}
			Usage.ParticleSystems.AddUniqueItem(Row.ResourceName);
		}
	};

	for (INT EmitterIndex = 0; EmitterIndex < System->Emitters.Num(); ++EmitterIndex)
	{
		UParticleEmitter* Emitter = System->Emitters(EmitterIndex);
		if (!Emitter)
		{
			continue;
		}
		if (bFirstUse)
		{
			++Row.EmitterCount;
			if (Emitter->LODLevels.Num() && Emitter->LODLevels(0))
			{
				Row.ModuleCount += Emitter->LODLevels(0)->Modules.Num();
			}
		}

		for (INT LODIndex = 0; LODIndex < Emitter->LODLevels.Num(); ++LODIndex)
		{
			UParticleLODLevel* LOD = Emitter->LODLevels(LODIndex);
			if (!LOD)
			{
				continue;
			}
			if (bFirstUse && LOD->bEnabled)
			{
				if (LODIndex == 0)
				{
					const INT Peak = Emitter->InitialAllocationCount > 0
						? Emitter->InitialAllocationCount : LOD->PeakActiveParticles;
					Row.PeakActiveParticles += Peak;
					Row.MaxParticlesDrawnPerFrame += LOD->RequiredModule && LOD->RequiredModule->bUseMaxDrawCount
						? LOD->RequiredModule->MaxDrawCount : Peak;
				}
				for (INT Index = 0; Index < LOD->Modules.Num(); ++Index)
				{
					const UParticleModuleCollision* Collision = Cast<UParticleModuleCollision>(LOD->Modules(Index));
					if (Collision && Collision->bEnabled)
					{
						++Row.CollisionEmitterCount;
						Row.PhysicsEmitterCount += Collision->bApplyPhysics != FALSE;
					}
				}
			}

			if (!Emitter->IsA(UParticleSpriteEmitter::StaticClass()))
			{
				continue;
			}
			if (LOD->RequiredModule)
			{
				UseTextures(LOD->RequiredModule->Material);
			}
			if (LODIndex == 0)
			{
				const UParticleModuleTypeDataMesh* MeshType = Cast<UParticleModuleTypeDataMesh>(LOD->TypeDataModule);
				if (MeshType && MeshType->Mesh && !MeshType->bOverrideMaterial)
				{
					const UStaticMesh* Mesh = MeshType->Mesh;
					for (INT MeshLOD = 0; MeshLOD < Mesh->LODInfo.Num(); ++MeshLOD)
					{
						const TArray<FStaticMeshLODElement>& Elements = Mesh->LODInfo(MeshLOD).Elements;
						for (INT Index = 0; Index < Elements.Num(); ++Index)
						{
							UseTextures(Elements(Index).Material);
						}
					}
				}
			}
		}
	}
}

void Analysis::HandleObject(UObject* Object, UPackage* LevelPackage, UBOOL bScriptReferenced)
{
	if (Object->HasAnyFlags(RF_Marked))
	{
		return;
	}

	const UBOOL bInLevelPackage = LevelPackage && Object->IsIn(LevelPackage);
	if (UParticleSystemComponent* Component = Cast<UParticleSystemComponent>(Object); Component && bInLevelPackage)
	{
		TArray<UStaticMesh*> Meshes;
		for (INT Index = 0; Index < Component->SMComponents.Num(); ++Index)
		{
			UStaticMeshComponent* MeshComponent = Component->SMComponents(Index);
			if (MeshComponent && MeshComponent->StaticMesh)
			{
				Meshes.AddUniqueItem(MeshComponent->StaticMesh);
			}
		}
		for (INT Index = 0; Index < Meshes.Num(); ++Index)
		{
			HandleObject(Meshes(Index), LevelPackage, bScriptReferenced);
			FStaticMeshStats& Row = GetStaticMeshStats(Meshes(Index), LevelPackage, bScriptReferenced);
			++Row.InstanceCount;
			Row.bParticleMesh = TRUE;
		}
	}
	else if (UStaticMesh* Mesh = Cast<UStaticMesh>(Object))
	{
		GetStaticMeshStats(Mesh, LevelPackage, bScriptReferenced);
		TArray<UMaterial*> Used;
		if (Mesh->LODModels.Num())
		{
			const TArray<FStaticMeshElement>& Sections = Mesh->LODModels(0).Elements;
			for (INT Index = 0; Index < Sections.Num(); ++Index)
			{
				AddMaterial(Used, Sections(Index).Material);
			}
		}
		for (INT Index = 0; Index < Used.Num(); ++Index)
		{
			GetMaterialStats(Used(Index), NULL, FALSE).StaticMeshes.AddUniqueItem(Mesh->GetFullName());
		}
	}
	else if (UStaticMeshComponent* Component = Cast<UStaticMeshComponent>(Object); Component && bInLevelPackage)
	{
		if (UStaticMesh* Mesh = Component->StaticMesh)
		{
			TArray<UMaterial*> Used;
			if (Mesh->LODModels.Num())
			{
				for (INT Index = 0; Index < Mesh->LODModels(0).Elements.Num(); ++Index)
				{
					AddMaterial(Used, Component->GetMaterial(Index));
				}
			}
			for (INT Index = 0; Index < Used.Num(); ++Index)
			{
				++GetMaterialStats(Used(Index), NULL, FALSE).StaticMeshInstanceCount;
			}
			if (!Component->GetOuter()->IsA(UParticleSystemComponent::StaticClass()))
			{
				++GetStaticMeshStats(Mesh, LevelPackage, bScriptReferenced).InstanceCount;
			}
		}
	}
	else if (AStaticMeshActor* Actor = Cast<AStaticMeshActor>(Object); Actor && bInLevelPackage)
	{
		HandleLighting(Actor);
	}
	else if (UMaterial* Material = Cast<UMaterial>(Object))
	{
		GetMaterialStats(Material, LevelPackage, bScriptReferenced);
		TArray<UTexture*> Used;
		Material->GetUsedTextures(Used);
		const FString MaterialName = Material->GetFullName();
		for (INT Index = 0; Index < Used.Num(); ++Index)
		{
			if (UTexture* Texture = Used(Index))
			{
				GetTextureStats(Texture, NULL, FALSE).Materials.AddUniqueItem(MaterialName);
			}
		}
	}
	else if (UTexture* Texture = Cast<UTexture>(Object))
	{
		GetTextureStats(Texture, LevelPackage, bScriptReferenced);
	}
	else if (ABrush* Brush = Cast<ABrush>(Object); Brush && bInLevelPackage)
	{
		TArray<UMaterial*> Used;
		if (Brush->Brush && Brush->Brush->Polys)
		{
			const TArray<FPoly>& Polys = Brush->Brush->Polys->Element;
			for (INT Index = 0; Index < Polys.Num(); ++Index)
			{
				AddMaterial(Used, Polys(Index).Material);
			}
		}
		for (INT Index = 0; Index < Used.Num(); ++Index)
		{
			++GetMaterialStats(Used(Index), NULL, FALSE).BrushCount;
		}
	}
	else if (UParticleSystem* System = Cast<UParticleSystem>(Object))
	{
		HandleParticleSystem(System, LevelPackage, bScriptReferenced);
	}
	else if (UAnimSequence* Sequence = Cast<UAnimSequence>(Object); Sequence && bInLevelPackage)
	{
		FAnimStats& Row = Animations.FindOrAdd(Sequence->GetFullName());
		const UBOOL bFirstUse = Row.ResourceType.Len() == 0;
		AddUsage(Row, Sequence, LevelPackage, bScriptReferenced);
		if (bFirstUse)
		{
			Row.ResourceName = Sequence->GetOuter()->GetPathName() + TEXT(".") + Sequence->SequenceName.ToString();
			Row.TranslationFormat = CompressionFormatName(Sequence->TranslationCompressionFormat);
			Row.RotationFormat = CompressionFormatName(Sequence->RotationCompressionFormat);
			Row.CompressionScheme = Sequence->CompressionScheme ? Sequence->CompressionScheme->GetClass()->GetName() : TEXT("");
			Row.AnimationSize = Sequence->GetResourceSize();
		}
	}
	else if (ULevel* Level = Cast<ULevel>(Object))
	{
		for (TMultiMap<UStaticMesh*, FCachedPhysSMData>::TIterator It(Level->CachedPhysSMDataMap); It; ++It)
		{
			if (UStaticMesh* Mesh = It.Key())
			{
				FStaticMeshStats& Row = GetStaticMeshStats(Mesh, LevelPackage, bScriptReferenced);
				const FVector Scale = It.Value().Scale3D;
				INT Index = 0;
				while (Index < Row.Scales.Num() && !(Row.Scales(Index) - Scale).IsNearlyZero())
				{
					++Index;
				}
				if (Index == Row.Scales.Num())
				{
					Row.Scales.AddItem(Scale);
				}
			}
		}
	}
}
