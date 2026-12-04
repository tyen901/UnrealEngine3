#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "UnCoreNative.h"
#include "UnRenderUtils.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)

IMPLEMENT_CLASS(USkelControlLookAt)
static_assert(sizeof(USkelControlLookAt) == 0x104);
static_assert(offsetof(USkelControlLookAt, TargetLocation) == 0x94);
static_assert(offsetof(USkelControlLookAt, LookAtAlpha) == 0xd0);
static_assert(offsetof(USkelControlLookAt, LastCalcTime) == 0x100);

FLOAT USkelControlLookAt::GetControlAlpha()
{
	return ControlStrength * LookAtAlpha;
}

void USkelControlLookAt::SetLookAtAlpha(FLOAT DesiredAlpha, FLOAT DesiredBlendTime)
{
	if (LookAtAlphaTarget != DesiredAlpha)
	{
		LookAtAlphaTarget = DesiredAlpha;
		LookAtAlphaBlendTimeToGo = DesiredBlendTime * Abs(DesiredAlpha - LookAtAlpha);
	}
}

void USkelControlLookAt::TickSkelControl(FLOAT DeltaSeconds, USkeletalMeshComponent* SkelComp)
{
	Super::TickSkelControl(DeltaSeconds, SkelComp);
	const FLOAT Delta = LookAtAlphaTarget - LookAtAlpha;
	if (DeltaSeconds < LookAtAlphaBlendTimeToGo && Abs(Delta) > KINDA_SMALL_NUMBER)
	{
		LookAtAlpha += Delta / LookAtAlphaBlendTimeToGo * DeltaSeconds;
		LookAtAlphaBlendTimeToGo -= DeltaSeconds;
	}
	else
	{
		LookAtAlpha = LookAtAlphaTarget;
		LookAtAlphaBlendTimeToGo = 0.0f;
	}
}

FLOAT USkelControlLookAt::ApplyLookDeadZone(FVector& DesiredLookDir, const FVector& CurrentLookDir)
{
	if (DeadZoneAngle <= 0.0f)
	{
		return 0.0f;
	}

	const FLOAT DeadZoneRadians = DeadZoneAngle * (PI / 180.0f);
	FVector Axis;
	FLOAT Angle;
	FindAxisAndAngle(CurrentLookDir, DesiredLookDir, Axis, Angle);
	DesiredLookDir = FQuat(Axis, Max(Angle - DeadZoneRadians, 0.0f)).RotateVector(CurrentLookDir);
	return DeadZoneRadians;
}

void USkelControlLookAt::UpdateLimitLookDir(const FVector& CurrentLookDir, INT BoneIndex, USkeletalMeshComponent* SkelComp)
{
	if (!bLimitBasedOnRefPose)
	{
		LimitLookDir = CurrentLookDir;
		return;
	}

	const FMeshBone& Bone = SkelComp->SkeletalMesh->RefSkeleton(BoneIndex);
	const FMatrix ReferencePose = FQuatRotationTranslationMatrix(Bone.BonePos.Orientation, Bone.BonePos.Position)
		* SkelComp->SpaceBases(Bone.ParentIndex);
	LimitLookDir = FVector(ReferencePose.TransformNormal(GetAxisDirVector(LookAtAxis, bInvertLookAtAxis))).SafeNormal();
}

void USkelControlLookAt::BlendOutBeyondLimit(USkeletalMeshComponent* SkelComp)
{
	if (LookAtAlphaTarget > ZERO_ANIMWEIGHT_THRESH)
	{
		AActor* Owner = SkelComp->GetOwner();
		if (bNotifyBeyondLimit && Owner != NULL)
		{
			Owner->eventNotifySkelControlBeyondLimit(this);
		}
		SetLookAtAlpha(0.0f, BlendOutTime);
	}
}

