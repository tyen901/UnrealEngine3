#include "EnginePrivate.h"
#include "EngineForceFieldClasses.h"
#if WITH_NOVODEX
#include "UnNovodexSupport.h"
#include "PhysXVerticalEmitter.h"
#endif

IMPLEMENT_CLASS(ARB_ForceFieldExcludeVolume);

static_assert(sizeof(ARB_ForceFieldExcludeVolume) == 0x200);
static_assert(offsetof(ARB_ForceFieldExcludeVolume, ForceFieldChannel) == 0x1fc);

namespace
{
struct FForceFieldExclusion
{
    const ARB_ForceFieldExcludeVolume* Owner;
    const FRBPhysScene* Scene;
    INT Channel;
    FBox Bounds;
    FConvexVolume Hull;
};

TArray<FForceFieldExclusion> ForceFieldExclusions;

FConvexVolume TransformForceFieldHull(const FKConvexElem& Element, const FMatrix& LocalToWorld)
{
    FConvexVolume Volume;
    const FMatrix Adjoint = LocalToWorld.TransposeAdjoint();
    const FLOAT Determinant = LocalToWorld.Determinant();
    for (INT PlaneIndex = 0; PlaneIndex < Element.FacePlaneData.Num(); ++PlaneIndex)
    {
        const FPlane Plane = Element.FacePlaneData(PlaneIndex).TransformByUsingAdjointT(LocalToWorld, Determinant, Adjoint);
        Volume.Planes.AddItem(Plane);
    }
    Volume.Init();
    return Volume;
}

void UnregisterForceFieldExclusions(const ARB_ForceFieldExcludeVolume* Owner, const FRBPhysScene* Scene)
{
    for (INT Index = ForceFieldExclusions.Num() - 1; Index >= 0; --Index)
    {
        const FForceFieldExclusion& Entry = ForceFieldExclusions(Index);
        if (Entry.Owner == Owner && (!Scene || Entry.Scene == Scene))
        {
            ForceFieldExclusions.Remove(Index);
        }
    }
}
}

void ARB_ForceFieldExcludeVolume::InitRBPhys()
{
    Super::InitRBPhys();
    UnregisterForceFieldExclusions(this, GWorld->RBPhysScene);
    for (INT ComponentIndex = 0; ComponentIndex < Components.Num(); ++ComponentIndex)
    {
        const UBrushComponent* Component = Cast<UBrushComponent>(Components(ComponentIndex));
        if (!Component)
        {
            continue;
        }
        const FKAggregateGeom& Geometry = Component->BrushAggGeom;
        for (INT HullIndex = 0; HullIndex < Geometry.ConvexElems.Num(); ++HullIndex)
        {
            const FKConvexElem& Element = Geometry.ConvexElems(HullIndex);
            if (Element.FacePlaneData.Num())
            {
                FForceFieldExclusion Entry;
                Entry.Owner = this;
                Entry.Scene = GWorld->RBPhysScene;
                Entry.Channel = ForceFieldChannel;
                Entry.Bounds = Component->Bounds.GetBox();
                Entry.Hull = TransformForceFieldHull(Element, Component->LocalToWorld);
                ForceFieldExclusions.AddItem(Entry);
            }
        }
    }
}

void ARB_ForceFieldExcludeVolume::TermRBPhys(FRBPhysScene* Scene)
{
    Super::TermRBPhys(Scene);
    UnregisterForceFieldExclusions(this, Scene);
}

namespace UE3::RetailEngine
{
UClass* StaticClassRB_ForceFieldExcludeVolume() { return ARB_ForceFieldExcludeVolume::StaticClass(); }
}

IMPLEMENT_CLASS(ARB_RadialForceActor);
IMPLEMENT_CLASS(ARB_CylindricalForceActor);

static_assert(sizeof(ARB_RadialForceActor) == 0x1e4);
static_assert(offsetof(ARB_RadialForceActor, ForceFalloff) == 0x1d4);
static_assert(offsetof(ARB_RadialForceActor, ForceFieldChannel) == 0x1dc);
static_assert(offsetof(ARB_RadialForceActor, CollideWithChannels) == 0x1e0);
static_assert(sizeof(ARB_CylindricalForceActor) == 0x1f4);
static_assert(offsetof(ARB_CylindricalForceActor, ForceHeight) == 0x1e0);
static_assert(offsetof(ARB_CylindricalForceActor, ForceFieldChannel) == 0x1ec);
static_assert(offsetof(ARB_CylindricalForceActor, CollideWithChannels) == 0x1f0);

