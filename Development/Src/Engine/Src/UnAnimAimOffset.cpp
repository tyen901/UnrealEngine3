#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "UnAnimTree.h"
#include "UnCoreNative.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
IMPLEMENT_CLASS(UAnimNodeAimOffset);

static_assert(sizeof(UAnimNodeBlendBase) == 0xcc);
static_assert(sizeof(UAnimNodeAimOffset) == 0x114);
static_assert(offsetof(UAnimNodeAimOffset, RequiredBones) == 0xe8);
static_assert(offsetof(UAnimNodeAimOffset, BoneToAimCpnt) == 0xf4);
static_assert(offsetof(UAnimNodeAimOffset, Profiles) == 0x104);
static_assert(sizeof(FAimTransform) == 0x1c);
static_assert(offsetof(FAimComponent, LU) == 8);
static_assert(sizeof(FAimComponent) == 0x104);
static_assert(sizeof(FAimOffsetProfile) == 0x6c);

namespace
{
template <typename Transform, typename ComponentType>
Transform* FindAimTransform(ComponentType& Component, EAnimAimDir Direction)
{
	switch (Direction)
	{
	case ANIMAIM_LEFTUP: return &Component.LU;
	case ANIMAIM_CENTERUP: return &Component.CU;
	case ANIMAIM_RIGHTUP: return &Component.RU;
	case ANIMAIM_LEFTCENTER: return &Component.LC;
	case ANIMAIM_CENTERCENTER: return &Component.CC;
	case ANIMAIM_RIGHTCENTER: return &Component.RC;
	case ANIMAIM_LEFTDOWN: return &Component.LD;
	case ANIMAIM_CENTERDOWN: return &Component.CD;
	case ANIMAIM_RIGHTDOWN: return &Component.RD;
	default: return NULL;
	}
}

struct FAimSample
{
	FQuat Rotation;
	FVector Translation;
};

FAimSample InterpolateAim(const FAimTransform& A, const FAimTransform& B, FLOAT Alpha)
{
	FAimSample Result;
	Result.Rotation = LerpQuat(A.GetRotation(), B.GetRotation(), Alpha);
	Result.Rotation.Normalize();
	Result.Translation = Lerp(A.Translation, B.Translation, Alpha);
	return Result;
}

FAimSample InterpolateAim(const FAimTransform& P00, const FAimTransform& P10,
	const FAimTransform& P01, const FAimTransform& P11, FLOAT X, FLOAT Y)
{
	FAimSample Result;
	Result.Rotation = BiLerpQuat(P00.GetRotation(), P10.GetRotation(), P01.GetRotation(), P11.GetRotation(), X, Y);
	Result.Rotation.Normalize();
	Result.Translation = BiLerp(P00.Translation, P10.Translation, P01.Translation, P11.Translation, X, Y);
	return Result;
}

FAimSample SampleAim(const FAimComponent& Component, const FVector2D& Aim, UBOOL bForceAim, EAnimAimDir Direction)
{
	if (bForceAim)
	{
		const FAimTransform* Transform = FindAimTransform<const FAimTransform>(Component, Direction);
		if (Transform)
		{
			return { Transform->GetRotation(), Transform->Translation };
		}
		return { FQuat::Identity, FVector(0.f) };
	}

	const FLOAT X = Aim.X;
	const FLOAT Y = Aim.Y;
	if (X == 0.f)
	{
		return Y > 0.f ? InterpolateAim(Component.CC, Component.CU, Y)
			: InterpolateAim(Component.CD, Component.CC, Y + 1.f);
	}
	if (Y == 0.f)
	{
		return X > 0.f ? InterpolateAim(Component.CC, Component.RC, X)
			: InterpolateAim(Component.LC, Component.CC, X + 1.f);
	}
	if (X > 0.f)
	{
		return Y > 0.f ? InterpolateAim(Component.CC, Component.RC, Component.CU, Component.RU, X, Y)
			: InterpolateAim(Component.CD, Component.RD, Component.CC, Component.RC, X, Y + 1.f);
	}
	return Y > 0.f ? InterpolateAim(Component.LC, Component.CC, Component.LU, Component.CU, X + 1.f, Y)
		: InterpolateAim(Component.LD, Component.CD, Component.LC, Component.CC, X + 1.f, Y + 1.f);
}

FLOAT ScaleAim(FLOAT Angle, const FVector2D& Range)
{
	if (Angle < 0.f && Range.X != 0.f)
	{
		Angle /= Abs(Range.X);
	}
	if (Angle > 0.f && Range.Y != 0.f)
	{
		Angle /= Range.Y;
	}
	return Clamp(Angle, -1.f, 1.f);
}

const Native* FindRetailAnimNodeAimOffsetNative(const TCHAR* Name)
{
	static const Native SetIndex = static_cast<Native>(&UAnimNodeAimOffset::execSetActiveProfileByIndex);
	static const Native SetName = static_cast<Native>(&UAnimNodeAimOffset::execSetActiveProfileByName);
	if (appStrcmp(Name, TEXT("intUAnimNodeAimOffsetexecSetActiveProfileByIndex")) == 0) return &SetIndex;
	if (appStrcmp(Name, TEXT("intUAnimNodeAimOffsetexecSetActiveProfileByName")) == 0) return &SetName;
	return NULL;
}
}

