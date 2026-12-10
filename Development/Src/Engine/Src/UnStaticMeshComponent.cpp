/*=============================================================================
	UnStaticMeshComponent.cpp: Retail static mesh component and instance data.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

#if UE3_RETAIL_TD
void UStaticMeshComponent::SetLODDataCount(UINT MinSize, UINT MaxSize)
{
	if (MaxSize < (UINT)LODData.Num())
	{
		LODData.Remove(MaxSize, LODData.Num() - MaxSize);
	}
	if (MinSize > (UINT)LODData.Num())
	{
		LODData.Reserve(MinSize);
		while ((UINT)LODData.Num() < MinSize)
		{
			new (LODData) FStaticMeshComponentLODInfo();
		}
	}
}
#endif

void UStaticMeshComponent::InvalidateLightingCache()
{
#if UE3_RETAIL_TD
	Modify(FALSE);
	if (GEngine->bKeepLighting)
	{
		return;
	}
#else
	UBOOL bHasStaticLightingData = IrrelevantLights.Num() > 0;
	for(INT i = 0; i < LODData.Num() && !bHasStaticLightingData; i++)
	{
		bHasStaticLightingData = bHasStaticLightingData || LODData(i).ShadowMaps.Num() > 0;
		bHasStaticLightingData = bHasStaticLightingData || LODData(i).ShadowVertexBuffers.Num() > 0;
		bHasStaticLightingData = bHasStaticLightingData || IsValidRef(LODData(i).LightMap);
	}
	if (!bHasStaticLightingData)
	{
		return;
	}
	Modify(TRUE);
#endif
	MarkLightingRequiringRebuild();

	// Detach the component from the scene for the duration of this function.
	FComponentReattachContext ReattachContext(this);

	Super::InvalidateLightingCache();

	// Discard all cached lighting.
	IrrelevantLights.Empty();
	for(INT i = 0; i < LODData.Num(); i++)
	{
		FStaticMeshComponentLODInfo& LODDataElement = LODData(i);
		LODDataElement.ShadowMaps.Empty();
		LODDataElement.ShadowVertexBuffers.Empty();
		LODDataElement.LightMap = NULL;
	}
}

void UStaticMeshComponent::GetStaticTriangles(FPrimitiveTriangleDefinitionInterface* PTDI) const
{
	if(StaticMesh && StaticMesh->LODModels.Num() > 0)
	{
		const INT LODIndex = 0;
		const FStaticMeshRenderData& LODRenderData = StaticMesh->LODModels(LODIndex);

		// Compute the primitive transform's inverse transpose, for transforming normals.
		const FMatrix LocalToWorldInverseTranspose = LocalToWorld.Inverse().Transpose();

		// Reverse triangle vertex windings if the primitive is negatively scaled.
		const UBOOL bReverseWinding = LocalToWorldDeterminant < 0.0f;

		// Iterate over the static mesh's triangles.
		const INT NumTriangles = LODRenderData.GetTriangleCount();
		for(INT TriangleIndex = 0;TriangleIndex < NumTriangles;TriangleIndex++)
		{
			// Lookup the triangle's vertices;
			FPrimitiveTriangleVertex Vertices[3];
			for(INT TriangleVertexIndex = 0;TriangleVertexIndex < 3;TriangleVertexIndex++)
			{
				const WORD VertexIndex = LODRenderData.IndexBuffer.Indices(TriangleIndex * 3 + TriangleVertexIndex);
				FPrimitiveTriangleVertex& Vertex = Vertices[bReverseWinding ? 2 - TriangleVertexIndex : TriangleVertexIndex];

				Vertex.WorldPosition = LocalToWorld.TransformFVector(LODRenderData.PositionVertexBuffer.VertexPosition(VertexIndex));
				Vertex.WorldTangentX = LocalToWorld.TransformNormal(LODRenderData.VertexBuffer.VertexTangentX(VertexIndex)).SafeNormal();
				Vertex.WorldTangentY = LocalToWorld.TransformNormal(LODRenderData.VertexBuffer.VertexTangentY(VertexIndex)).SafeNormal();
				Vertex.WorldTangentZ = LocalToWorldInverseTranspose.TransformNormal(LODRenderData.VertexBuffer.VertexTangentZ(VertexIndex)).SafeNormal();
			}

			// Pass the triangle to the caller's interface.
			PTDI->DefineTriangle(
				Vertices[0],
				Vertices[1],
				Vertices[2]
				);
		}
	}
}

#if UE3_RETAIL_TD
#include "EngineDecalClasses.h"

#if PLATFORM_32BITS
static_assert(sizeof(FStaticMeshComponentLODInfo) == 0x1c, "Retail mesh instance LOD stride");
static_assert(offsetof(FStaticMeshComponentLODInfo, ShadowVertexBuffers) == 0x0c, "Retail vertex shadow references");
static_assert(offsetof(FStaticMeshComponentLODInfo, LightMap) == 0x18, "Retail LOD light map");
static_assert(sizeof(UStaticMeshComponent) == 0x210, "Retail StaticMeshComponent allocation");
static_assert(offsetof(UStaticMeshComponent, ForcedLodModel) == 0x1c8, "Retail forced LOD");
static_assert(offsetof(UStaticMeshComponent, PreviousLODLevel) == 0x1cc, "Retail prior LOD");
static_assert(offsetof(UStaticMeshComponent, StaticMesh) == 0x1d0, "Retail mesh property");
static_assert(offsetof(UStaticMeshComponent, WireframeColor) == 0x1d4, "Retail wireframe property");
static_assert(offsetof(UStaticMeshComponent, OverriddenLightMapResolution) == 0x1dc, "Retail lightmap resolution");
static_assert(offsetof(UStaticMeshComponent, SubDivisionStepSize) == 0x1e0, "Retail vertex light step");
static_assert(offsetof(UStaticMeshComponent, MinSubDivisions) == 0x1e4, "Retail minimum light subdivisions");
static_assert(offsetof(UStaticMeshComponent, MaxSubDivisions) == 0x1e8, "Retail maximum light subdivisions");
static_assert(offsetof(UStaticMeshComponent, IrrelevantLights) == 0x1f0, "Retail irrelevant light references");
static_assert(offsetof(UStaticMeshComponent, LODData) == 0x1fc, "Retail instance LOD maps");
#endif

UStaticMeshComponent::UStaticMeshComponent()
{
}

void UStaticMeshComponent::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	Ar << LODData;
	if (StaticMesh)
	{
		StaticMesh->bNeedsCPUAccess = bAcceptsDecals && bAcceptsDecalsDuringGameplay;
	}
}

void UStaticMeshComponent::InitLightMapResources()
{
	for (INT LODIndex = 0; LODIndex < LODData.Num(); ++LODIndex)
	{
		if (LODData(LODIndex).LightMap)
		{
			LODData(LODIndex).LightMap->InitResources();
		}
	}
}

void UStaticMeshComponent::PostLoad()
{
	Super::PostLoad();
	InitLightMapResources();
}

void UStaticMeshComponent::PostEditUndo()
{
	InitLightMapResources();
	Super::PostEditUndo();
}

void UStaticMeshComponent::AddReferencedObjects(TArray<UObject*>& ObjectArray)
{
	for (INT LODIndex = 0; LODIndex < LODData.Num(); ++LODIndex)
	{
		if (LODData(LODIndex).LightMap)
		{
			LODData(LODIndex).LightMap->AddReferencedObjects(ObjectArray);
		}
	}
}

UBOOL UStaticMeshComponent::AreNativePropertiesIdenticalTo(UComponent* Other) const
{
	return Super::AreNativePropertiesIdenticalTo(Other)
		&& !LODData.Num() && !static_cast<UStaticMeshComponent*>(Other)->LODData.Num();
}

void UStaticMeshComponent::Attach()
{
	for (INT LODIndex = 0; LODIndex < LODData.Num(); ++LODIndex)
	{
		FStaticMeshComponentLODInfo& LOD = LODData(LODIndex);
		if (LOD.LightMap && LODIndex < StaticMesh->LODModels.Num())
		{
			const FLightMap1D* VertexLightMap = LOD.LightMap->GetLightMap1D();
			if (LODData.Num() != StaticMesh->LODModels.Num() ||
				(VertexLightMap && VertexLightMap->NumSamples() != StaticMesh->LODModels(LODIndex).NumVertices))
			{
				LOD.LightMap = NULL;
			}
		}
	}
	TickGroup = TickGroup < TG_PostAsyncWork ? (BlockActors ? TG_PreAsyncWork : TG_DuringAsyncWork) : TG_PostAsyncWork;
	Super::Attach();
}

UBOOL UStaticMeshComponent::SetStaticMesh(UStaticMesh* NewMesh)
{
	if (NewMesh == StaticMesh || (Owner && Owner->IsStatic()))
	{
		return FALSE;
	}

	TermComponentRBPhys(NULL);
	{
		FComponentReattachContext Reattach(this);
		StaticMesh = NewMesh;
	}
	if (IsAttached())
	{
		InitComponentRBPhys(Owner && Owner->Physics != PHYS_RigidBody);
	}
	return TRUE;
}

void UStaticMeshComponent::execSetStaticMesh(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UStaticMesh, NewMesh);
	P_FINISH;
	*(UBOOL*)Result = SetStaticMesh(NewMesh);
}
IMPLEMENT_FUNCTION(UStaticMeshComponent, INDEX_NONE, execSetStaticMesh);

void UStaticMeshComponent::execDisableRBCollisionWithSMC(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UStaticMeshComponent, OtherSMC);
	P_GET_UBOOL(bDisabled);
	P_FINISH;
	DisableRBCollisionWithSMC(OtherSMC, bDisabled);
}
IMPLEMENT_FUNCTION(UStaticMeshComponent, INDEX_NONE, execDisableRBCollisionWithSMC);

namespace
{
const Native* FindStaticMeshComponentNative(const TCHAR* Name)
{
	static const Native DisableRBCollision = static_cast<Native>(&UStaticMeshComponent::execDisableRBCollisionWithSMC);
	static const Native SetStaticMesh = static_cast<Native>(&UStaticMeshComponent::execSetStaticMesh);
	if (appStrcmp(Name, TEXT("intUStaticMeshComponentexecDisableRBCollisionWithSMC")) == 0)
	{
		return &DisableRBCollision;
	}
	if (appStrcmp(Name, TEXT("intUStaticMeshComponentexecSetStaticMesh")) == 0)
	{
		return &SetStaticMesh;
	}
	return NULL;
}
}

void InitializeRetailStaticMeshComponentRegistrant(INT& Lookup)
{
	UStaticMeshComponent::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindStaticMeshComponentNative);
}

INT UStaticMeshComponent::GetNumElements() const
{
	return StaticMesh ? StaticMesh->LODModels(0).Elements.Num() : 0;
}

UMaterialInterface* UStaticMeshComponent::GetMaterial(INT MaterialIndex) const
{
	return GetMaterial(MaterialIndex, 0);
}

UMaterialInterface* UStaticMeshComponent::GetMaterial(INT MaterialIndex, INT LOD) const
{
	if (Materials.IsValidIndex(MaterialIndex) && Materials(MaterialIndex))
	{
		return Materials(MaterialIndex);
	}
	if (StaticMesh && LOD < StaticMesh->LODModels.Num())
	{
		// The renderer and collision data pass the authored material slot, not a section ordinal.
		const TArray<FStaticMeshElement>& Elements = StaticMesh->LODModels(LOD).Elements;
		for (INT ElementIndex = 0; ElementIndex < Elements.Num(); ++ElementIndex)
		{
			const FStaticMeshElement& Element = Elements(ElementIndex);
			if (Element.MaterialIndex == MaterialIndex)
			{
				return Element.Material;
			}
		}
	}
	return NULL;
}

UBOOL UStaticMeshComponent::UsesOnlyUnlitMaterials() const
{
	if (!StaticMesh)
	{
		return FALSE;
	}
	for (INT ElementIndex = 0; ElementIndex < GetNumElements(); ++ElementIndex)
	{
		UMaterialInterface* Interface = GetMaterial(StaticMesh->LODModels(0).Elements(ElementIndex).MaterialIndex);
		UMaterial* Material = Interface ? Interface->GetMaterial() : NULL;
		if (!Material || Material->LightingModel != MLM_Unlit)
		{
			return FALSE;
		}
	}
	return TRUE;
}

UBOOL UStaticMeshComponent::GetLightMapResolution(INT& Width, INT& Height) const
{
	Width = Height = StaticMesh
		? (bOverrideLightMapResolution ? OverriddenLightMapResolution : StaticMesh->LightMapResolution)
		: 0;
	return FALSE;
}

void UStaticMeshComponent::GetLightAndShadowMapMemoryUsage(INT& LightMapMemoryUsage, INT& ShadowMapMemoryUsage) const
{
	LightMapMemoryUsage = ShadowMapMemoryUsage = 0;
	if (!HasStaticShadowing() || !StaticMesh)
	{
		return;
	}

	INT Width, Height;
	GetLightMapResolution(Width, Height);
	const FStaticMeshRenderData& LOD = StaticMesh->LODModels(0);
	const INT Coefficients = GSystemSettings.bAllowDirectionalLightMaps ? NUM_DIRECTIONAL_LIGHTMAP_COEF : 1;
	if (Width > 0 && Height > 0 && StaticMesh->LightMapCoordinateIndex >= 0 &&
		UINT(StaticMesh->LightMapCoordinateIndex) < LOD.VertexBuffer.GetNumTexCoords())
	{
		const FLOAT LightMapBytesPerTexel = 0.665f;
		const FLOAT ShadowMapBytesPerTexel = 1.33f;
		const FLOAT ShadowMapBytes = FLOAT(Width) * FLOAT(Height) * ShadowMapBytesPerTexel;
		const FLOAT LightMapBytes = static_cast<FLOAT>(static_cast<long double>(Coefficients) * Width * Height * LightMapBytesPerTexel);
		ShadowMapMemoryUsage = appTrunc(ShadowMapBytes);
		LightMapMemoryUsage = appTrunc(LightMapBytes);
	}
	else
	{
		ShadowMapMemoryUsage = LOD.NumVertices * sizeof(FColor);
		LightMapMemoryUsage = Coefficients * LOD.NumVertices * sizeof(FColor);
	}
}

void UStaticMeshComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	OverriddenLightMapResolution = OverriddenLightMapResolution > 0
		? appRoundUpToPowerOfTwo(OverriddenLightMapResolution) : 0;
	for (INT MaterialIndex = 0; MaterialIndex < Materials.Num(); ++MaterialIndex)
	{
		if (Materials(MaterialIndex) && Materials(MaterialIndex)->IsA(UDecalMaterial::StaticClass()))
		{
			Materials(MaterialIndex) = NULL;
		}
	}
	SubDivisionStepSize = Clamp(SubDivisionStepSize, 1, 128);
	MaxSubDivisions = Clamp(MaxSubDivisions, 2, 50);
	MinSubDivisions = Clamp(MinSubDivisions, 2, MaxSubDivisions);
	if (StaticMesh)
	{
		StaticMesh->bNeedsCPUAccess = bAcceptsDecals && bAcceptsDecalsDuringGameplay;
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void UStaticMeshComponent::StripData(UE3::EPlatformType, UBOOL)
{
	for (INT LODIndex = 0; LODIndex < LODData.Num(); ++LODIndex)
	{
		if (LODData(LODIndex).LightMap)
		{
			LODData(LODIndex).LightMap->LightGuids.Empty();
		}
	}
	IrrelevantLights.Empty();
}

UBOOL UStaticMeshComponent::IsValidComponent() const
{
	return StaticMesh && StaticMesh->LODModels.Num() && StaticMesh->LODModels(0).NumVertices > 0 && Super::IsValidComponent();
}

URB_BodySetup* UStaticMeshComponent::GetRBBodySetup()
{
	return StaticMesh ? StaticMesh->BodySetup : NULL;
}

#endif

void UStaticMeshComponent::GetUsedMaterials(TArray<UMaterialInterface*>& OutMaterials) const
{
	if (StaticMesh)
	{
		for (INT LODIndex = 0; LODIndex < StaticMesh->LODModels.Num(); ++LODIndex)
		{
			const TArray<FStaticMeshElement>& Elements = StaticMesh->LODModels(LODIndex).Elements;
			for (INT ElementIndex = 0; ElementIndex < Elements.Num(); ++ElementIndex)
			{
#if UE3_RETAIL_TD
				OutMaterials.AddItem(GetMaterial(Elements(ElementIndex).MaterialIndex, LODIndex));
#else
				OutMaterials.AddItem(GetMaterial(ElementIndex, LODIndex));
#endif
			}
		}
	}
}

void UStaticMeshComponent::UpdateBounds()
{
	if(StaticMesh)
	{
		// Graphics bounds.
#if !UE3_RETAIL_TD
		FBoxSphereBounds OriginalBounds = Bounds;
#endif
		Bounds = StaticMesh->Bounds.TransformBy(LocalToWorld);

		// Add bounds of collision geometry (if present).
		if(StaticMesh->BodySetup)
		{
			FMatrix Transform;
			FVector Scale3D;
			GetTransformAndScale(Transform, Scale3D);

			FBox AggGeomBox = StaticMesh->BodySetup->AggGeom.CalcAABB(Transform, Scale3D);
#if UE3_RETAIL_TD
			Bounds = LegacyUnion(Bounds,FBoxSphereBounds(AggGeomBox));
#else
			if (AggGeomBox.IsValid)
			{
				Bounds = LegacyUnion(Bounds,FBoxSphereBounds(AggGeomBox));
			}
#endif
		}

		// Takes into account that the static mesh collision code nudges collisions out by up to 1 unit.
		Bounds.BoxExtent += FVector(1,1,1);
		Bounds.SphereRadius += 1.0f;
#if !UE3_RETAIL_TD
		Bounds.BoxExtent *= BoundsScale;
		Bounds.SphereRadius *= BoundsScale;

#if !CONSOLE
		if ( !GIsGame && Scene->GetWorld() == GWorld &&
			(OriginalBounds.Origin.Equals(Bounds.Origin) == FALSE || OriginalBounds.BoxExtent.Equals(Bounds.BoxExtent) == FALSE) )
		{
			ULevel::TriggerStreamingDataRebuild();
		}
#endif
#endif
	}
	else
	{
		Super::UpdateBounds();
	}
}

#if UE3_RETAIL_TD
void UStaticMeshComponent::GetStreamingTextureInfo(TArray<FStreamingTexturePrimitiveInfo>& OutStreamingTextures) const
{
	if (bIgnoreInstanceForTextureStreaming)
	{
		return;
	}

	const INT LightMapUVIndex = Clamp<INT>(StaticMesh->LightMapCoordinateIndex, 0, 3);
	const FLOAT MaxAxisScale = LocalToWorld.GetMaximumAxisScale();
	const FLOAT TexelFactor = StaticMesh->GetStreamingTextureFactor(LightMapUVIndex == 0 ? 1 : 0) * MaxAxisScale;
	const FSphere Sphere = Bounds.GetSphere();
	const FStaticMeshRenderData& LOD = StaticMesh->LODModels(0);
	for (INT ElementIndex = 0; ElementIndex < LOD.Elements.Num(); ++ElementIndex)
	{
		UMaterialInterface* Material = GetMaterial(LOD.Elements(ElementIndex).MaterialIndex);
		if (!Material)
		{
			Material = GEngine->DefaultMaterial;
		}

		TArray<UTexture*> Textures;
		Material->GetUsedTextures(Textures, TRUE);
		for (INT Index = 0; Index < Textures.Num(); ++Index)
		{
			FStreamingTexturePrimitiveInfo& Info = *new(OutStreamingTextures) FStreamingTexturePrimitiveInfo;
			Info.Texture = Textures(Index);
			Info.Bounds = Sphere;
			Info.TexelFactor = TexelFactor;
		}
	}

	const FLOAT WorldLightMapFactor = StaticMesh->GetStreamingTextureFactor(LightMapUVIndex) * MaxAxisScale;
	if (IsRetailLightMapStreamingEnabled())
	{
		for (INT LODIndex = 0; LODIndex < LODData.Num(); ++LODIndex)
		{
			FLightMap* LightMap = LODData(LODIndex).LightMap.GetReference();
			FLightMap2D* LightMap2D = LightMap ? LightMap->GetLightMap2D() : NULL;
			if (!LightMap2D)
			{
				continue;
			}
			const FVector2D& UVScale = LightMap2D->GetCoordinateScale();
			const FLOAT MinUVScale = Min(UVScale.X, UVScale.Y);
			const FLOAT LightMapTexelFactor = (WorldLightMapFactor / (MinUVScale > 0.f ? MinUVScale : 1.f)) * 0.25f;
			for (UINT BasisIndex = 0; BasisIndex < NUM_DIRECTIONAL_LIGHTMAP_COEF; ++BasisIndex)
			{
				if (UTexture2D* Texture = LightMap2D->GetTexture(BasisIndex))
				{
					FStreamingTexturePrimitiveInfo& Info = *new(OutStreamingTextures) FStreamingTexturePrimitiveInfo;
					Info.Texture = Texture;
					Info.Bounds = Sphere;
					Info.TexelFactor = LightMapTexelFactor;
				}
			}
		}
	}
}
#endif

FKCachedConvexData* UStaticMeshComponent::GetCachedPhysConvexData(const FVector& InScale3D)
{
#if WITH_NOVODEX
	if (StaticMesh)
	{
		URB_BodySetup* Setup = StaticMesh->BodySetup;
		if (bUsePrecookedPhysData && Setup &&
			Setup->PreCachedPhysDataVersion == GCurrentCachedPhysDataVersion &&
			Setup->PreCachedPhysScale.Num() == Setup->PreCachedPhysData.Num())
		{
			for (INT Index = 0; Index < Setup->PreCachedPhysScale.Num(); ++Index)
			{
				if ((Setup->PreCachedPhysScale(Index) - InScale3D).IsNearlyZero())
				{
					return &Setup->PreCachedPhysData(Index);
				}
			}
		}
		if (Owner)
		{
			ULevel* Level = Owner->GetLevel();
			check(Level);
			return Level->FindPhysStaticMeshCachedData(StaticMesh, InScale3D);
		}
	}
#endif
	return NULL;
}