namespace
{
class FForceFieldExclusionQuery
{
public:
    FForceFieldExclusionQuery(INT Channel, const FBox& FieldBounds)
    {
        for (INT Index = 0; Index < ForceFieldExclusions.Num(); ++Index)
        {
            const FForceFieldExclusion& Entry = ForceFieldExclusions(Index);
            if (Entry.Channel == Channel && Entry.Bounds.Intersect(FieldBounds))
            {
                Excluded.AddItem(&Entry);
            }
        }
    }

    UBOOL Contains(const FVector& Position, const FBox& PositionBounds) const
    {
        for (INT Index = 0; Index < Excluded.Num(); ++Index)
        {
            const FForceFieldExclusion& Entry = *Excluded(Index);
            if (Entry.Bounds.Intersect(PositionBounds))
            {
                INT PlaneIndex = 0;
                while (PlaneIndex < Entry.Hull.Planes.Num() && Entry.Hull.Planes(PlaneIndex).PlaneDot(Position) <= 0.f)
                {
                    ++PlaneIndex;
                }
                if (PlaneIndex == Entry.Hull.Planes.Num())
                {
                    return TRUE;
                }
            }
        }
        return FALSE;
    }

private:
    TArray<const FForceFieldExclusion*> Excluded;
};

static UBOOL CheckCollisionChannels(BYTE RBChannel, const FRBCollisionChannelContainer& CollideWithChannels)
{

	switch(RBChannel)
	{
	case RBCC_Default:
		return CollideWithChannels.Default;

	case RBCC_Nothing:
		return FALSE;

	case RBCC_Pawn:
		return CollideWithChannels.Pawn;

	case RBCC_Vehicle:
		return CollideWithChannels.Vehicle;

	case RBCC_Water:
		return CollideWithChannels.Water;

	case RBCC_GameplayPhysics:
		return CollideWithChannels.GameplayPhysics;

	case RBCC_EffectPhysics:
		return CollideWithChannels.EffectPhysics;

	case RBCC_Untitled1:
		return CollideWithChannels.Untitled1;

	case RBCC_Untitled2:
		return CollideWithChannels.Untitled2;

	case RBCC_Untitled3:
		return CollideWithChannels.Untitled3;

	case RBCC_Untitled4:
		return CollideWithChannels.Untitled4;

	case RBCC_Cloth:
		return CollideWithChannels.Cloth;

	case RBCC_FluidDrain:
		return CollideWithChannels.FluidDrain;


	default:
		return TRUE;
	}
}
void ApplyForceToComponent(UPrimitiveComponent* Component, FForceApplicator& Applicator, const FBox& Bounds,
    UBOOL bApplyToCloth, UBOOL bApplyToRigidBodies, const FRBCollisionChannelContainer& Channels)
{
    const UBOOL bCloth = bApplyToCloth && Channels.Cloth;
    const UBOOL bRigidBody = bApplyToRigidBodies && CheckCollisionChannels(Component->RBChannel, Channels);
    if (bCloth || bRigidBody)
    {
        Component->AddForceField(&Applicator, Bounds, bCloth, bRigidBody);
    }
}

void ApplyForceToFluid(FForceApplicator& Applicator, const FBox& Bounds)
{
#if WITH_NOVODEX && !NX_DISABLE_FLUIDS
    if (GWorld->RBPhysScene && GWorld->RBPhysScene->PhysXEmitterManager)
    {
        GWorld->RBPhysScene->PhysXEmitterManager->AddForceField(Applicator, Bounds);
    }
#endif
}
}
class FRadialForceApplicator : public FForceApplicator
{

	const FVector Origin;
	const FLOAT Radius;
	const FLOAT Strength;

	const FLOAT SwirlStrength;
	const FLOAT SpinTorque;
	const BYTE Falloff;

	FForceFieldExclusionQuery Exclusion;

	inline UBOOL ComputeRadialForce(const FVector& Position, const FVector& Velocity, FVector& Result)
	{
		Result = FVector(0.0f, 0.0f, 0.0f);

		FVector Delta = Position - Origin;
		FLOAT Mag = Delta.Size();

		if (Mag > Radius)
			return FALSE;

		Delta.Normalize();

		// If using lienar falloff, scale with distance.
		FLOAT ForceMag = Strength;
		if (Falloff == RIF_Linear)
		{
			ForceMag *= (1.0f - (Mag / Radius));
		}

		// Apply force
		Result = Delta * ForceMag;

		// Get swirling force.
		const FVector Up(0.f, 0.f, 1.f);
		FVector CrossDir = Up ^ Delta;
		Result += CrossDir * SwirlStrength;

		return TRUE;

	}


public:

