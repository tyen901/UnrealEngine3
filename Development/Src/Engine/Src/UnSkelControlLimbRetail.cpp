#include "EnginePrivate.h"
#include "EngineAnimClasses.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)

IMPLEMENT_CLASS(USkelControlLimb)

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USkelControlLimb) == 0xc4);
static_assert(offsetof(USkelControlLimb, EffectorLocation) == 0x94);
static_assert(offsetof(USkelControlLimb, EffectorSpaceBoneName) == 0xa4);
static_assert(offsetof(USkelControlLimb, JointTargetLocation) == 0xac);
static_assert(offsetof(USkelControlLimb, JointTargetSpaceBoneName) == 0xb8);
#endif

void USkelControlLimb::GetAffectedBones(INT BoneIndex, USkeletalMeshComponent* SkelComp, TArray<INT>& OutBoneIndices)
{
	check(OutBoneIndices.Num() == 0);
	const TArray<FMeshBone>& Skeleton = SkelComp->SkeletalMesh->RefSkeleton;
	const INT LowerIndex = Skeleton(BoneIndex).ParentIndex;
	if (BoneIndex == 0 || LowerIndex == 0)
	{
		return;
	}

	OutBoneIndices.Add(3);
	OutBoneIndices(0) = Skeleton(LowerIndex).ParentIndex;
	OutBoneIndices(1) = LowerIndex;
	OutBoneIndices(2) = BoneIndex;
}

void USkelControlLimb::CalculateNewBoneTransforms(INT BoneIndex, USkeletalMeshComponent* SkelComp,
	TArray<FSkelControlTransform>& OutBoneTransforms)
{
	check(OutBoneTransforms.Num() == 0);
	OutBoneTransforms.Add(3);

	const TArray<FMeshBone>& Skeleton = SkelComp->SkeletalMesh->RefSkeleton;
	const INT LowerIndex = Skeleton(BoneIndex).ParentIndex;
	const INT UpperIndex = Skeleton(LowerIndex).ParentIndex;
	const FMatrix& UpperBasis = SkelComp->SpaceBases(UpperIndex);
	const FMatrix& LowerBasis = SkelComp->SpaceBases(LowerIndex);
	const FMatrix& EffectorBasis = SkelComp->SpaceBases(BoneIndex);
	const FVector Root = UpperBasis.GetOrigin();

	const FMatrix EffectorRelative = bMaintainEffectorRelRot
		? EffectorBasis * LowerBasis.Inverse() : FMatrix::Identity;
	const FMatrix ComponentToEffector = SkelComp->CalcComponentToFrameMatrix(BoneIndex,
		EffectorLocationSpace, EffectorSpaceBoneName);
	FVector End = ComponentToEffector.InverseTransformFVector(EffectorLocation);
	const FVector DesiredDelta = End - Root;
	FLOAT DesiredLength = DesiredDelta.Size();
	FVector DesiredDir(1.f, 0.f, 0.f);
	if (DesiredLength < KINDA_SMALL_NUMBER)
	{
		DesiredLength = KINDA_SMALL_NUMBER;
	}
	else
	{
		DesiredDir = DesiredDelta / DesiredLength;
	}

	const FLOAT CurrentBoneScale = UpperBasis.GetMaximumAxisScale();
	if (CurrentBoneScale > KINDA_SMALL_NUMBER && Abs(1.f - CurrentBoneScale) > KINDA_SMALL_NUMBER)
	{
		DesiredLength /= CurrentBoneScale;
		End = Root + DesiredDir * DesiredLength;
	}

	const FMatrix ComponentToJoint = SkelComp->CalcComponentToFrameMatrix(BoneIndex,
		JointTargetLocationSpace, JointTargetSpaceBoneName);
	const FVector JointDelta = ComponentToJoint.InverseTransformFVector(JointTargetLocation) - Root;
	FVector BendDirection(0.f, 1.f, 0.f);
	FVector PlaneNormal(0.f, 0.f, 1.f);
	if (JointDelta.Size() >= KINDA_SMALL_NUMBER)
	{
		PlaneNormal = DesiredDir ^ JointDelta;
		if (PlaneNormal.Size() < KINDA_SMALL_NUMBER)
		{
			DesiredDir.FindBestAxisVectors(PlaneNormal, BendDirection);
		}
		else
		{
			PlaneNormal.Normalize();
			BendDirection = JointDelta - DesiredDir * (JointDelta | DesiredDir);
			BendDirection.Normalize();
		}
	}

	const FLOAT LowerLength = SkelComp->LocalAtoms(BoneIndex).GetTranslation().Size();
	const FLOAT UpperLength = SkelComp->LocalAtoms(LowerIndex).GetTranslation().Size();
	const FLOAT LimbLength = UpperLength + LowerLength;
	FVector Joint;
	if (DesiredLength > LimbLength)
	{
		End = Root + DesiredDir * LimbLength;
		Joint = Root + DesiredDir * UpperLength;
	}
	else
	{
		const FLOAT UpperLengthSquared = Square(UpperLength);
		const FLOAT CosAngle = (Square(DesiredLength) + UpperLengthSquared - Square(LowerLength))
			/ (UpperLength * DesiredLength * 2.f);
		if (CosAngle > 1.f || CosAngle < -1.f)
		{
			const FLOAT Direction = UpperLength > LowerLength ? 1.f : -1.f;
			Joint = Root + DesiredDir * (Direction * UpperLength);
			End = Joint - DesiredDir * (Direction * LowerLength);
		}
		else
		{
			const FLOAT Bend = UpperLength * appSin(appAcos(CosAngle));
			const FLOAT Projection = appSqrt(UpperLengthSquared - Square(Bend));
			Joint = Root + DesiredDir * (CosAngle < 0.f ? -Projection : Projection) + BendDirection * Bend;
		}
	}

	const FVector JointAxisDirection = bInvertJointAxis ? -PlaneNormal : PlaneNormal;
	auto RebuildLimbBasis = [&](const FMatrix& Previous, const FVector& Start, const FVector& Finish)
	{
		FVector BoneAxisDirection = (Finish - Start).SafeNormal();
		if (bInvertBoneAxis)
		{
			BoneAxisDirection = -BoneAxisDirection;
		}
		if (BoneAxisDirection.IsNearlyZero() || BoneAxisDirection == JointAxisDirection ||
			(BoneAxisDirection | JointAxisDirection) >= 0.1f)
		{
			return Previous;
		}
		FMatrix Basis = BuildMatrixFromVectors(BoneAxis, BoneAxisDirection, JointAxis, JointAxisDirection);
		Basis.SetOrigin(Start);
		return Basis;
	};
	OutBoneTransforms(0) = RebuildLimbBasis(UpperBasis, Root, Joint);
	OutBoneTransforms(1) = RebuildLimbBasis(LowerBasis, Joint, End);

	FMatrix NewEffector = EffectorBasis;
	if (bTakeRotationFromEffectorSpace)
	{
		const FMatrix EffectorToComponent = ComponentToEffector.Inverse();
		for (INT Axis = 0; Axis < 3; ++Axis)
		{
			NewEffector.SetAxis(Axis, EffectorToComponent.GetAxis(Axis));
		}
	}
	else if (bMaintainEffectorRelRot)
	{
		NewEffector = EffectorRelative * OutBoneTransforms(1);
	}
	NewEffector.SetOrigin(End);
	OutBoneTransforms(2) = NewEffector;
}

