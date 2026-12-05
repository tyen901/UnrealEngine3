#include "EnginePrivate.h"
#include "EngineAnimClasses.h"

#if UE3_RETAIL_NATIVE_LOOKUP

IMPLEMENT_CLASS(USkelControlSpline);
IMPLEMENT_CLASS(USkelControlWheel);

static_assert(sizeof(USkelControlSpline) == 0xa8);
static_assert(offsetof(USkelControlSpline, SplineLength) == 0x94);
static_assert(offsetof(USkelControlSpline, EndSplineTension) == 0xa0);
static_assert(sizeof(USkelControlWheel) == 0xdc);
static_assert(offsetof(USkelControlWheel, WheelDisplacement) == 0xc4);
static_assert(offsetof(USkelControlWheel, WheelSteering) == 0xd4);

void USkelControlSpline::GetAffectedBones(INT BoneIndex, USkeletalMeshComponent* SkelComp, TArray<INT>& OutBoneIndices)
{
	if (SplineLength < 2)
	{
		return;
	}

	const TArray<FMeshBone>& Bones = SkelComp->SkeletalMesh->RefSkeleton;
	OutBoneIndices.Add(SplineLength);
	for (INT Index = SplineLength - 1; Index >= 0; --Index)
	{
		OutBoneIndices(Index) = BoneIndex;
		if (Index > 0)
		{
			if (BoneIndex == 0)
			{
				OutBoneIndices.Empty();
				return;
			}
			BoneIndex = Bones(BoneIndex).ParentIndex;
		}
	}
}

void USkelControlSpline::CalculateNewBoneTransforms(INT BoneIndex, USkeletalMeshComponent* SkelComp,
	TArray<FSkelControlTransform>& OutBoneTransforms)
{
	if (SplineLength < 2)
	{
		return;
	}

	const TArray<FMeshBone>& Bones = SkelComp->SkeletalMesh->RefSkeleton;
	INT StartIndex = BoneIndex;
	for (INT Link = 0; Link < SplineLength; ++Link)
	{
		if (StartIndex == 0)
		{
			return;
		}
		StartIndex = Bones(StartIndex).ParentIndex;
	}

	const FMatrix& StartBone = SkelComp->SpaceBases(StartIndex);
	const FMatrix& EndBone = SkelComp->SpaceBases(BoneIndex);
	const FVector Start = StartBone.GetOrigin();
	const FVector End = EndBone.GetOrigin();
	const FVector Axis = GetAxisDirVector(SplineBoneAxis, bInvertSplineBoneAxis);
	const FVector StartTangent = FVector(StartBone.TransformNormal(Axis)) * StartSplineTension;
	const FVector EndTangent = FVector(EndBone.TransformNormal(Axis)) * EndSplineTension;

	OutBoneTransforms.Add(SplineLength);
	OutBoneTransforms(SplineLength - 1) = EndBone;
	INT CurrentIndex = Bones(BoneIndex).ParentIndex;
	for (INT Link = 1; Link < SplineLength; ++Link)
	{
		const FLOAT Alpha = 1.f - FLOAT(Link) / FLOAT(SplineLength);
		FMatrix& Transform = OutBoneTransforms(SplineLength - Link - 1);
		if (BoneRotMode == SCR_AlongSpline)
		{
			Transform = SkelComp->SpaceBases(CurrentIndex);
			FVector Tangent = CubicInterpDerivative(Start, StartTangent, End, EndTangent, Alpha);
			if (Tangent.Normalize())
			{
				const FVector CurrentDirection = FVector(Transform.TransformNormal(Axis)).SafeNormal();
				const FQuat RotationDelta = FQuatFindBetween(CurrentDirection, Tangent);
				Transform.SetOrigin(FVector::ZeroVector);
				Transform = Transform * FQuatRotationTranslationMatrix(RotationDelta, FVector::ZeroVector);
			}
		}
		else
		{
			// The PC branch tests AlongSpline only; it interpolates for every other mode.
			FQuat Rotation = SlerpQuat(StartBone.ToQuat(), EndBone.ToQuat(), Alpha);
			Rotation.Normalize();
			Transform = FQuatRotationTranslationMatrix(Rotation, FVector::ZeroVector);
		}
		Transform.SetOrigin(CubicInterp(Start, StartTangent, End, EndTangent, Alpha));
		CurrentIndex = Bones(CurrentIndex).ParentIndex;
	}
}

void USkelControlWheel::UpdateWheelControl(FLOAT Displacement, FLOAT Roll, FLOAT Steering)
{
	WheelDisplacement = Displacement;
	WheelRoll = Roll;
	WheelSteering = Steering;
}

void USkelControlWheel::CalculateNewBoneTransforms(INT BoneIndex, USkeletalMeshComponent* SkelComp,
	TArray<FSkelControlTransform>& OutBoneTransforms)
{
	FLOAT ScaleX = SkelComp->Scale * SkelComp->Scale3D.X;
	if (const AActor* Owner = SkelComp->GetOwner())
	{
		ScaleX *= Owner->DrawScale * Owner->DrawScale3D.X;
	}
	BoneTranslation = FVector(0.f, 0.f, Min(WheelDisplacement / ScaleX, WheelMaxRenderDisplacement));

	const FVector RollAxis = GetAxisDirVector(WheelRollAxis, bInvertWheelRoll);
	const FVector SteeringAxis = GetAxisDirVector(WheelSteeringAxis, bInvertWheelSteering);
	const FQuat Rotation = FQuat(SteeringAxis, WheelSteering * (PI / 180.f)) * FQuat(RollAxis, WheelRoll * (PI / 180.f));
	BoneRotation = FRotator(Rotation);
	Super::CalculateNewBoneTransforms(BoneIndex, SkelComp, OutBoneTransforms);
}

namespace UE3::RetailEngine
{
UClass* StaticClassSkelControlSpline() { return USkelControlSpline::StaticClass(); }
UClass* StaticClassSkelControlWheel() { return USkelControlWheel::StaticClass(); }
}

#endif