	FRadialForceApplicator(const FVector& InOrigin, const FLOAT InRadius, const FLOAT InStrength, const FLOAT InSwirlStrength, const FLOAT InSpinTorque,
		const BYTE InFalloff, INT ForceFieldChannel, const FBox& ForceBBox):

		Origin(InOrigin), Radius(InRadius), Strength(InStrength), SwirlStrength(InSwirlStrength), SpinTorque(InSpinTorque), Falloff(InFalloff), Exclusion(ForceFieldChannel, ForceBBox)
	{

	}

	virtual UBOOL ComputeForce(
		FVector* Positions, INT PositionStride, FLOAT PositionScale,
		FVector* Velocities, INT VelocityStride, FLOAT VelocityScale,
		FVector* OutForce, INT OutForceStride, FLOAT OutForceScale,
		FVector* OutTorque, INT OutTorqueStride, FLOAT OutTorqueScale,
		INT Count, const FBox& PositionBoundingBox )
	{
		UBOOL NonZero = FALSE;

		for(INT i = 0; i < Count; i++)
		{
			FVector Position = *Positions * PositionScale;

			if(!Exclusion.Contains(Position, PositionBoundingBox))
			{
				FVector Result;
				if(ComputeRadialForce(Position, *Velocities * VelocityScale, Result))
				{
					NonZero = TRUE;
					*OutForce += Result * OutForceScale;
					if(OutTorque)
					{
						*OutTorque += FVector(0,0,SpinTorque) * OutTorqueScale;
					}
				}
			}

			Positions = (FVector *) (((BYTE *)Positions) + PositionStride);
			Velocities = (FVector *) (((BYTE *)Velocities) + VelocityStride);
			OutForce = (FVector *) (((BYTE *)OutForce) + OutForceStride);
			if(OutTorque)
			{
				OutTorque = (FVector *) (((BYTE *)OutTorque) + OutTorqueStride);
			}
		}

		return NonZero;
	}
};

void ARB_RadialForceActor::EditorApplyScale(const FVector& DeltaScale, const FMatrix& ScaleMatrix, const FVector* PivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown)
{
	const FVector ModifiedScale = DeltaScale * 500.0f;

	const FLOAT Multiplier = ( ModifiedScale.X > 0.0f || ModifiedScale.Y > 0.0f || ModifiedScale.Z > 0.0f ) ? 1.0f : -1.0f;
	ForceRadius += Multiplier * ModifiedScale.Size();
	ForceRadius = Max( 0.f, ForceRadius );
	PostEditChange();
}

/** Update the render component to match the force radius. */
void ARB_RadialForceActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if(RenderComponent)
	{
		FComponentReattachContext ReattachContext(RenderComponent);
		RenderComponent->SphereRadius = ForceRadius;
	}
}


void ARB_CylindricalForceActor::EditorApplyScale(const FVector& DeltaScale, const FMatrix& ScaleMatrix, const FVector* PivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown)
{
	const FVector ModifiedScale = DeltaScale * 500.0f;

	if(!ModifiedScale.IsUniform())
	{
		const FLOAT XYMultiplier = ( ModifiedScale.X > 0.0f || ModifiedScale.Y > 0.0f ) ? 1.0f : -1.0f;
		const FLOAT ZMultiplier = ( ModifiedScale.Z > 0.0f ) ? 1.0f : -1.0f;

		ForceRadius += XYMultiplier * ModifiedScale.Size2D();
		ForceTopRadius += XYMultiplier * ModifiedScale.Size2D();
		ForceHeight += ZMultiplier * Abs(ModifiedScale.Z);
	}
	else
	{
		const FLOAT Multiplier = ( ModifiedScale.X > 0.0f || ModifiedScale.Y > 0.0f || ModifiedScale.Z > 0.0f ) ? 1.0f : -1.0f;

		ForceRadius += Multiplier * ModifiedScale.Size();
		ForceTopRadius += Multiplier * ModifiedScale.Size();
		ForceHeight += Multiplier * ModifiedScale.Size();
	}

	ForceRadius = Max( 0.f, ForceRadius );
	ForceTopRadius = Max(0.0f, ForceTopRadius);
	ForceHeight = Max( 0.0f, ForceHeight );

	PostEditChange();
}

