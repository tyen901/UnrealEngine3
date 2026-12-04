#include "EnginePrivate.h"

#if WITH_NOVODEX
#include "UnNovodexSupport.h"

#if UE3_RETAIL_NATIVE_LOOKUP
static_assert(NX_SDK_VERSION_MAJOR == 2 && NX_SDK_VERSION_MINOR == 8 && NX_SDK_VERSION_BUGFIX == 0,
	"The retail actor rigid-body interface requires the PhysX 2.8.0 SDK.");
#endif

namespace
{
constexpr FLOAT LinearCorrectionLimitSquared = 5.0f;
constexpr FLOAT SmoothSpeedThresholdSquared = 0.2f;
constexpr FLOAT LinearBlend = 0.2f;
constexpr FLOAT AngularBlend = 0.1f;
constexpr FLOAT AngularCorrectionLimit = 0.2f * PI;
constexpr FLOAT CorrectionTimeSeconds = 1.0f;
constexpr FLOAT AxisNormalizationThreshold = 0.0001f;
}
#endif

#if UE3_RETAIL_NATIVE_LOOKUP && _WINDOWS && !PLATFORM_64BITS
static_assert(offsetof(AActor, MinDistForNetRBCorrection) == 0x194);
static_assert(sizeof(FRigidBodyState) == 0x38);
static_assert(offsetof(FRigidBodyState, bNewData) == 0x34);
#endif

void AActor::ApplyNewRBState(const FRigidBodyState& NewState, FLOAT* AngErrorAccumulator, FVector& OutDeltaPos)
{
#if WITH_NOVODEX
#if !UE3_RETAIL_NATIVE_LOOKUP
	check(AngErrorAccumulator);
#endif

	if (Physics != PHYS_RigidBody || CollisionComponent == NULL)
	{
		return;
	}
	NxActor* Body = CollisionComponent->GetNxActor();
	if (Body == NULL)
	{
		return;
	}

	const FLOAT QuaternionSizeSquared = NewState.Quaternion.SizeSquared();
	if (QuaternionSizeSquared < KINDA_SMALL_NUMBER)
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		debugf(NAME_Warning, TEXT("Invalid zero quaternion set for body. (%s)"), *GetName());
#endif
		return;
	}
	if (Abs(QuaternionSizeSquared - 1.0f) > KINDA_SMALL_NUMBER)
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		debugf(NAME_Warning, TEXT("Quaternion (%f %f %f %f) with non-unit magnitude detected. (%s)"),
			NewState.Quaternion.X, NewState.Quaternion.Y, NewState.Quaternion.Z, NewState.Quaternion.W, *GetName());
#endif
		return;
	}
	if (!Body->isDynamic())
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		debugf(NAME_Error, TEXT("ApplyNewRBState() called for non-dynamic actor %s"), *GetName());
#endif
		return;
	}
	if (Body->readBodyFlag(NX_BF_KINEMATIC))
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		debugf(NAME_Error, TEXT("ApplyNewRBState() called for kinematic actor %s"), *GetName());
#endif
		return;
	}

	if (NewState.bNewData & UCONST_RB_Sleeping)
	{
		if (!Body->isSleeping())
		{
			Body->putToSleep();
		}
	}
	else if (Body->isSleeping())
	{
		Body->wakeUp();
	}

	const NxVec3 OldPosition = Body->getGlobalPosition();
	const NxVec3 TargetPosition = U2NPosition(NewState.Position);
	const NxQuat OldOrientation = Body->getGlobalOrientationQuat();
	const NxQuat TargetOrientation = U2NQuaternion(NewState.Quaternion);
	const NxVec3 OldLinearVelocity = Body->getLinearVelocity();
	const NxVec3 TargetLinearVelocity = U2NPosition(NewState.LinVel / UCONST_RBSTATE_LINVELSCALE);
	Body->getAngularVelocity();
	const NxVec3 TargetAngularVelocity = U2NVectorCopy(NewState.AngVel / UCONST_RBSTATE_ANGVELSCALE);

	const FLOAT LinearErrorSquared = (TargetPosition - OldPosition).magnitudeSquared();
	const FLOAT SpeedSquared = OldLinearVelocity.magnitudeSquared();