void InitializeRetailAnimNodeAimOffsetRegistrant(INT& Lookup)
{
	UAnimNodeAimOffset::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindRetailAnimNodeAimOffsetNative);
}

void UAnimNodeAimOffset::InitAnim(USkeletalMeshComponent* MeshComp, UAnimNodeBlendBase* Parent)
{
	Super::InitAnim(MeshComp, Parent);
	UpdateListOfRequiredBones();
}

void UAnimNodeAimOffset::PostAnimNodeInstance(UAnimNode* SourceNode, TMap<UAnimNode*,UAnimNode*>&)
{
	TemplateNode = static_cast<UAnimNodeAimOffset*>(SourceNode);
	Profiles.Empty();
}

FAimOffsetProfile* UAnimNodeAimOffset::GetCurrentProfile()
{
	TArrayNoInit<FAimOffsetProfile>& Source = TemplateNode ? TemplateNode->Profiles : Profiles;
	return CurrentProfileIndex < Source.Num() ? &Source(CurrentProfileIndex) : NULL;
}

void UAnimNodeAimOffset::SetActiveProfileByIndex(INT ProfileIndex)
{
	const TArrayNoInit<FAimOffsetProfile>& Source = TemplateNode ? TemplateNode->Profiles : Profiles;
	if (ProfileIndex != CurrentProfileIndex && Source.IsValidIndex(ProfileIndex))
	{
		CurrentProfileIndex = ProfileIndex;
		UpdateListOfRequiredBones();
	}
}

void UAnimNodeAimOffset::SetActiveProfileByName(FName ProfileName)
{
	const TArrayNoInit<FAimOffsetProfile>& Source = TemplateNode ? TemplateNode->Profiles : Profiles;
	for (INT Index = 0; Index < Source.Num(); ++Index)
	{
		if (Source(Index).ProfileName == ProfileName)
		{
			SetActiveProfileByIndex(Index);
			return;
		}
	}
}

void UAnimNodeAimOffset::UpdateListOfRequiredBones()
{
	RequiredBones.Reset();
	BoneToAimCpnt.Reset();

	const FAimOffsetProfile* Profile = GetCurrentProfile();
	if (!Profile || !SkelComponent || !SkelComponent->SkeletalMesh)
	{
		return;
	}

	USkeletalMesh* Mesh = SkelComponent->SkeletalMesh;
	const INT NumBones = Mesh->RefSkeleton.Num();
	BoneToAimCpnt.Add(NumBones);
	for (INT BoneIndex = 0; BoneIndex < NumBones; ++BoneIndex)
	{
		const FName Name = Mesh->RefSkeleton(BoneIndex).Name;
		INT ComponentIndex = INDEX_NONE;
		for (INT Index = 0; Index < Profile->AimComponents.Num(); ++Index)
		{
			if (Profile->AimComponents(Index).BoneName == Name)
			{
				ComponentIndex = Index;
				RequiredBones.AddItem(static_cast<BYTE>(BoneIndex));
				break;
			}
		}
		BoneToAimCpnt(BoneIndex) = ComponentIndex;
	}
	EnsureParentsPresent(RequiredBones, Mesh);
}

