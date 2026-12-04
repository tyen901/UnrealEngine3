#include "EnginePrivate.h"
#include "EngineCrowdClasses.h"

IMPLEMENT_CLASS(ACrowdAttractor);

static_assert(sizeof(ACrowdAttractor) == 0x1e4);
static_assert(offsetof(ACrowdAttractor, Attraction) == 0x1c0);
static_assert(offsetof(ACrowdAttractor, ActionRadiusScale) == 0x1c8);
static_assert(offsetof(ACrowdAttractor, CylinderComponent) == 0x1cc);
static_assert(offsetof(ACrowdAttractor, AttractionRadius) == 0x1d0);
static_assert(offsetof(ACrowdAttractor, AttractionHeight) == 0x1d4);
static_assert(offsetof(ACrowdAttractor, KillDist) == 0x1d8);
static_assert(offsetof(ACrowdAttractor, ActionTarget) == 0x1dc);
static_assert(offsetof(ACrowdAttractor, Mode) == 0x1e0);

void ACrowdAttractor::PostLoad()
{
	Super::PostLoad();
	if (CylinderComponent != NULL)
	{
		AttractionRadius = CylinderComponent->CollisionRadius;
		AttractionHeight = CylinderComponent->CollisionHeight;
	}
}

void ACrowdAttractor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	CylinderComponent->CylinderColor = Mode == ECAM_MoveTarget ? FColor(0, 255, 0) : FColor(255, 0, 0);
}

void ACrowdAttractor::EditorApplyScale(const FVector& DeltaScale, const FMatrix&, const FVector*,
	UBOOL, UBOOL, UBOOL bCtrlDown)
{
	const FVector Change = DeltaScale * 500.0f;
	if (bCtrlDown)
	{
		CylinderComponent->CollisionHeight = Max(CylinderComponent->CollisionHeight + Change.X, 0.0f);
		return;
	}

	CylinderComponent->CollisionRadius = Max(CylinderComponent->CollisionRadius + Change.X, 0.0f);
	// Uniform scaling only edits the radius; nonuniform scaling also adjusts height and the second radius axis.
	if (Abs(Change.X - Change.Y) >= KINDA_SMALL_NUMBER || Abs(Change.X - Change.Z) >= KINDA_SMALL_NUMBER ||
		Abs(Change.Y - Change.Z) >= KINDA_SMALL_NUMBER)
	{
		CylinderComponent->CollisionHeight = Max(CylinderComponent->CollisionHeight - Change.Z, 0.0f);
		CylinderComponent->CollisionRadius = Max(CylinderComponent->CollisionRadius + Change.Y, 0.0f);
	}
}

namespace UE3::RetailEngine
{
UClass* StaticClassCrowdAttractor() { return ACrowdAttractor::StaticClass(); }
}
