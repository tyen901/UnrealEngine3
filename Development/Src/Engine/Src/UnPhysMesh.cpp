/*=============================================================================
	UnPhysMesh.cpp: Collision geometry and physics body setup archives.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EnginePhysicsClasses.h"

#if UE3_RETAIL_TD && WITH_NOVODEX
INT GCurrentPhysXVersion = 0x02080000;
BYTE GCurrentEpicPhysDataVersion = 15;
INT GCurrentCachedPhysDataVersion = GCurrentPhysXVersion | GCurrentEpicPhysDataVersion;
#endif

IMPLEMENT_CLASS(UKMeshProps);
IMPLEMENT_CLASS(URB_BodySetup);

#if UE3_RETAIL_TD && PLATFORM_32BITS
static_assert(sizeof(FKAggregateGeom) == 0x34, "Retail aggregate geometry stride");
static_assert(offsetof(FKAggregateGeom, SphereElems) == 0x00, "Retail sphere array");
static_assert(offsetof(FKAggregateGeom, BoxElems) == 0x0c, "Retail box array");
static_assert(offsetof(FKAggregateGeom, SphylElems) == 0x18, "Retail capsule array");
static_assert(offsetof(FKAggregateGeom, ConvexElems) == 0x24, "Retail convex array");
static_assert(offsetof(FKAggregateGeom, RenderInfo) == 0x30, "Retail collision render data pointer");
static_assert(sizeof(FKSphereElem) == 0x50, "Retail sphere bounds stride");
static_assert(sizeof(FKBoxElem) == 0x50, "Retail box bounds stride");
static_assert(sizeof(FKSphylElem) == 0x50, "Retail capsule bounds stride");
static_assert(sizeof(FKConvexElem) == 0x64, "Retail convex bounds stride");
static_assert(offsetof(FKConvexElem, ElemBox) == 0x48, "Retail convex bound");
static_assert(sizeof(FKCachedConvexDataElement) == 0x0c, "Retail cooked hull record");
static_assert(sizeof(FKCachedConvexData) == 0x0c, "Retail cooked shape record");
static_assert(sizeof(UKMeshProps) == 0x7c, "Retail KMeshProps factory size");
static_assert(offsetof(UKMeshProps, COMNudge) == 0x3c, "Retail KMeshProps center adjustment");
static_assert(offsetof(UKMeshProps, AggGeom) == 0x48, "Retail KMeshProps geometry");
static_assert(sizeof(URB_BodySetup) == 0xc8, "Retail RB_BodySetup factory size");
static_assert(offsetof(URB_BodySetup, SleepFamily) == 0x7c, "Retail RB_BodySetup sleep family");
static_assert(offsetof(URB_BodySetup, BoneName) == 0x80, "Retail RB_BodySetup named bone");
static_assert(offsetof(URB_BodySetup, PhysMaterial) == 0x8c, "Retail RB_BodySetup material");
static_assert(offsetof(URB_BodySetup, MassScale) == 0x90, "Retail RB_BodySetup mass scale");
static_assert(offsetof(URB_BodySetup, CollisionGeom) == 0x94, "Retail live shape array");
static_assert(offsetof(URB_BodySetup, CollisionGeomScale3D) == 0xa0, "Retail live shape scales");
static_assert(offsetof(URB_BodySetup, PreCachedPhysScale) == 0xac, "Retail precooked shape scales");
static_assert(offsetof(URB_BodySetup, PreCachedPhysData) == 0xb8, "Retail native cooked payload");
static_assert(offsetof(URB_BodySetup, PreCachedPhysDataVersion) == 0xc4, "Retail cooked data version");
#endif

void UKMeshProps::CopyMeshPropsFrom(UKMeshProps* fromProps)
{
	COMNudge = fromProps->COMNudge;
	AggGeom = fromProps->AggGeom;
}

void UKMeshProps::Serialize( FArchive& Ar )
{
	Super::Serialize(Ar);
}

FBox FKAggregateGeom::CalcAABB(const FMatrix& BoneTM, const FVector& Scale3D)
{
	FBox Box(0);

	// If uniformly scaled, we look at sphere/box/sphyl bounds.
	if(Scale3D.IsUniform())
	{
		const FLOAT ScaleFactor = Scale3D.X;

		for(INT i=0; i<SphereElems.Num(); i++)
			Box += SphereElems(i).CalcAABB(BoneTM, ScaleFactor);

		for(INT i=0; i<BoxElems.Num(); i++)
			Box += BoxElems(i).CalcAABB(BoneTM, ScaleFactor);

		for(INT i=0; i<SphylElems.Num(); i++)
			Box += SphylElems(i).CalcAABB(BoneTM, ScaleFactor);
	}

	// Accumulate convex element bounding boxes.
	for(INT i=0; i<ConvexElems.Num(); i++)
		Box += ConvexElems(i).CalcAABB(BoneTM, Scale3D);

	return Box;

}

FBox FKSphereElem::CalcAABB(const FMatrix& BoneTM, FLOAT Scale)
{
	FMatrix ElemTM = TM;
	ElemTM.ScaleTranslation( FVector(Scale) );
	ElemTM *= BoneTM;

	const FVector BoxCenter = ElemTM.GetOrigin();
	const FVector BoxExtents(Radius * Scale);

	return FBox(BoxCenter - BoxExtents, BoxCenter + BoxExtents);
}

FBox FKBoxElem::CalcAABB(const FMatrix& BoneTM, FLOAT Scale)
{
	FMatrix ElemTM = TM;
	ElemTM.ScaleTranslation( FVector(Scale) );
	ElemTM *= BoneTM;

	FVector Extent(0.5f * Scale * X, 0.5f * Scale * Y, 0.5f * Scale * Z);
	FBox LocalBox(-Extent, Extent);

	return LocalBox.TransformBy(ElemTM);

}

FBox FKSphylElem::CalcAABB(const FMatrix& BoneTM, FLOAT Scale)
{
	FMatrix ElemTM = TM;
	ElemTM.ScaleTranslation( FVector(Scale) );
	ElemTM *= BoneTM;

	const FVector SphylCenter = ElemTM.GetOrigin();

	// Get sphyl axis direction
	const FVector Axis = ElemTM.GetAxis(2);
	// Get abs of that vector
	const FVector AbsAxis(Abs(Axis.X), Abs(Axis.Y), Abs(Axis.Z));
	// Scale by length of sphyl
	const FVector AbsDist = (Scale * 0.5f * Length) * AbsAxis;

	const FVector MaxPos = SphylCenter + AbsDist;
	const FVector MinPos = SphylCenter - AbsDist;
	const FVector Extent(Scale * Radius);

	FBox Result(MinPos - Extent, MaxPos + Extent);

	return Result;
}

FBox FKConvexElem::CalcAABB(const FMatrix& BoneTM, const FVector& Scale3D)
{
	const FMatrix LocalToWorld = FScaleMatrix(Scale3D) * BoneTM;
	return ElemBox.TransformBy(LocalToWorld);
}

/** Release the RenderInfo (if its there) and safely clean up any resources. Call on the game thread. */
void FKAggregateGeom::FreeRenderInfo()
{
	// See if we have rendering resources to free
	if(RenderInfo)
	{
#if !UE3_RETAIL_TD
		// Should always have these if RenderInfo exists
		check(RenderInfo->VertexBuffer);
		check(RenderInfo->IndexBuffer);
		check(RenderInfo->CollisionVertexFactory);
#endif

		// Fire off commands to free these resources
		BeginReleaseResource(RenderInfo->VertexBuffer);
		BeginReleaseResource(RenderInfo->IndexBuffer);
		BeginReleaseResource(RenderInfo->CollisionVertexFactory);

		// Wait until those commands have been processed
		FRenderCommandFence Fence;
		Fence.BeginFence();
		Fence.Wait();

		// Release memory.
		delete RenderInfo->VertexBuffer;
		delete RenderInfo->IndexBuffer;
		delete RenderInfo->CollisionVertexFactory;
		delete RenderInfo;
		RenderInfo = NULL;
	}
}