UBOOL USkelControlLookAt::ApplyLookDirectionLimits(FVector& DesiredLookDir, const FVector& CurrentLookDir,
	INT BoneIndex, USkeletalMeshComponent* SkelComp)
{
	const FLOAT DeadZone = ApplyLookDeadZone(DesiredLookDir, CurrentLookDir);
	if (!bEnableLimit)
	{
		return FALSE;
	}

	UpdateLimitLookDir(CurrentLookDir, BoneIndex, SkelComp);
	FVector Axis;
	FLOAT Angle;
	FindAxisAndAngle(LimitLookDir, DesiredLookDir, Axis, Angle);
	const FLOAT Limit = MaxAngle * (PI / 180.0f);
	if (Angle > Limit)
	{
		if (bDisableBeyondLimit)
		{
			BlendOutBeyondLimit(SkelComp);
		}
		DesiredLookDir = FQuat(Axis, Limit).RotateVector(LimitLookDir);
		return TRUE;
	}

	if (bDisableBeyondLimit && Angle <= Limit - DeadZone && LookAtAlphaTarget < 1.0f - ZERO_ANIMWEIGHT_THRESH)
	{
		SetLookAtAlpha(1.0f, BlendInTime);
	}
	return FALSE;
}

void USkelControlLookAt::GetAffectedBones(INT BoneIndex, USkeletalMeshComponent*, TArray<INT>& OutBoneIndices)
{
	if (bAllowRotationX || bAllowRotationY || bAllowRotationZ)
	{
		OutBoneIndices.AddItem(BoneIndex);
	}
}

void USkelControlLookAt::CalculateNewBoneTransforms(INT BoneIndex, USkeletalMeshComponent* SkelComp,
	TArray<FSkelControlTransform>& OutBoneTransforms)
{
	const FMatrix& Current = SkelComp->SpaceBases(BoneIndex);
	FMatrix NewTransform = Current;
	BaseLookDir = FVector(Current.TransformNormal(GetAxisDirVector(LookAtAxis, bInvertLookAtAxis))).SafeNormal();
	BaseBonePos = Current.GetOrigin();
	LastCalcTime = GWorld->GetTimeSeconds();

	const FMatrix FrameToComponent = SkelComp->CalcComponentToFrameMatrix(BoneIndex, TargetLocationSpace, TargetSpaceBoneName).Inverse();
	FVector DesiredLookDir = (FVector(FrameToComponent.TransformFVector(TargetLocation)) - BaseBonePos).SafeNormal();
	ApplyLookDirectionLimits(DesiredLookDir, BaseLookDir, BoneIndex, SkelComp);

	if (GetControlAlpha() < ZERO_ANIMWEIGHT_THRESH)
	{
		return;
	}

	if (!bDefineUpAxis)
	{
		const FQuat Delta = FQuatFindBetween(BaseLookDir, DesiredLookDir);
		NewTransform.SetOrigin(FVector::ZeroVector);
		NewTransform = NewTransform * FQuatRotationTranslationMatrix(Delta, FVector::ZeroVector);
		NewTransform.SetOrigin(BaseBonePos);
	}
	else
	{
		if (bInvertLookAtAxis)
		{
			DesiredLookDir *= -1.0f;
		}

		const FVector Up = FVector(SkelComp->LocalToWorld.Inverse().TransformNormal(FVector(0.0f, 0.0f, 1.0f)));
		FVector Right = DesiredLookDir ^ Up;
		if (Right.IsNearlyZero())
		{
			Right = FVector(0.0f, 1.0f, 0.0f);
		}
		else
		{
			Right.Normalize();
		}

		FVector DesiredUp = Right ^ DesiredLookDir;
		if (bInvertUpAxis)
		{
			DesiredUp *= -1.0f;
		}
		if (DesiredLookDir != DesiredUp && (DesiredLookDir | DesiredUp) < 0.1f)
		{
			NewTransform = BuildMatrixFromVectors(LookAtAxis, DesiredLookDir, UpAxis, DesiredUp);
			NewTransform.SetOrigin(BaseBonePos);
		}
	}

	if (!bAllowRotationX || !bAllowRotationY || !bAllowRotationZ)
	{
		const FMatrix AllowFrame = SkelComp->CalcComponentToFrameMatrix(BoneIndex, AllowRotationSpace, AllowRotationOtherBoneName);
		const FQuat FrameRotation(AllowFrame.GetMatrixWithoutScale());
		const FQuat From = FrameRotation * FQuat(Current.GetMatrixWithoutScale());
		const FQuat To = FrameRotation * FQuat(NewTransform.GetMatrixWithoutScale());
		FRotator Delta = (To * From.Inverse()).Rotator();
		if (!bAllowRotationX)
		{
			Delta.Roll = 0;
		}
		if (!bAllowRotationY)
		{
			Delta.Pitch = 0;
		}
		if (!bAllowRotationZ)
		{
			Delta.Yaw = 0;
		}
		FQuat Result = FrameRotation.Inverse() * (Delta.Quaternion() * From);
		Result.Normalize();
		NewTransform = FQuatRotationTranslationMatrix(Result, BaseBonePos);
	}

	OutBoneTransforms.AddItem(NewTransform);
}