INT USkelControlLimb::GetWidgetCount()
{
	return 2;
}

FSkelControlTransform USkelControlLimb::GetWidgetTM(INT WidgetIndex, USkeletalMeshComponent* SkelComp, INT BoneIndex)
{
	const UBOOL bEffector = WidgetIndex == 0;
	const FMatrix FrameToComponent = SkelComp->CalcComponentToFrameMatrix(BoneIndex,
		bEffector ? EffectorLocationSpace : JointTargetLocationSpace,
		bEffector ? EffectorSpaceBoneName : JointTargetSpaceBoneName).Inverse();
	FMatrix FrameToWorld = FrameToComponent * SkelComp->LocalToWorld;
	FrameToWorld.SetOrigin(FVector(FrameToWorld.TransformFVector(bEffector ? EffectorLocation : JointTargetLocation)));
	return FrameToWorld;
}

void USkelControlLimb::HandleWidgetDrag(INT WidgetIndex, const FVector& Drag)
{
	(WidgetIndex == 0 ? EffectorLocation : JointTargetLocation) += Drag;
}

void USkelControlLimb::DrawSkelControl3D(const FSceneView* View, FPrimitiveDrawInterface* PDI,
	USkeletalMeshComponent* SkelComp, INT BoneIndex)
{
	DrawWireDiamond(PDI, FTranslationMatrix(USkelControlLimb::GetWidgetTM(0, SkelComp, BoneIndex).GetOrigin()),
		3.f, FColor(128, 128, 255), SDPG_Foreground);
	DrawWireDiamond(PDI, FTranslationMatrix(USkelControlLimb::GetWidgetTM(1, SkelComp, BoneIndex).GetOrigin()),
		3.f, FColor(255, 128, 128), SDPG_Foreground);
}