void UAnimNodeAimOffset::GetBoneAtoms(FBoneAtomArray& Atoms, const TArray<BYTE>& DesiredBones,
	FBoneAtom& RootMotionDelta, INT& bHasRootMotion, FCurveKeyArray& CurveKeys)
{
	if (GetCachedResults(Atoms, RootMotionDelta, bHasRootMotion, CurveKeys, DesiredBones.Num()))
	{
		return;
	}

	if (Children(0).Anim)
	{
		Children(0).Anim->GetBoneAtoms(Atoms, DesiredBones, RootMotionDelta, bHasRootMotion, CurveKeys);
	}
	else
	{
		RootMotionDelta.SetIdentity();
		bHasRootMotion = FALSE;
		FillWithRefPose(Atoms, DesiredBones, SkelComponent->SkeletalMesh->RefSkeleton);
	}

	if (!SkelComponent || RequiredBones.Num() == 0 || SkelComponent->PredictedLODLevel >= PassThroughAtOrAboveLOD)
	{
		return;
	}

	const TArray<FMeshBone>& Skeleton = SkelComponent->SkeletalMesh->RefSkeleton;
	const FAimOffsetProfile* Profile = GetCurrentProfile();
	if (BoneToAimCpnt.Num() != Skeleton.Num() || !Profile)
	{
		return;
	}

	FVector2D CurrentAim = GetAim();
	if (!GIsEditor || GIsGame)
	{
		if (AngleOffset.X != 0.f) CurrentAim.X = UnWindNormalizedAimAngle(CurrentAim.X - AngleOffset.X);
		if (AngleOffset.Y != 0.f) CurrentAim.Y = UnWindNormalizedAimAngle(CurrentAim.Y - AngleOffset.Y);
	}
	CurrentAim.X = ScaleAim(CurrentAim.X, Profile->HorizontalRange);
	CurrentAim.Y = ScaleAim(CurrentAim.Y, Profile->VerticalRange);
	PostAimProcessing(CurrentAim);

	if ((!bForceAimDir && Abs(CurrentAim.X) < KINDA_SMALL_NUMBER && Abs(CurrentAim.Y) < KINDA_SMALL_NUMBER) ||
		(bForceAimDir && ForcedAimDir == ANIMAIM_CENTERCENTER))
	{
		return;
	}

	FMatrixArray ComponentSpace;
	ComponentSpace.Add(Skeleton.Num());
	INT DesiredIndex = 0;
	INT RequiredIndex = 0;
	while (DesiredIndex < DesiredBones.Num() && RequiredIndex < RequiredBones.Num())
	{
		const INT BoneIndex = DesiredBones(DesiredIndex);
		const INT Required = RequiredBones(RequiredIndex);
		if (BoneIndex < Required)
		{
			++DesiredIndex;
			continue;
		}
		if (BoneIndex > Required)
		{
			++RequiredIndex;
			continue;
		}
		++DesiredIndex;
		++RequiredIndex;

		const INT Parent = Skeleton(BoneIndex).ParentIndex;
		FMatrix& Component = ComponentSpace(BoneIndex);
		Component = Atoms(BoneIndex).ToMatrix();
		if (BoneIndex != 0)
		{
			Component = Component * ComponentSpace(Parent);
		}

		const INT ComponentIndex = BoneToAimCpnt(BoneIndex);
		if (ComponentIndex == INDEX_NONE)
		{
			continue;
		}

		const FAimSample Offset = SampleAim(Profile->AimComponents(ComponentIndex), CurrentAim,
			bForceAimDir, static_cast<EAnimAimDir>(ForcedAimDir));
		const UBOOL bRotate = Square(Offset.Rotation.W) < 1.f;
		if (!bRotate && Offset.Translation.IsNearlyZero())
		{
			continue;
		}

		const FVector Origin = Component.GetOrigin() + Offset.Translation;
		if (bRotate)
		{
			Component = Component * FQuatRotationTranslationMatrix(Offset.Rotation, FVector(0.f));
		}
		Component.SetOrigin(Origin);

		const FMatrix Local = BoneIndex != 0 ? Component * ComponentSpace(Parent).Inverse() : Component;
		Atoms(BoneIndex).SetRotation(FQuat(Local));
		Atoms(BoneIndex).SetTranslation(Local.GetOrigin());
	}

	SaveCachedResults(Atoms, RootMotionDelta, bHasRootMotion, CurveKeys, DesiredBones.Num());
}

FLOAT UAnimNodeAimOffset::GetSliderPosition(INT, INT ValueIndex)
{
	return ValueIndex == 0 ? 0.5f * Aim.X + 0.5f : -0.5f * Aim.Y + 0.5f;
}

void UAnimNodeAimOffset::HandleSliderMove(INT, INT ValueIndex, FLOAT NewSliderValue)
{
	if (ValueIndex == 0)
	{
		Aim.X = (NewSliderValue - 0.5f) * 2.f;
	}
	else
	{
		Aim.Y = (NewSliderValue - 0.5f) * -2.f;
	}
}

FString UAnimNodeAimOffset::GetSliderDrawValue(INT)
{
	return FString::Printf(TEXT("%0.2f,%0.2f"), Aim.X, Aim.Y);
}