void URB_BodySetup::CopyBodyPropertiesFrom(class URB_BodySetup* FromSetup)
{
	CopyMeshPropsFrom(FromSetup);

	PhysMaterial = FromSetup->PhysMaterial;
	COMNudge = FromSetup->COMNudge;
	bFixed = FromSetup->bFixed;
	bNoCollision = FromSetup->bNoCollision;

	bBlockNonZeroExtent = FromSetup->bBlockNonZeroExtent;
	bBlockZeroExtent = FromSetup->bBlockZeroExtent;

	bEnableContinuousCollisionDetection = FromSetup->bEnableContinuousCollisionDetection;
	bAlwaysFullAnimWeight = FromSetup->bAlwaysFullAnimWeight;
	MassScale = FromSetup->MassScale;
	SleepFamily = FromSetup->SleepFamily;

}

/** Pre-cache this mesh at all desired scales. */
void URB_BodySetup::PreCachePhysicsData()
{
	PreCachedPhysData.Empty();

#if WITH_NOVODEX
	// Go over each scale we want to pre-cache data for.
	for(INT i=0; i<PreCachedPhysScale.Num(); i++)
	{
		INT NewDataIndex = PreCachedPhysData.AddZeroed();
		FKCachedConvexData& NewCachedData = PreCachedPhysData(NewDataIndex);

		const FVector Scale3D = PreCachedPhysScale(i);
		FLOAT MinScale = Scale3D.GetMin();
#if !UE3_RETAIL_TD
		MinScale = Abs(MinScale);
#endif
		if (MinScale > KINDA_SMALL_NUMBER)
		{
			MakeCachedConvexDataForAggGeom( &NewCachedData, AggGeom.ConvexElems, Scale3D, *GetName() );
		}
	}

	// Save version number
	PreCachedPhysDataVersion = GCurrentCachedPhysDataVersion;
#endif // WITH_NOVODEX
}

void URB_BodySetup::BeginDestroy()
{
	Super::BeginDestroy();

	AggGeom.FreeRenderInfo();
}

void URB_BodySetup::FinishDestroy()
{
	ClearShapeCache();
	Super::FinishDestroy();
}

void URB_BodySetup::PreSave()
{
#if !UE3_RETAIL_TD
	Super::PreSave();
#endif

#if UE3_RETAIL_TD || WITH_EDITORONLY_DATA
	if(!IsTemplate())
	{
		// Pre-cache physics data at particular scales for this mesh.
		PreCachePhysicsData();
	}
#endif // WITH_EDITORONLY_DATA
}

void URB_BodySetup::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	Ar << PreCachedPhysData;
}


void URB_BodySetup::PostLoad()
{
	Super::PostLoad();
}

void URB_BodySetup::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	// If we change the CCD flag, we need to create shapes - so we have to flush the shape cache.
	UProperty* PropertyThatChanged = PropertyChangedEvent.Property;
	if( PropertyThatChanged && (PropertyThatChanged->GetFName()  == FName(TEXT("bEnableContinuousCollisionDetection"))) )
	{
		// This is yucky because we are not actually free'ing the memory for the shapes, but if the game is running,
		// we will crash if we try and destroy the meshes while things are actually using them.
		CollisionGeom.Empty();
		CollisionGeomScale3D.Empty();
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}