void USkelControlLimb::AlignFootToGround(FMatrix& Foot, const FMatrix& ComponentToWorld,
	const FVector& HitNormal, const FRotator& FootOffsetRotation, BYTE UpAxis, UBOOL bInvertUpAxis,
	FLOAT MaxAdjustmentDegrees)
{
	const FMatrix Reference = FRotationMatrix(FootOffsetRotation) * Foot;
	const FVector CurrentUp = FVector(Reference.TransformNormal(GetAxisDirVector(UpAxis, bInvertUpAxis))).SafeNormal();
	const FVector GroundUp = ComponentToWorld.InverseTransformNormal(HitNormal).SafeNormal();
	const FQuat Adjustment = FQuatFindBetween(CurrentUp, GroundUp);
	FVector Axis;
	FLOAT Angle;
	Adjustment.ToAxisAndAngle(Axis, Angle);
	const FLOAT MaxAngle = MaxAdjustmentDegrees * (PI / 180.f);
	const FQuat ClampedRotation(Axis, Clamp(Angle, -MaxAngle, MaxAngle));

	const FVector Location = Foot.GetOrigin();
	Foot.SetOrigin(FVector(0.f));
	Foot = Foot * FQuatRotationTranslationMatrix(ClampedRotation, FVector(0.f));
	Foot.SetOrigin(Location);
}

IMPLEMENT_CLASS(USkelControlFootPlacement)

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USkelControlFootPlacement) == 0xe8);
static_assert(offsetof(USkelControlFootPlacement, FootOffset) == 0xc4);
static_assert(offsetof(USkelControlFootPlacement, MaxDownAdjustment) == 0xe0);
#endif

void USkelControlFootPlacement::CalculateNewBoneTransforms(INT BoneIndex, USkeletalMeshComponent* SkelComp,
	TArray<FSkelControlTransform>& OutBoneTransforms)
{
	const TArray<FMeshBone>& Skeleton = SkelComp->SkeletalMesh->RefSkeleton;
	const INT LowerIndex = Skeleton(BoneIndex).ParentIndex;
	const INT UpperIndex = Skeleton(LowerIndex).ParentIndex;
	const FMatrix& ComponentToWorld = SkelComp->LocalToWorld;
	const FVector Root(ComponentToWorld.TransformFVector(SkelComp->SpaceBases(UpperIndex).GetOrigin()));
	const FVector Foot(ComponentToWorld.TransformFVector(SkelComp->SpaceBases(BoneIndex).GetOrigin()));
	const FVector LegDirection = (Foot - Root).SafeNormal();

	// The older trace backs away from a hit; extend the check but reject the excess reach.
	const FLOAT MaxTraceAdjustment = FootOffset + MaxDownAdjustment;
	const FVector TraceEnd = Foot + LegDirection * (MaxTraceAdjustment + 100.f);
	FVector HitLocation, HitNormal;
	UBOOL bHit = SkelComp->LegLineCheck(Root, TraceEnd, HitLocation, HitNormal);
	FLOAT Adjustment = MaxDownAdjustment;
	if (bHit)
	{
		const FLOAT Distance = (HitLocation - Foot) | LegDirection;
		bHit = Distance <= MaxTraceAdjustment;
		if (bHit)
		{
			Adjustment = Clamp(Distance - FootOffset, -MaxUpAdjustment, MaxDownAdjustment);
		}
	}
	if (bOnlyEnableForUpAdjustment && (!bHit || Adjustment >= 0.f))
	{
		return;
	}

	EffectorLocation = Foot + LegDirection * Adjustment;
	EffectorLocationSpace = BCS_WorldSpace;
	Super::CalculateNewBoneTransforms(BoneIndex, SkelComp, OutBoneTransforms);
	FMatrix& FootTransform = OutBoneTransforms(2);
	const FVector FootLocation((FootTransform * ComponentToWorld).GetOrigin());
	if (bOrientFootToGround && bHit && (FootLocation - EffectorLocation).Size() < 1.f && !HitNormal.IsZero())
	{
		AlignFootToGround(FootTransform, ComponentToWorld, HitNormal, FootRotOffset, FootUpAxis,
			bInvertFootUpAxis, MaxFootOrientAdjust);
	}
}

namespace UE3::RetailEngine
{
UClass* StaticClassSkelControlLimb() { return USkelControlLimb::StaticClass(); }
UClass* StaticClassSkelControlFootPlacement() { return USkelControlFootPlacement::StaticClass(); }
}

#endif