UBOOL USkelControlLookAt::CanLookAtPoint(FVector PointLoc, UBOOL bDrawDebugInfo, UBOOL bDebugUsePersistentLines,
	UBOOL bDebugFlushLinesFirst)
{
	if (SkelComponent == NULL || GWorld->GetTimeSeconds() - SkelComponent->LastRenderTime > 1.0f)
	{
		return FALSE;
	}

	const UAnimTree* Tree = Cast<UAnimTree>(SkelComponent->Animations);
	if (Tree == NULL)
	{
		return FALSE;
	}

	INT BoneIndex = INDEX_NONE;
	for (INT Index = 0; Index < SkelComponent->RequiredBones.Num() && BoneIndex == INDEX_NONE; ++Index)
	{
		const INT Bone = SkelComponent->RequiredBones(Index);
		if (SkelComponent->SkelControlIndex.Num() > 0 && SkelComponent->SkelControlIndex(Bone) != MAXBYTE)
		{
			for (const USkelControlBase* Control = Tree->SkelControlLists(SkelComponent->SkelControlIndex(Bone)).ControlHead;
				Control != NULL; Control = Control->NextControl)
			{
				if (Control == this)
				{
					BoneIndex = Bone;
					break;
				}
			}
		}
	}
	if (BoneIndex == INDEX_NONE)
	{
		return FALSE;
	}

	const FMatrix FrameToComponent = SkelComponent->CalcComponentToFrameMatrix(BoneIndex, BCS_WorldSpace, NAME_None).Inverse();
	const FVector TargetComponent = FVector(FrameToComponent.TransformFVector(PointLoc));
	FVector DesiredLookDir = (TargetComponent - BaseBonePos).SafeNormal();
	if (bDrawDebugInfo)
	{
		FVector OriginalLookDir = BaseLookDir;
		FVector BonePos = BaseBonePos;
		if (GWorld->GetTimeSeconds() - LastCalcTime > 1.0f)
		{
			const FMatrix& Bone = SkelComponent->SpaceBases(BoneIndex);
			OriginalLookDir = FVector(Bone.TransformNormal(GetAxisDirVector(LookAtAxis, bInvertLookAtAxis))).SafeNormal();
			BonePos = Bone.GetOrigin();
		}

		AActor* Owner = SkelComponent->GetOwner();
		if (bDebugFlushLinesFirst)
		{
			Owner->FlushPersistentDebugLines();
		}
		const FMatrix& ComponentToWorld = SkelComponent->LocalToWorld;
		const FVector Origin = FVector(ComponentToWorld.TransformFVector(BonePos));
		const FVector Original = FVector(ComponentToWorld.TransformNormal(OriginalLookDir)).SafeNormal();
		const FVector Desired = FVector(ComponentToWorld.TransformNormal(DesiredLookDir)).SafeNormal();
		Owner->DrawDebugSphere(PointLoc, 8.0f, 8, 255, 0, 0, bDebugUsePersistentLines);
		Owner->DrawDebugSphere(FVector(ComponentToWorld.TransformFVector(TargetComponent)), 4.0f, 8, 0, 255, 0, bDebugUsePersistentLines);
		Owner->DrawDebugSphere(Origin, 8.0f, 8, 0, 255, 0, bDebugUsePersistentLines);
		Owner->DrawDebugLine(Origin, Origin + Original * 25.0f, 0, 255, 0, bDebugUsePersistentLines);
		Owner->DrawDebugLine(Origin, Origin + Desired * 25.0f, 255, 0, 0, bDebugUsePersistentLines);
		const FLOAT Limit = MaxAngle * (PI / 180.0f);
		Owner->DrawDebugCone(Origin, Original, 64.0f, Limit, Limit, 16, FColor(0, 0, 255), bDebugUsePersistentLines);
	}
	return !ApplyLookDirectionLimits(DesiredLookDir, BaseLookDir, BoneIndex, SkelComponent);
}