/** Update the render component to match the force radius. */
void ARB_CylindricalForceActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if(RenderComponent)
	{
		{
			FComponentReattachContext ReattachContext(RenderComponent);
			RenderComponent->CylinderRadius = ForceRadius;
			RenderComponent->CylinderTopRadius = ForceTopRadius;
			RenderComponent->CylinderHeight = ForceHeight;
			RenderComponent->CylinderHeightOffset = HeightOffset;
		}
	}
}

/* Callback class used to compute a cylindrical/chopped off cone force field (tornado, pipe, fan etc)  */
class FCylindricalForceApplicator : public FForceApplicator
{
	const FVector Origin;
	const FVector UpVector;
	const FLOAT Radius;
	const FLOAT RadialStrength;
	const FLOAT RotationalStrength;
	const FLOAT LiftStrength;
	const FLOAT EscapeVelocity;
	const FLOAT RadiusTop;
	const FLOAT LiftFalloffHeight;
	const UBOOL bSpecialRadialForce;
	FForceFieldExclusionQuery Exclusion;

	/* Compute a cylindrical/tornado force given appropriate parameters and position/velocity. */
	inline UBOOL ComputeCylindricalForce(const FVector& Position, const FVector& Velocity, FVector& Result)
	{
		Result = FVector(0.0f, 0.0f, 0.0f);

		FLOAT TornadoHeight = UpVector.Size();

		if(TornadoHeight < KINDA_SMALL_NUMBER)
			return FALSE;

		FVector UnitUpVector = UpVector / TornadoHeight;

		FLOAT BodyHeight = UnitUpVector | (Position - Origin);
		if((BodyHeight < 0.0f) || (BodyHeight > TornadoHeight))
			return FALSE;

		FVector CenterPos = BodyHeight * UnitUpVector + Origin;
		FVector CenterDir = Position - CenterPos;
		FLOAT CenterDirMag = CenterDir.Size();

		FLOAT UnitBodyHeight = BodyHeight / TornadoHeight;
		FLOAT RadiusAtBodyHeight = Lerp(Radius, RadiusTop, UnitBodyHeight);

		if(CenterDirMag > RadiusAtBodyHeight)
			return FALSE;

		if(CenterDirMag > KINDA_SMALL_NUMBER)
		{
			FVector UnitCenterDir = CenterDir / CenterDirMag;
			FVector Tangent = UnitCenterDir ^ UnitUpVector;
			FLOAT Factor = CenterDirMag / RadiusAtBodyHeight;

			Result += Tangent * ( 1.0f - Factor) * RotationalStrength;

			if (bSpecialRadialForce)
			{
				if(((Velocity | UnitCenterDir) > KINDA_SMALL_NUMBER) && (Velocity.Size() < EscapeVelocity))
				{
					Result += UnitCenterDir * Factor *  RadialStrength;
				}
			}
			else
			{
				Result += UnitCenterDir * (1.0f-Factor) *  RadialStrength;
			}

		}

		if(UnitBodyHeight > LiftFalloffHeight)
		{
			FLOAT FalloffRange = 1.0f - LiftFalloffHeight;
			FLOAT FalloffHeight = (UnitBodyHeight - LiftFalloffHeight) / FalloffRange;

			FLOAT LiftFactor = 1.0f -  FalloffHeight;
			Result += UnitUpVector * LiftStrength * LiftFactor;
		}
		else
		{
			Result += UnitUpVector * LiftStrength;
		}

		return TRUE;

	}


public:

	FCylindricalForceApplicator(const FVector& InOrigin, const FVector& InUpVector, FLOAT InRadius, FLOAT InRadialStrength,
		FLOAT InRotationalStrength, FLOAT InLiftStrength, FLOAT InEscapeVelocity, FLOAT InRadiusTop,
		FLOAT InLiftFalloffHeight, UBOOL SpecialRadialForce, INT ForceFieldChannel, const FBox& ForceBBox) :

		Origin(InOrigin), UpVector(InUpVector), Radius(InRadius), RadialStrength(InRadialStrength),
		RotationalStrength(InRotationalStrength), LiftStrength(InLiftStrength), EscapeVelocity(InEscapeVelocity),
		RadiusTop(InRadiusTop), LiftFalloffHeight(InLiftFalloffHeight), bSpecialRadialForce(SpecialRadialForce), Exclusion(ForceFieldChannel, ForceBBox)
	{

	}