void UAnimNodeAimOffset::PostEditChangeProperty(FPropertyChangedEvent& Change)
{
	Super::PostEditChangeProperty(Change);
	if (Change.Property && Change.Property->GetFName() == FName(TEXT("bBakeFromAnimations")))
	{
		bBakeFromAnimations = FALSE;
		BakeOffsetsFromAnimations();
	}
}

namespace
{
FAimTransform* FindProfileTransform(FAimOffsetProfile* Profile, INT Index, EAnimAimDir Direction)
{
	return Profile && Profile->AimComponents.IsValidIndex(Index)
		? FindAimTransform<FAimTransform>(Profile->AimComponents(Index), Direction) : NULL;
}
}

FQuat UAnimNodeAimOffset::GetBoneAimQuaternion(INT Index, EAnimAimDir Direction)
{
	const FAimTransform* Transform = FindProfileTransform(GetCurrentProfile(), Index, Direction);
	return Transform ? Transform->GetRotation() : FQuat::Identity;
}

FVector UAnimNodeAimOffset::GetBoneAimTranslation(INT Index, EAnimAimDir Direction)
{
	const FAimTransform* Transform = FindProfileTransform(GetCurrentProfile(), Index, Direction);
	return Transform ? Transform->Translation : FVector(0.f);
}

void UAnimNodeAimOffset::SetBoneAimQuaternion(INT Index, EAnimAimDir Direction, const FQuat& Rotation)
{
	if (FAimTransform* Transform = FindProfileTransform(GetCurrentProfile(), Index, Direction))
	{
		Transform->SetRotation(Rotation);
	}
}

void UAnimNodeAimOffset::SetBoneAimTranslation(INT Index, EAnimAimDir Direction, FVector Translation)
{
	if (FAimTransform* Transform = FindProfileTransform(GetCurrentProfile(), Index, Direction))
	{
		Transform->Translation = Translation;
	}
}

UBOOL UAnimNodeAimOffset::ContainsBone(const FName& Name)
{
	const FAimOffsetProfile* Profile = GetCurrentProfile();
	if (!Profile)
	{
		return FALSE;
	}
	for (INT Index = 0; Index < Profile->AimComponents.Num(); ++Index)
	{
		if (Profile->AimComponents(Index).BoneName == Name)
		{
			return TRUE;
		}
	}
	return FALSE;
}

INT UAnimNodeAimOffset::GetComponentIdxFromBoneIdx(INT BoneIndex, UBOOL bCreate)
{
	if (BoneIndex == INDEX_NONE)
	{
		return INDEX_NONE;
	}
	FAimOffsetProfile* Profile = GetCurrentProfile();
	if (!Profile)
	{
		return INDEX_NONE;
	}
	if (BoneToAimCpnt.IsValidIndex(BoneIndex) && BoneToAimCpnt(BoneIndex) != INDEX_NONE)
	{
		return BoneToAimCpnt(BoneIndex);
	}
	if (!bCreate)
	{
		return INDEX_NONE;
	}

	USkeletalMesh* Mesh = SkelComponent->SkeletalMesh;
	const FName Name = Mesh->RefSkeleton(BoneIndex).Name;
	if (Name == NAME_None)
	{
		return INDEX_NONE;
	}

	INT InsertIndex = 0;
	for (; InsertIndex < Profile->AimComponents.Num(); ++InsertIndex)
	{
		const INT OtherBone = Mesh->MatchRefBone(Profile->AimComponents(InsertIndex).BoneName);
		if (OtherBone != INDEX_NONE && OtherBone > BoneIndex)
		{
			break;
		}
	}
	Profile->AimComponents.InsertZeroed(InsertIndex);
	Profile->AimComponents(InsertIndex).BoneName = Name;
	for (INT Direction = ANIMAIM_LEFTUP; Direction <= ANIMAIM_RIGHTDOWN; ++Direction)
	{
		SetBoneAimQuaternion(InsertIndex, static_cast<EAnimAimDir>(Direction), FQuat::Identity);
	}
	UpdateListOfRequiredBones();
	return InsertIndex;
}

