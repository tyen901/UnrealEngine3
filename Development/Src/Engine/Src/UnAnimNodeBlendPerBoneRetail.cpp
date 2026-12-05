#include "EnginePrivate.h"
#include "EngineAnimClasses.h"

#if UE3_RETAIL_NATIVE_LOOKUP

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(UAnimNodeBlendPerBone) == 0x100);
static_assert(offsetof(UAnimNodeBlendPerBone, BranchStartBoneName) == 0xdc);
static_assert(offsetof(UAnimNodeBlendPerBone, Child2PerBoneWeight) == 0xe8);
static_assert(offsetof(UAnimNodeBlendPerBone, LocalToCompReqBones) == 0xf4);
#endif

IMPLEMENT_CLASS(UAnimNodeBlendPerBone);

void UAnimNodeBlendPerBone::InitAnim(USkeletalMeshComponent* MeshComp, UAnimNodeBlendBase* Parent)
{
	Super::InitAnim(MeshComp, Parent);
	BuildWeightList();
}

void UAnimNodeBlendPerBone::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	const FName Property = Event.Property ? Event.Property->GetFName() : NAME_None;
	if (Property == FName(TEXT("BranchStartBoneName")) || Property == FName(TEXT("bOnlyJointsBelowParent")))
	{
		BuildWeightList();
	}
	Super::PostEditChangeProperty(Event);
}

void UAnimNodeBlendPerBone::BuildWeightList()
{
	if (!SkelComponent || !SkelComponent->SkeletalMesh)
	{
		return;
	}

	USkeletalMesh* Mesh = SkelComponent->SkeletalMesh;
	const TArray<FMeshBone>& RefSkel = Mesh->RefSkeleton;
	Child2PerBoneWeight.Reset();
	Child2PerBoneWeight.AddZeroed(RefSkel.Num());

	TArray<INT> BranchStartIndices;
	BranchStartIndices.Reserve(BranchStartBoneName.Num());
	for (INT Index = 0; Index < BranchStartBoneName.Num(); ++Index)
	{
		BranchStartIndices.AddItem(SkelComponent->MatchRefBone(BranchStartBoneName(Index)));
	}

	for (INT BoneIndex = 0; BoneIndex < RefSkel.Num(); ++BoneIndex)
	{
		const INT ParentIndex = RefSkel(BoneIndex).ParentIndex;
		const UBOOL bStart = bOnlyJointsBelowParent
			? BoneIndex > 0 && BranchStartIndices.ContainsItem(ParentIndex)
			: BranchStartIndices.ContainsItem(BoneIndex);
		if (bStart)
		{
			Child2PerBoneWeight(BoneIndex) = 1.f;
		}
		else if (BoneIndex > 0)
		{
			Child2PerBoneWeight(BoneIndex) = Child2PerBoneWeight(ParentIndex);
		}
	}

	LocalToCompReqBones.Empty();
	for (INT BoneIndex = 1; BoneIndex < RefSkel.Num(); ++BoneIndex)
	{
		if (Child2PerBoneWeight(BoneIndex) != Child2PerBoneWeight(BoneIndex - 1))
		{
			LocalToCompReqBones.AddItem(BYTE(BoneIndex));
		}
	}
	EnsureParentsPresent(LocalToCompReqBones, Mesh);
}

void UAnimNodeBlendPerBone::UpdateChildWeight(INT ChildIndex)
{
	if (ChildIndex == 0)
	{
		FAnimBlendChild& Source = Children(0);
		Source.TotalWeight = NodeTotalWeight;
		Source.Anim->TotalWeightAccumulator += Source.TotalWeight;
	}
	else
	{
		Super::UpdateChildWeight(ChildIndex);
	}
}

