#include "EnginePrivate.h"
#include "EngineDecalClasses.h"
#include "UnDecalRenderData.h"

void UDecalComponent::FreeStaticReceivers()
{
	for (INT Index = 0; Index < StaticReceivers.Num(); ++Index)
	{
		delete StaticReceivers(Index);
	}
	StaticReceivers.Empty();
}

#if UE3_RETAIL_TD

static_assert(sizeof(UDecalComponent) == 0x2b0);
static_assert(offsetof(UDecalComponent, Width) == 0x1c0);
static_assert(offsetof(UDecalComponent, Location) == 0x1e8);
static_assert(offsetof(UDecalComponent, HitLocation) == 0x200);
static_assert(offsetof(UDecalComponent, HitComponent) == 0x234);
static_assert(offsetof(UDecalComponent, HitNodeIndices) == 0x248);
static_assert(offsetof(UDecalComponent, StaticReceivers) == 0x260);
static_assert(offsetof(UDecalComponent, Planes) == 0x270);
static_assert(offsetof(UDecalComponent, BackfaceAngle) == 0x288);
static_assert(offsetof(UDecalComponent, ReceiverImages) == 0x29c);

static_assert(sizeof(FStaticReceiverData) == 0x24);
static_assert(offsetof(FStaticReceiverData, Vertices) == 0x4);
static_assert(offsetof(FStaticReceiverData, Indices) == 0x10);
static_assert(offsetof(FStaticReceiverData, NumTriangles) == 0x1c);
static_assert(offsetof(FStaticReceiverData, LightMap1D) == 0x20);

void UDecalComponent::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	if (Ar.IsLoading())
	{
		INT Count = 0;
		Ar << Count;
		FreeStaticReceivers();
		StaticReceivers.AddZeroed(Count);
		for (INT Index = 0; Index < Count; ++Index)
		{
			FStaticReceiverData* Receiver = new FStaticReceiverData;
			Ar << *Receiver;
			StaticReceivers(Index) = Receiver;
		}
	}
	else if (Ar.IsSaving())
	{
		INT Count = 0;
		for (INT Index = 0; Index < StaticReceivers.Num(); ++Index)
		{
			const FStaticReceiverData* Receiver = StaticReceivers(Index);
			Count += Receiver && Receiver->Component;
		}
		Ar << Count;
		for (INT Index = 0; Index < StaticReceivers.Num(); ++Index)
		{
			FStaticReceiverData* Receiver = StaticReceivers(Index);
			if (Receiver && Receiver->Component)
			{
				Ar << *Receiver;
			}
		}
	}
	else if (Ar.IsObjectReferenceCollector())
	{
		for (INT Index = 0; Index < StaticReceivers.Num(); ++Index)
		{
			Ar << StaticReceivers(Index)->Component;
		}
	}
}

void UDecalComponent::CaptureDecalState(FDecalState* State) const
{
	static_assert(offsetof(UDecalComponent, DecalMaterial) == 0x1bc);
	State->DecalComponent = this;
	State->DecalMaterial = DecalMaterial ? DecalMaterial : GEngine->DefaultMaterial;
	State->MaterialViewRelevance = State->DecalMaterial->GetViewRelevance();
	State->OrientationVector = Orientation.Vector();
	State->HitLocation = HitLocation;
	State->HitNormal = HitNormal;
	State->HitTangent = HitTangent;
	State->HitBinormal = HitBinormal;
	State->OffsetX = OffsetX;
	State->OffsetY = OffsetY;
	State->Width = Width;
	State->Height = Height;
	State->DepthBias = DepthBias;
	State->SlopeScaleDepthBias = SlopeScaleDepthBias;
	State->SortOrder = SortOrder;
	State->Planes = Planes;
	State->WorldTexCoordMtx = FMatrix(HitTangent * (TileX / Width), HitBinormal * (TileY / Height),
		HitNormal, FVector(0.f, 0.f, 0.f)).Transpose();
	State->DecalLocalToWorld = FMatrix(-HitNormal, HitTangent, HitBinormal, HitLocation);
	State->DecalWorldToLocal = State->DecalLocalToWorld.Inverse();
	State->HitBone = HitBone;
	State->HitBoneIndex = INDEX_NONE;
	State->HitLevelIndex = HitLevelIndex;
	if (HitNodeIndex != INDEX_NONE)
	{
		State->HitNodeIndices.Empty(1);
		State->HitNodeIndices.AddItem(HitNodeIndex);
	}
	else
	{
		State->HitNodeIndices = HitNodeIndices;
	}
	State->SampleRemapping.Empty();
	State->DepthPriorityGroup = DepthPriorityGroup;
	State->bNoClip = bNoClip;
	State->bProjectOnBackfaces = bProjectOnBackfaces;
	State->bFlipBackfaceDirection = bFlipBackfaceDirection;
	State->bProjectOnBSP = bProjectOnBSP;
	State->bProjectOnStaticMeshes = bProjectOnStaticMeshes;
	State->bProjectOnSkeletalMeshes = bProjectOnSkeletalMeshes;
	State->bProjectOnTerrain = bProjectOnTerrain;

	const FVector HalfTangent = HitTangent * (Width * 0.5f);
	const FVector HalfBinormal = HitBinormal * (Height * 0.5f);
	const FVector Near = HitLocation - HitNormal * NearPlane;
	const FVector Far = HitLocation - HitNormal * FarPlane;
	State->FrustumVerts[0] = Near + HalfBinormal + HalfTangent;
	State->FrustumVerts[1] = Near + HalfBinormal - HalfTangent;
	State->FrustumVerts[2] = Near - HalfBinormal - HalfTangent;
	State->FrustumVerts[3] = Near - HalfBinormal + HalfTangent;
	State->FrustumVerts[4] = Far + HalfBinormal + HalfTangent;
	State->FrustumVerts[5] = Far + HalfBinormal - HalfTangent;
	State->FrustumVerts[6] = Far - HalfBinormal - HalfTangent;
	State->FrustumVerts[7] = Far - HalfBinormal + HalfTangent;
}

#endif