UBOOL UAnimNodeAimOffset::ExtractAnimationData(UAnimNodeSequence* Sequence, FName Animation, TArray<FBoneAtom>& Atoms)
{
	Sequence->SetAnim(Animation);
	if (!Sequence->AnimSeq)
	{
		return FALSE;
	}

	const INT NumBones = SkelComponent->SkeletalMesh->RefSkeleton.Num();
	TArray<BYTE> DesiredBones;
	DesiredBones.Add(NumBones);
	for (INT Bone = 0; Bone < NumBones; ++Bone)
	{
		DesiredBones(Bone) = static_cast<BYTE>(Bone);
	}

	FMemMark Mark(GMainThreadMemStack);
	FBoneAtomArray SampledAtoms;
	SampledAtoms.Add(NumBones);
	FBoneAtom RootMotion;
	INT bHasRootMotion;
	FCurveKeyArray CurveKeys;
	Sequence->GetBoneAtoms(SampledAtoms, DesiredBones, RootMotion, bHasRootMotion, CurveKeys);
	Atoms = SampledAtoms;
	Mark.Pop();
	return TRUE;
}

void UAnimNodeAimOffset::ExtractOffsets(TArray<FBoneAtom>& ReferenceAtoms, TArray<FBoneAtom>& TargetAtoms, EAnimAimDir Direction)
{
	const TArray<FMeshBone>& Skeleton = SkelComponent->SkeletalMesh->RefSkeleton;
	TArray<FMatrix> MeshSpaceTarget;
	MeshSpaceTarget.Add(TargetAtoms.Num());
	for (INT Bone = 0; Bone < TargetAtoms.Num(); ++Bone)
	{
		FMatrix& Target = MeshSpaceTarget(Bone);
		Target = TargetAtoms(Bone).ToMatrix();
		FMatrix Source = ReferenceAtoms(Bone).ToMatrix();
		if (Bone != 0)
		{
			const FMatrix& Parent = MeshSpaceTarget(Skeleton(Bone).ParentIndex);
			Target = Target * Parent;
			Source = Source * Parent;
		}

		const FVector Translation = Target.GetOrigin() - Source.GetOrigin();
		if (!Translation.IsNearlyZero())
		{
			SetBoneAimTranslation(GetComponentIdxFromBoneIdx(Bone, TRUE), Direction, Translation);
		}

		FMatrix TargetRotation = Target;
		TargetRotation.RemoveScaling();
		TargetRotation.SetOrigin(FVector(0.f));
		Source.RemoveScaling();
		Source.SetOrigin(FVector(0.f));
		const FQuat Rotation(Source.Inverse() * TargetRotation);
		if (!FRotator(Rotation).IsZero())
		{
			SetBoneAimQuaternion(GetComponentIdxFromBoneIdx(Bone, TRUE), Direction, Rotation);
		}
	}
}

void UAnimNodeAimOffset::BakeOffsetsFromAnimations()
{
	if (!SkelComponent || !SkelComponent->SkeletalMesh)
	{
		appMsgf(AMT_OK, TEXT(" No SkeletalMesh to import animations from. Aborting."));
		return;
	}
	FAimOffsetProfile* Profile = GetCurrentProfile();
	if (!Profile)
	{
		return;
	}

	Profile->AimComponents.Empty();
	BoneToAimCpnt.Empty();
	UAnimNodeSequence* Sequence = ConstructObject<UAnimNodeSequence>(UAnimNodeSequence::StaticClass());
	Sequence->SkelComponent = SkelComponent;
	TArray<FBoneAtom> Center;
	if (!ExtractAnimationData(Sequence, Profile->AnimName_CC, Center))
	{
		appMsgf(AMT_OK, TEXT(" Couldn't get CenterCenter pose, this is necessary. Aborting."));
		return;
	}

	const struct { EAnimAimDir Direction; FName Name; } Samples[] =
	{
		{ ANIMAIM_LEFTUP, Profile->AnimName_LU }, { ANIMAIM_LEFTCENTER, Profile->AnimName_LC },
		{ ANIMAIM_LEFTDOWN, Profile->AnimName_LD }, { ANIMAIM_CENTERUP, Profile->AnimName_CU },
		{ ANIMAIM_CENTERDOWN, Profile->AnimName_CD }, { ANIMAIM_RIGHTUP, Profile->AnimName_RU },
		{ ANIMAIM_RIGHTCENTER, Profile->AnimName_RC }, { ANIMAIM_RIGHTDOWN, Profile->AnimName_RD }
	};
	TArray<FBoneAtom> Atoms;
	for (const auto& Sample : Samples)
	{
		if (ExtractAnimationData(Sequence, Sample.Name, Atoms))
		{
			ExtractOffsets(Center, Atoms, Sample.Direction);
		}
	}
	UpdateListOfRequiredBones();
	Sequence->SkelComponent = NULL;
	appMsgf(AMT_OK, TEXT(" Export finished, check log for details."));
}
#endif