void UAnimNodeBlendPerBone::GetBoneAtoms(FBoneAtomArray& Atoms, const TArray<BYTE>& DesiredBones,
	FBoneAtom& RootMotionDelta, INT& bHasRootMotion, FCurveKeyArray& CurveKeys)
{
	if (GetCachedResults(Atoms, RootMotionDelta, bHasRootMotion, CurveKeys, DesiredBones.Num()))
	{
		return;
	}

	const TArray<FMeshBone>& RefSkel = SkelComponent->SkeletalMesh->RefSkeleton;
	if (Children(0).Weight >= 1.f - ZERO_ANIMWEIGHT_THRESH)
	{
		if (Children(0).Anim)
		{
			Children(0).Anim->GetBoneAtoms(Atoms, DesiredBones, RootMotionDelta, bHasRootMotion, CurveKeys);
		}
		else
		{
			FillWithRefPose(Atoms, DesiredBones, RefSkel);
			RootMotionDelta.SetIdentity();
			bHasRootMotion = FALSE;
		}
		return;
	}

	FBoneAtomArray ChildAtoms[2];
	FBoneAtom ChildRootMotion[2] = {FBoneAtom::Identity, FBoneAtom::Identity};
	INT ChildHasRootMotion[2] = {FALSE, FALSE};
	for (INT ChildIndex = 0; ChildIndex < 2; ++ChildIndex)
	{
		ChildAtoms[ChildIndex].Add(RefSkel.Num());
		if (Children(ChildIndex).Anim)
		{
			Children(ChildIndex).Anim->GetBoneAtoms(ChildAtoms[ChildIndex], DesiredBones,
				ChildRootMotion[ChildIndex], ChildHasRootMotion[ChildIndex], CurveKeys);
		}
		else
		{
			FillWithRefPose(ChildAtoms[ChildIndex], DesiredBones, RefSkel);
		}
	}

	TArray<FMatrix> ChildCompSpace[2];
	TArray<FMatrix> BlendedCompSpace;
	if (!bForceLocalSpaceBlend)
	{
		ChildCompSpace[0].Add(RefSkel.Num());
		ChildCompSpace[1].Add(RefSkel.Num());
		BlendedCompSpace.Add(RefSkel.Num());
	}

	INT RequiredIndex = 0;
	for (INT Index = 0; Index < DesiredBones.Num(); ++Index)
	{
		const INT BoneIndex = DesiredBones(Index);
		const FLOAT Weight = Child2PerBoneWeight(BoneIndex) * Children(1).Weight;
		const FBoneAtom& Source = ChildAtoms[0](BoneIndex);
		const FBoneAtom& Target = ChildAtoms[1](BoneIndex);
		FBoneAtom& Atom = Atoms(BoneIndex);

		Atom.Blend(Source, Target, Weight);
		if (!bForceLocalSpaceBlend && RequiredIndex < LocalToCompReqBones.Num() &&
			BoneIndex == LocalToCompReqBones(RequiredIndex))
		{
			++RequiredIndex;
			const INT ParentIndex = RefSkel(BoneIndex).ParentIndex;
			FMatrix& SourceMatrix = ChildCompSpace[0](BoneIndex);
			FMatrix& TargetMatrix = ChildCompSpace[1](BoneIndex);
			SourceMatrix = Source.ToMatrix();
			TargetMatrix = Target.ToMatrix();
			if (BoneIndex > 0)
			{
				SourceMatrix *= ChildCompSpace[0](ParentIndex);
				TargetMatrix *= ChildCompSpace[1](ParentIndex);
			}

			FMatrix& BlendedMatrix = BlendedCompSpace(BoneIndex);
			if (Weight <= ZERO_ANIMWEIGHT_THRESH)
			{
				BlendedMatrix = SourceMatrix;
			}
			else if (Weight >= 1.f - ZERO_ANIMWEIGHT_THRESH)
			{
				BlendedMatrix = TargetMatrix;
			}
			else
			{
				const FQuat SourceRotation(SourceMatrix);
				const FQuat TargetRotation(TargetMatrix);
				FQuat Rotation = (SourceRotation * (1.f - Weight)) +
					(TargetRotation * (((SourceRotation | TargetRotation) < 0.f) ? -Weight : Weight));
				Rotation.Normalize();
				BlendedMatrix = FBoneAtom(Rotation, SourceMatrix.GetOrigin(), 1.f).ToMatrix();
			}
			const FMatrix LocalMatrix = BoneIndex > 0
				? BlendedMatrix * BlendedCompSpace(ParentIndex).Inverse()
				: BlendedMatrix;
			Atom.SetRotation(FQuat(LocalMatrix));
		}

		if (BoneIndex == 0)
		{
			bHasRootMotion = ChildHasRootMotion[0] || ChildHasRootMotion[1];
			if (ChildHasRootMotion[0] && ChildHasRootMotion[1])
			{
				RootMotionDelta.Blend(ChildRootMotion[0], ChildRootMotion[1], Weight);
			}
			else if (bHasRootMotion)
			{
				RootMotionDelta = ChildRootMotion[ChildHasRootMotion[0] ? 0 : 1];
			}
		}
	}

	SaveCachedResults(Atoms, RootMotionDelta, bHasRootMotion, CurveKeys, DesiredBones.Num());
}

namespace UE3::RetailEngine
{
UClass* StaticClassAnimNodeBlendPerBone()
{
	return UAnimNodeBlendPerBone::StaticClass();
}
}
#endif