FSkelControlTransform USkelControlLookAt::GetWidgetTM(INT, USkeletalMeshComponent* SkelComp, INT BoneIndex)
{
	FMatrix FrameToWorld = SkelComp->CalcComponentToFrameMatrix(BoneIndex, TargetLocationSpace, TargetSpaceBoneName).Inverse()
		* SkelComp->LocalToWorld;
	FrameToWorld.SetOrigin(FVector(FrameToWorld.TransformFVector(TargetLocation)));
	return FrameToWorld;
}

void USkelControlLookAt::HandleWidgetDrag(INT, const FVector& DragVec)
{
	TargetLocation += DragVec;
}

void USkelControlLookAt::DrawSkelControl3D(const FSceneView*, FPrimitiveDrawInterface* PDI,
	USkeletalMeshComponent* SkelComp, INT BoneIndex)
{
	const FMatrix TargetTransform = FTranslationMatrix(USkelControlLookAt::GetWidgetTM(0, SkelComp, BoneIndex).GetOrigin());
	DrawWireDiamond(PDI, TargetTransform, 3.0f, FColor(128, 255, 255), SDPG_Foreground);
	if (bEnableLimit && bShowLimit && SkelComp->SkeletalMesh != NULL)
	{
		FVector YAxis, ZAxis;
		LimitLookDir.FindBestAxisVectors(YAxis, ZAxis);
		const FMatrix ConeToWorld = FScaleMatrix(FVector(30.0f))
			* FMatrix(LimitLookDir, YAxis, ZAxis, SkelComp->SpaceBases(BoneIndex).GetOrigin()) * SkelComp->LocalToWorld;
		const FLOAT Limit = MaxAngle * (PI / 180.0f);
		UMaterialInterface* LimitMaterial = LoadObject<UMaterialInterface>(
			NULL, TEXT("EditorMaterials.PhAT_JointLimitMaterial"), NULL, LOAD_None, NULL);
		DrawCone(PDI, ConeToWorld, Limit, Limit, 40, TRUE, FColor(64, 255, 64),
			LimitMaterial->GetRenderProxy(FALSE, TRUE), SDPG_World);
	}
}

namespace
{
const Native* FindSkelControlLookAtNative(const TCHAR* Name)
{
	static const Native CanLookAtPoint = static_cast<Native>(&USkelControlLookAt::execCanLookAtPoint);
	static const Native SetLookAtAlpha = static_cast<Native>(&USkelControlLookAt::execSetLookAtAlpha);
	if (appStrcmp(Name, TEXT("intUSkelControlLookAtexecCanLookAtPoint")) == 0)
	{
		return &CanLookAtPoint;
	}
	if (appStrcmp(Name, TEXT("intUSkelControlLookAtexecSetLookAtAlpha")) == 0)
	{
		return &SetLookAtAlpha;
	}
	return NULL;
}
}

void InitializeRetailSkelControlLookAtRegistrant(INT& Lookup)
{
	USkelControlLookAt::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSkelControlLookAtNative);
}

#endif