	virtual UBOOL ComputeForce(
		FVector* Positions, INT PositionStride, FLOAT PositionScale,
		FVector* Velocities, INT VelocityStride, FLOAT VelocityScale,
		FVector* OutForce, INT OutForceStride, FLOAT OutForceScale,
		FVector* OutTorque, INT OutTorqueStride, FLOAT OutTorqueScale,
		INT Count, const FBox& PositionBoundingBox)
	{
		UBOOL NonZero = FALSE;

		for(INT i = 0; i < Count; i++)
		{
			FVector Position = *Positions * PositionScale;

			if(!Exclusion.Contains(Position, PositionBoundingBox))
			{
				FVector Result;
				if(ComputeCylindricalForce(Position, *Velocities * VelocityScale, Result))
				{
					NonZero = TRUE;
					*OutForce += Result * OutForceScale;
				}
			}

			Positions = (FVector *) (((BYTE *)Positions) + PositionStride);
			Velocities = (FVector *) (((BYTE *)Velocities) + VelocityStride);
			OutForce = (FVector *) (((BYTE *)OutForce) + OutForceStride);
		}

		return NonZero;
	}
};



void ARB_RadialForceActor::TickSpecial(FLOAT DeltaSeconds)
{
    Super::TickSpecial(DeltaSeconds);
    if (!bForceActive)
    {
        return;
    }

    const FBox Bounds(Location - FVector(ForceRadius), Location + FVector(ForceRadius));
    FRadialForceApplicator Applicator(Location, ForceRadius, ForceStrength, SwirlStrength, SpinTorque,
        ForceFalloff, ForceFieldChannel, Bounds);
    if (bForceApplyToCloth || bForceApplyToRigidBodies)
    {
        FMemMark Mark(GMainThreadMemStack);
        FCheckResult* Overlap = GWorld->Hash->ActorOverlapCheck(GMainThreadMemStack, this, Location, ForceRadius);
        for (; Overlap; Overlap = Overlap->GetNext())
        {
            UPrimitiveComponent* Component = Overlap->Component;
            if (Component && !Component->bIgnoreRadialForce)
            {
                ApplyForceToComponent(Component, Applicator, Bounds, bForceApplyToCloth, bForceApplyToRigidBodies, CollideWithChannels);
            }
        }
        Mark.Pop();
    }
    if (bForceApplyToFluid)
    {
        ApplyForceToFluid(Applicator, Bounds);
    }
    if (RadialForceMode == RFT_Impulse)
    {
        bForceActive = FALSE;
    }
}

void ARB_CylindricalForceActor::TickSpecial(FLOAT DeltaSeconds)
{
    Super::TickSpecial(DeltaSeconds);
    if (!bForceActive)
    {
        return;
    }

    const FMatrix Transform = LocalToWorld();
    const FVector Axis = Transform.GetAxis(2);
    const FVector Up = ForceHeight * Axis;
    const FVector Origin = Location + Axis * HeightOffset - 0.5f * Up;
    const FLOAT MaxRadius = Max(ForceRadius, ForceTopRadius);
    const FVector Extent(MaxRadius, MaxRadius, 0.5f * ForceHeight);
    const FVector Offset(0.f, 0.f, HeightOffset);
    const FBox Bounds = FBox(-Extent + Offset, Extent + Offset).TransformBy(Transform);
    FCylindricalForceApplicator Applicator(Origin, Up, ForceRadius, RadialStrength, RotationalStrength, LiftStrength,
        EscapeVelocity, ForceTopRadius, LiftFalloffHeight, !bForceApplyToProjectiles, ForceFieldChannel, Bounds);
    if (bForceApplyToCloth || bForceApplyToRigidBodies)
    {
        TArray<UPrimitiveComponent*> Primitives;
        GWorld->Hash->GetIntersectingPrimitives(Bounds, Primitives);
        for (INT Index = 0; Index < Primitives.Num(); ++Index)
        {
            if (UPrimitiveComponent* Component = Primitives(Index))
            {
                ApplyForceToComponent(Component, Applicator, Bounds, bForceApplyToCloth, bForceApplyToRigidBodies, CollideWithChannels);
            }
        }
    }
    if (bForceApplyToFluid)
    {
        ApplyForceToFluid(Applicator, Bounds);
    }
}

namespace UE3::RetailEngine
{
UClass* StaticClassRB_RadialForceActor() { return ARB_RadialForceActor::StaticClass(); }
UClass* StaticClassRB_CylindricalForceActor() { return ARB_CylindricalForceActor::StaticClass(); }
}