#if UE3_RETAIL_NATIVE_LOOKUP
	if (LinearErrorSquared > Square(MinDistForNetRBCorrection))
#endif
	{
		NxVec3 Position = TargetPosition;
		NxVec3 CorrectionVelocity(0.0f, 0.0f, 0.0f);
		if (LinearErrorSquared < LinearCorrectionLimitSquared &&
			SpeedSquared > SmoothSpeedThresholdSquared && !Body->isSleeping())
		{
			Position = LinearBlend * TargetPosition + (1.0f - LinearBlend) * OldPosition;
			CorrectionVelocity = (TargetPosition - Position) * (1.0f / CorrectionTimeSeconds);
		}
		OutDeltaPos = N2UPosition(Position - OldPosition);
		Body->setGlobalPosition(Position);
		setLinearVelocity(Body, TargetLinearVelocity + CorrectionVelocity);
	}

	NxQuat InverseOldOrientation = OldOrientation;
	InverseOldOrientation.conjugate();
	const NxQuat DeltaOrientation = TargetOrientation * InverseOldOrientation;
	const FLOAT DeltaAngle = 2.0f * appAcos(DeltaOrientation.w);
	const FLOAT SinHalfAngle = appSqrt(1.0f - ::Clamp(Square(DeltaOrientation.w), 0.0f, 1.0f));
	check(!appIsNaN(SinHalfAngle) && appIsFinite(SinHalfAngle));

	NxVec3 DeltaAxis(1.0f, 0.0f, 0.0f);
	if (!(SinHalfAngle < AxisNormalizationThreshold))
	{
		DeltaAxis.x = DeltaOrientation.x / SinHalfAngle;
		DeltaAxis.y = DeltaOrientation.y / SinHalfAngle;
		DeltaAxis.z = DeltaOrientation.z / SinHalfAngle;
	}

	NxQuat Orientation = TargetOrientation;
	NxVec3 CorrectionAngularVelocity(0.0f, 0.0f, 0.0f);
	if (DeltaAngle < AngularCorrectionLimit && SpeedSquared > SmoothSpeedThresholdSquared && !Body->isSleeping())
	{
		Orientation.slerp(AngularBlend, OldOrientation, TargetOrientation);
		DeltaAxis.normalize();
		CorrectionAngularVelocity = DeltaAxis * DeltaAngle * (1.0f - AngularBlend) *
			(1.0f / CorrectionTimeSeconds);
	}
	Body->setGlobalOrientationQuat(Orientation);
	Body->setAngularVelocity(TargetAngularVelocity + CorrectionAngularVelocity);
#endif
}

UBOOL AActor::GetCurrentRBState(FRigidBodyState& OutState)
{
#if WITH_NOVODEX
	if (Physics != PHYS_RigidBody || CollisionComponent == NULL)
	{
		return FALSE;
	}
	NxActor* Body = CollisionComponent->GetNxActor();
	if (Body == NULL)
	{
		return FALSE;
	}

	OutState.Position = N2UPosition(Body->getGlobalPosition());
	OutState.Quaternion = N2UQuaternion(Body->getGlobalOrientationQuat());
	OutState.LinVel = N2UPosition(Body->getLinearVelocity() * UCONST_RBSTATE_LINVELSCALE);
	OutState.AngVel = N2UVectorCopy(Body->getAngularVelocity() * UCONST_RBSTATE_ANGVELSCALE);
	OutState.bNewData = Body->isSleeping() ? UCONST_RB_Sleeping : UCONST_RB_None;
	return TRUE;
#else
	return FALSE;
#endif
}
