/*=============================================================================
	UnAnimPose.cpp: Skeletal pose evaluation and pose caching.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "AnimationEncodingFormat.h"

const FBoneAtom FBoneAtom::Identity(FQuat(0.f,0.f,0.f,1.f), FVector(0.f, 0.f, 0.f), 1.f);

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
namespace
{
static_assert(sizeof(FAnimNodeBoneAtom) == sizeof(FBoneAtom));
static_assert(sizeof(FAnimNodeBoneAtom) == 0x20);
static_assert(offsetof(FAnimNodeBoneAtom,Translation) == 0x10);
static_assert(offsetof(FAnimNodeBoneAtom,Scale) == 0x1c);

void CopyCachedPose(FBoneAtomArray& Atoms,const TArray<FAnimNodeBoneAtom>& Cache)
{
	appMemcpy(Atoms.GetData(),Cache.GetData(),Cache.Num()*sizeof(FAnimNodeBoneAtom));
}
}
#endif

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
/** Template to use optimized bigblock memcpy to copy arrays of POD data */
template<typename T, typename A1, typename A2>
static void FastBoneArrayCopy(TArray<T,A1>& Dest, const TArray<T,A2>& Src)
{
	INT Num = Src.Num();
	Dest.Empty(Num);
	Dest.Add(Num);
	appBigBlockMemcpy(Dest.GetData(), Src.GetData(), sizeof(T) * Num);
}

// Use AnimBlendTypes (see Enum definition in AnimNodeBlendBase.uc)
#define USEANIMBLENDTYPES	1

#if USEANIMBLENDTYPES	
	#define GET_CHILD_BLENDWEIGHT(i)	Children(i).BlendWeight	
#else	// Revert to linear blends (old way).
	#define GET_CHILD_BLENDWEIGHT(i)	Children(i).Weight
#endif

#if 0 && !CONSOLE
	#define DEBUGBLENDTYPEWEIGHTS(x)	{ ##x }
#else
	#define DEBUGBLENDTYPEWEIGHTS(x)
#endif

FLOAT UAnimNodeBlendBase::GetBlendWeight(FLOAT ChildWeight)
{
#if USEANIMBLENDTYPES
	return AlphaToBlendType(ChildWeight, BlendType);
#else
	return ChildWeight;
#endif
}

FORCEINLINE void UAnimNodeBlendBase::SetBlendTypeWeights()
{
#if USEANIMBLENDTYPES
	DEBUGBLENDTYPEWEIGHTS( debugf(TEXT("SetBlendTypeWeights %s, %d"), *NodeName.ToString(), BlendType); )
	FLOAT AccumulatedWeight = 0.f;
	for(INT i=0; i<Children.Num(); i++)
	{
		Children(i).BlendWeight = 0.f;

		// Don't consider additive nodes as their weight doesn't sum up to 1.f
		if( !Children(i).bIsAdditive && Children(i).Weight > ZERO_ANIMWEIGHT_THRESH )
		{
			Children(i).BlendWeight = GetBlendWeight(Children(i).Weight);
			check(Children(i).BlendWeight >= 0 && Children(i).BlendWeight <= 1.f)
			DEBUGBLENDTYPEWEIGHTS( debugf(TEXT(" %d, Weight: %f BlendWeight: %f"), i, Children(i).Weight, Children(i).BlendWeight); );
			AccumulatedWeight += Children(i).BlendWeight;
		}
	}

	DEBUGBLENDTYPEWEIGHTS( debugf(TEXT(" AccumulatedWeight: %f"), AccumulatedWeight); )

	// See if we need to renormalize weights.
	if( BlendType != ABT_Linear && AccumulatedWeight > ZERO_ANIMWEIGHT_THRESH && Abs(AccumulatedWeight - 1.f) > ZERO_ANIMWEIGHT_THRESH )
	{
		const FLOAT Normalizer = 1.f / AccumulatedWeight;
		DEBUGBLENDTYPEWEIGHTS( debugf(TEXT(" Normalizer: %f"), Normalizer); )
		for(INT i=0; i<Children.Num(); i++)
		{
			if( !Children(i).bIsAdditive && GET_CHILD_BLENDWEIGHT(i) > ZERO_ANIMWEIGHT_THRESH )
			{
				Children(i).BlendWeight *= Normalizer;
			}
		}
	}
#endif
}
#endif

void UAnimNode::ClearCachedResult()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	CachedBoneAtoms.Empty();
#else
	// clear it 

	CachedBoneAtoms.Empty();
	CachedCurveKeys.Empty();
	CachedNumDesiredBones = 0;
#endif
}

void UAnimNode::FillWithRefPose(TArray<FBoneAtom>& OutAtoms, const TArray<BYTE>& DesiredBones, const TArray<struct FMeshBone>& RefSkel)
{
	check( OutAtoms.Num() == RefSkel.Num() );

	for(INT i=0; i<DesiredBones.Num(); i++)
	{
		const INT BoneIndex				= DesiredBones(i);
		const FMeshBone& RefSkelBone	= RefSkel(BoneIndex);
		FBoneAtom& OutAtom				= OutAtoms(BoneIndex);

		OutAtom.SetComponents(
			RefSkelBone.BonePos.Orientation,
			RefSkelBone.BonePos.Position);
	}
}

void UAnimNode::FillWithRefPose(FBoneAtomArray& OutAtoms, const TArray<BYTE>& DesiredBones, const TArray<struct FMeshBone>& RefSkel)
{
	check( OutAtoms.Num() == RefSkel.Num() );

	for(INT i=0; i<DesiredBones.Num(); i++)
	{
		const INT BoneIndex				= DesiredBones(i);
		const FMeshBone& RefSkelBone	= RefSkel(BoneIndex);
		FBoneAtom& OutAtom				= OutAtoms(BoneIndex);

		OutAtom.SetComponents(
			RefSkelBone.BonePos.Orientation,
			RefSkelBone.BonePos.Position);
	}
}

void UAnimNode::GetBoneAtoms(FBoneAtomArray& Atoms, const TArray<BYTE>& DesiredBones, FBoneAtom& RootMotionDelta, INT& bHasRootMotion, FCurveKeyArray& CurveKeys)
{
	START_GETBONEATOM_TIMER

	// No root motion here, move along, nothing to see...
	RootMotionDelta.SetIdentity();
	bHasRootMotion	= 0;

	const INT NumAtoms = SkelComponent->SkeletalMesh->RefSkeleton.Num();
	check(NumAtoms == Atoms.Num());
	FillWithRefPose(Atoms, DesiredBones, SkelComponent->SkeletalMesh->RefSkeleton);
}

UBOOL UAnimNode::GetCachedResults(FBoneAtomArray& OutAtoms, FBoneAtom& OutRootMotionDelta, INT& bOutHasRootMotion, FCurveKeyArray& OutCurveKeys, INT NumDesiredBones)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (NodeCachedAtomsTag != SkelComponent->CachedAtomsTag || CachedBoneAtoms.Num() != OutAtoms.Num())
	{
		return FALSE;
	}
	CopyCachedPose(OutAtoms,CachedBoneAtoms);
	OutRootMotionDelta = CachedRootMotionDelta;
	bOutHasRootMotion = bCachedHasRootMotion;
	return TRUE;
#else
	// See if results are cached, and cached array is the same size as the target array.
	if( !bDisableCaching 
		&& NodeCachedAtomsTag == SkelComponent->CachedAtomsTag 
		&& CachedBoneAtoms.Num() == OutAtoms.Num() 
		&& CachedNumDesiredBones == NumDesiredBones )
	{
		FastBoneArrayCopy(OutAtoms,CachedBoneAtoms);
		OutCurveKeys += CachedCurveKeys;
		OutRootMotionDelta = CachedRootMotionDelta;
		bOutHasRootMotion = bCachedHasRootMotion;
		return TRUE;
	}
	else
	{
		return FALSE;
	}
#endif
}

UBOOL UAnimNode::ShouldSaveCachedResults()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	return ParentNodes.Num() > 1;
#else
	// If we have two or more relevant parents, cache results
	if( ParentNodes.Num() > 1 )
	{
		INT NumRelevantParents = 0;
		UAnimNode::CurrentSearchTag++;
		for(INT i=0; i<ParentNodes.Num() && NumRelevantParents<2; i++)
		{
			UAnimNodeBlendBase* ParentNode = ParentNodes(i);

			// Touch parent nodes only once...
			if( ParentNode->SearchTag == UAnimNode::CurrentSearchTag )
			{
				continue;
			}

			ParentNode->SearchTag = UAnimNode::CurrentSearchTag;

			if( ParentNode->bRelevant )
			{
				// Find the matching child weight... Because the parent could be relevant, but not that child.
				for(INT ChildIdx=0; ChildIdx<ParentNode->Children.Num(); ChildIdx++)
				{
					if( ParentNode->Children(ChildIdx).Anim == this )
					{
						if( ParentNode->Children(ChildIdx).Weight * ParentNode->NodeTotalWeight > ZERO_ANIMWEIGHT_THRESH )
						{
							NumRelevantParents++;
						}
						break;
					}
				}
			}
		}
		return (NumRelevantParents >= 2);
	}

	// Do not cache results for nodes which only have one parent- it is unnecessary.
	return FALSE;
#endif
}

void UAnimNode::SaveCachedResults(const FBoneAtomArray& NewAtoms, const FBoneAtom& NewRootMotionDelta, INT bNewHasRootMotion, const FCurveKeyArray& NewCurveKeys, INT NumDesiredBones)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (ShouldSaveCachedResults())
	{
		CachedBoneAtoms.Reset(NewAtoms.Num());
		CachedBoneAtoms.Add(NewAtoms.Num());
		appMemcpy(CachedBoneAtoms.GetData(),NewAtoms.GetData(),NewAtoms.Num()*sizeof(FAnimNodeBoneAtom));
		CachedRootMotionDelta = NewRootMotionDelta;
		bCachedHasRootMotion = bNewHasRootMotion;
	}
	else
	{
		CachedBoneAtoms.Empty();
	}
	NodeCachedAtomsTag = SkelComponent->CachedAtomsTag;
#else
	check(SkelComponent);

	// If Caching is disabled, don't bother
	if( bDisableCaching )
	{
		return;
	}

	// We make sure the cache is empty.
	if( !ShouldSaveCachedResults() )
	{
		CachedBoneAtoms.Empty();
		CachedCurveKeys.Empty();
		CachedNumDesiredBones = 0;
	}
	else
	{
		FastBoneArrayCopy(CachedBoneAtoms,NewAtoms);
		FastBoneArrayCopy(CachedCurveKeys,NewCurveKeys);
		CachedRootMotionDelta = NewRootMotionDelta;
		bCachedHasRootMotion = bNewHasRootMotion;
		CachedNumDesiredBones = NumDesiredBones;
		if (!ShouldKeepCachedResult())
		{
			NodesRequiringCacheClear.AddItem(this);
		}
	}

	// Change flag to indicate cache is up to date
	NodeCachedAtomsTag = SkelComponent->CachedAtomsTag;
#endif
}

void UAnimNodeBlendBase::GetBoneAtoms(FBoneAtomArray& Atoms, const TArray<BYTE>& DesiredBones, FBoneAtom& RootMotionDelta, INT& bHasRootMotion, FCurveKeyArray& CurveKeys)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (GetCachedResults(Atoms,RootMotionDelta,bHasRootMotion,CurveKeys,DesiredBones.Num()))
	{
		return;
	}

	const TArray<FMeshBone>& RefSkeleton = SkelComponent->SkeletalMesh->RefSkeleton;
	RootMotionDelta.SetIdentity();
	bHasRootMotion = 0;

	INT LastChild = INDEX_NONE;
	INT NumChildren = 0;
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		if (Children(Index).Weight > ZERO_ANIMWEIGHT_THRESH)
		{
			LastChild = Index;
			++NumChildren;
		}
	}

	if (NumChildren == 0)
	{
		FillWithRefPose(Atoms,DesiredBones,RefSkeleton);
		return;
	}
	if (NumChildren == 1 && Children(LastChild).Weight >= 1.f - ZERO_ANIMWEIGHT_THRESH)
	{
		GetChildBoneAtoms(LastChild,Atoms,DesiredBones,RootMotionDelta,bHasRootMotion,CurveKeys);
		SaveCachedResults(Atoms,RootMotionDelta,bHasRootMotion,CurveKeys,DesiredBones.Num());
		return;
	}

	FBoneAtomArray ChildAtoms;
	ChildAtoms.Add(Atoms.Num());
	UBOOL bFirstPose = TRUE;
	FLOAT RootWeight = 0.f;
	for (INT Index = 0; Index <= LastChild; ++Index)
	{
		FAnimBlendChild& Child = Children(Index);
		if (Child.Weight <= ZERO_ANIMWEIGHT_THRESH)
		{
			continue;
		}

		FBoneAtom ChildRoot;
		GetChildBoneAtoms(Index,ChildAtoms,DesiredBones,ChildRoot,Child.bHasRootMotion,CurveKeys);
		Child.RootMotion = ChildRoot;
		const ScalarRegister Weight(Child.Weight);
		for (INT DesiredIndex = 0; DesiredIndex < DesiredBones.Num(); ++DesiredIndex)
		{
			const INT BoneIndex = DesiredBones(DesiredIndex);
			if (bFirstPose)
			{
				Atoms(BoneIndex) = ChildAtoms(BoneIndex) * Weight;
			}
			else
			{
				Atoms(BoneIndex).AccumulateWithShortestRotation(ChildAtoms(BoneIndex),Weight);
			}
		}
		bFirstPose = FALSE;
		if (Child.bHasRootMotion)
		{
			RootWeight += Child.Weight;
		}
	}
	for (INT DesiredIndex = 0; DesiredIndex < DesiredBones.Num(); ++DesiredIndex)
	{
		Atoms(DesiredBones(DesiredIndex)).NormalizeRotation();
	}

	if (RootWeight > 0.f)
	{
		for (INT Index = 0; Index <= LastChild; ++Index)
		{
			const FAnimBlendChild& Child = Children(Index);
			if (Child.Weight <= ZERO_ANIMWEIGHT_THRESH || !Child.bHasRootMotion)
			{
				continue;
			}
			const ScalarRegister Weight(Child.Weight / RootWeight);
			const FBoneAtom ChildRoot = Child.RootMotion;
			if (!bHasRootMotion)
			{
				RootMotionDelta = ChildRoot * Weight;
				bHasRootMotion = 1;
			}
			else
			{
				RootMotionDelta.AccumulateWithShortestRotation(ChildRoot, Weight);
			}
		}
		RootMotionDelta.NormalizeRotation();
	}
	SaveCachedResults(Atoms,RootMotionDelta,bHasRootMotion,CurveKeys,DesiredBones.Num());
#else
	START_GETBONEATOM_TIMER

	// See if results are cached.
	if( GetCachedResults(Atoms, RootMotionDelta, bHasRootMotion, CurveKeys, DesiredBones.Num()) )
	{
		return;
	}

	// Handle case of a blend with no children.
	if (Children.Num())
	{
	}
	else
	{
		RootMotionDelta.SetIdentity();
		bHasRootMotion	= 0;
		FillWithRefPose(Atoms, DesiredBones, SkelComponent->SkeletalMesh->RefSkeleton);
		return;
	}

#ifdef _DEBUG
	// Check all children weights sum to 1.0
	if( Abs(GetChildWeightTotal() - 1.f) > ZERO_ANIMWEIGHT_THRESH )
	{
		AActor* Owner = SkelComponent->GetOwner();
		warnf(TEXT("WARNING: AnimNodeBlendBase has Children weights which do not sum to 1 - Node: %s, NodeName: %s, Owner: %s"), 
			*GetFName().ToString(), *NodeName.ToString(), Owner ? *Owner->GetFName().ToString() : TEXT("NULL"));	

		FLOAT TotalWeight = 0.f;
		for(INT i=0; i<Children.Num(); i++)
		{
			UAnimNode* ANode = Children(i).Anim;
			warnf(TEXT("[%i] %s, Weight: %f, Children: %s (%s), bIsAdditive: %d"), 
				i, 
				*Children(i).Name.ToString(), 
				Children(i).Weight, 
				(ANode ? *ANode->GetFName().ToString() : TEXT("NULL")), 
				(ANode ? *ANode->NodeName.ToString() : TEXT("None")), 
				Children(i).bIsAdditive );	

			if( !Children(i).bIsAdditive )
			{
				TotalWeight += Children(i).Weight;
			}
		}

		debugf( TEXT("Total Weight: %f"), TotalWeight );
		check( Abs(GetChildWeightTotal() - 1.f) <= ZERO_ANIMWEIGHT_THRESH );
	}
#endif

	const INT NumAtoms = SkelComponent->SkeletalMesh->RefSkeleton.Num();
	check( NumAtoms == Atoms.Num() );

	// Get information on our relevant children.
	INT		LastChildAddIndex		= INDEX_NONE;
	INT		LastChildNonAddIndex	= INDEX_NONE;
	INT		NumRelevantAddAnims		= 0;
	INT		NumRelevantNonAddAnims	= 0;
	UBOOL	bHasAdditiveAnimations	= FALSE;

	// Children Curve Keys for blending later
	const INT PresizingChildCount = 6;

	TArray< FCurveKeyArray, TInlineAllocator<PresizingChildCount, TMemStackAllocator<GMainThreadMemStack> > > ChildrenCurveKeys;
	ChildrenCurveKeys.Empty(Children.Num());
	ChildrenCurveKeys.AddZeroed(Children.Num());

	TArray<INT, TInlineAllocator<PresizingChildCount, TMemStackAllocator<GMainThreadMemStack> > > ChildrenHasRootMotion;
	ChildrenHasRootMotion.Empty(Children.Num());
	ChildrenHasRootMotion.AddZeroed(Children.Num());

	TArray<FBoneAtom, TInlineAllocator<PresizingChildCount, TMemStackAllocator<GMainThreadMemStack> > > ChildrenRootMotion;
	ChildrenRootMotion.Empty(Children.Num());
	ChildrenRootMotion.Add(Children.Num());

	for(INT i=0; i<Children.Num(); i++)
	{
		if( Children(i).Weight > ZERO_ANIMWEIGHT_THRESH )
		{
			if( !Children(i).bIsAdditive )
			{
				LastChildNonAddIndex = i;
				NumRelevantNonAddAnims++;
			}
			else
			{
				bHasAdditiveAnimations = TRUE;
				LastChildAddIndex = i;
				NumRelevantAddAnims++;
			}
		}
	}

	if( LastChildNonAddIndex == INDEX_NONE )
	{
		AActor* Owner = SkelComponent->GetOwner();
		warnf(TEXT("LastChildNonAddIndex != INDEX_NONE - Node: %s, NodeName: %s, Owner: %s"), *GetFName().ToString(), *NodeName.ToString(), Owner ? *Owner->GetFName().ToString() : TEXT("NULL"));	
		for(INT i=0; i<Children.Num(); i++)
		{
			UAnimNode* ANode = Children(i).Anim;
			warnf(TEXT("[%i] %s, Weight: %f, Children: %s (%s), bIsAdditive: %d"), 
				i, 
				*Children(i).Name.ToString(), 
				Children(i).Weight, 
				(ANode ? *ANode->GetFName().ToString() : TEXT("NULL")), 
				(ANode ? *ANode->NodeName.ToString() : TEXT("None")), 
				Children(i).bIsAdditive );	
		}
	}
 	check(LastChildNonAddIndex != INDEX_NONE);

	// If only one child is relevant, just pass through this one.
	if( NumRelevantNonAddAnims == 1 )
	{
		if( Children(LastChildNonAddIndex).Anim )
		{
			EXCLUDE_CHILD_TIME
			if( !Children(LastChildNonAddIndex).bMirrorSkeleton )
			{
				Children(LastChildNonAddIndex).Anim->GetBoneAtoms(Atoms, DesiredBones, RootMotionDelta, bHasRootMotion, ChildrenCurveKeys(LastChildNonAddIndex));
			}
			else
			{
				GetMirroredBoneAtoms(Atoms, LastChildNonAddIndex, DesiredBones, RootMotionDelta, bHasRootMotion, ChildrenCurveKeys(LastChildNonAddIndex));
			}
#ifdef _DEBUG
			// Check that all bone atoms coming from animation are normalized
			for( INT ChckBoneIdx=0; ChckBoneIdx<DesiredBones.Num(); ChckBoneIdx++ )
			{
				const INT	BoneIndex = DesiredBones(ChckBoneIdx);
				check( Atoms(BoneIndex).IsRotationNormalized() );
			}

			if( bHasRootMotion )
			{
				check( RootMotionDelta.IsRotationNormalized() );
			}
#endif
		}
		else
		{
			RootMotionDelta.SetIdentity();
			bHasRootMotion	= 0;
			FillWithRefPose(Atoms, DesiredBones, SkelComponent->SkeletalMesh->RefSkeleton);
		}
	}
	else
	{
#if USEANIMBLENDTYPES
		// Translate weights into blend weights.
		SetBlendTypeWeights();
#endif
		FBoneAtomArray ChildAtoms;
		ChildAtoms.Add(NumAtoms);
		UBOOL bNoChildrenYet = TRUE;

		bHasRootMotion						= 0;
		INT		LastRootMotionChildIndex	= INDEX_NONE;
		ScalarRegister AccumulatedRootMotionWeight(ScalarZero);
		
		FBoneAtom* AtomsData = Atoms.GetTypedData();
		FBoneAtom* ChildAtomsData = ChildAtoms.GetTypedData();
		const unsigned char* DesiredBonesData = DesiredBones.GetTypedData();
		INT NumDesiredBones = DesiredBones.Num();
		check(NumDesiredBones > 0);

		// Iterate over each child getting its atoms, scaling them and adding them to output (Atoms array)
		// First pass non additive animations.
		for(INT i=0; i<=LastChildNonAddIndex; i++)
		{
			ScalarRegister VChildBlendWeight(GET_CHILD_BLENDWEIGHT(i));

			CONSOLE_PREFETCH(AtomsData + DesiredBonesData[0]);

			// If this child has non-zero weight, blend it into accumulator.
			if( !Children(i).bIsAdditive && GET_CHILD_BLENDWEIGHT(i) > ZERO_ANIMWEIGHT_THRESH )
			{
				// Get bone atoms from child node (if no child - use ref pose).
				if( Children(i).Anim )
				{
					EXCLUDE_CHILD_TIME
					if( !Children(i).bMirrorSkeleton )
					{
						GetChildBoneAtoms( i, ChildAtoms, DesiredBones, ChildrenRootMotion(i), ChildrenHasRootMotion(i), ChildrenCurveKeys(i));
					}
					else
					{
						GetMirroredBoneAtoms(ChildAtoms, i, DesiredBones, ChildrenRootMotion(i), ChildrenHasRootMotion(i), ChildrenCurveKeys(i));
					}

#ifdef _DEBUG
					// Check that all bone atoms coming from animation are normalized
					for( INT ChckBoneIdx=0; ChckBoneIdx<DesiredBones.Num(); ChckBoneIdx++ )
					{
						const INT BoneIndex = DesiredBones(ChckBoneIdx);
						check( ChildAtoms(BoneIndex).IsRotationNormalized() );
					}
#endif
					// If this children received root motion information, accumulate its weight
					if( ChildrenHasRootMotion(i) )
					{
						bHasRootMotion				= 1;
						LastRootMotionChildIndex	= i;
						AccumulatedRootMotionWeight += ScalarRegister(GET_CHILD_BLENDWEIGHT(i));
					}
				}
				else
				{	
					ChildrenRootMotion(i).SetIdentity();
					ChildrenHasRootMotion(i)	= 0;
					FillWithRefPose(ChildAtoms, DesiredBones, SkelComponent->SkeletalMesh->RefSkeleton);
				}

				if( bNoChildrenYet )
				{
					// We just write the first childrens atoms into the output array. Avoids zero-ing it out.
					for(INT j=0; j<DesiredBones.Num(); j++)
					{
						const INT BoneIndex = DesiredBones(j);
						Atoms(BoneIndex) = ChildAtoms(BoneIndex) * VChildBlendWeight;
					}

					bNoChildrenYet = FALSE;
				}
				else
				{
					for(INT j=0; j<DesiredBones.Num(); j++)
					{
						const INT BoneIndex = DesiredBones(j);
						Atoms(BoneIndex).AccumulateWithShortestRotation(ChildAtoms(BoneIndex), VChildBlendWeight);
					}
				}

				bNoChildrenYet = FALSE;
			}
		}

		// Normalize rotations
		for(INT j=0; j<DesiredBones.Num(); j++)
		{
			const INT BoneIndex = DesiredBones(j);
			Atoms(BoneIndex).NormalizeRotation();
		}

		//@TODO: Seems dead to me, since we normalize above...
#ifdef _DEBUG
		// Check that all bone atoms coming from animation are normalized
		for( INT ChckBoneIdx=0; ChckBoneIdx<DesiredBones.Num(); ChckBoneIdx++ )
		{
			const INT BoneIndex = DesiredBones(ChckBoneIdx);
			check( Atoms(BoneIndex).IsRotationNormalized() );
		}
#endif
		// 2nd pass, iterate over all children who received root motion
		// And blend root motion only between these children.
		if( bHasRootMotion )
		{
			bNoChildrenYet = TRUE;
			ScalarRegister InvAccumulatedRootMotionWeight = ScalarReciprocal(AccumulatedRootMotionWeight);
			for(INT i=0; i<=LastRootMotionChildIndex; i++)
			{
				if( !Children(i).bIsAdditive && GET_CHILD_BLENDWEIGHT(i) > ZERO_ANIMWEIGHT_THRESH && ChildrenHasRootMotion(i) )
				{
					const ScalarRegister Weight = ScalarRegister(GET_CHILD_BLENDWEIGHT(i)) * InvAccumulatedRootMotionWeight;

					// Accumulate Root Motion
					if( bNoChildrenYet )
					{
						RootMotionDelta = ChildrenRootMotion(i) * Weight;
						bNoChildrenYet	= FALSE;
					}
					else
					{
						RootMotionDelta.AccumulateWithShortestRotation(ChildrenRootMotion(i), Weight);
					}
				}
			}

			// Normalize rotation quaternion at the end.
			RootMotionDelta.NormalizeRotation();
		}
	}

	// If we have additive animations, do another pass for those
	if( bHasAdditiveAnimations )
	{
		// We don't allocate this array until we need it.
		FBoneAtomArray ChildAtoms;
		ChildAtoms.Add(NumAtoms);

		// Iterate over each child getting its atoms, scaling them and adding them to output (Atoms array)
		// First pass non additive animations.
		for(INT i=0; i<=LastChildAddIndex; i++)
		{
			if( Children(i).bIsAdditive )
			{
#if USEANIMBLENDTYPES
				// Compute blend weight for additive animations.
				// This is done separately as additive animations don't need to sum up to 1.
				Children(i).BlendWeight = 0.f;
				if( Children(i).Weight > ZERO_ANIMWEIGHT_THRESH )
				{
					Children(i).BlendWeight = GetBlendWeight(Children(i).Weight);
					check(Children(i).BlendWeight >= 0 && Children(i).BlendWeight <= 1.f)
					DEBUGBLENDTYPEWEIGHTS( debugf(TEXT(" ADDITIVE PASS %d, Weight: %f BlendWeight: %f"), i, Children(i).Weight, Children(i).BlendWeight); );
				}
#endif
				// Read the blend weight (note: do not merge these two reads)
				const FLOAT BlendWeight = GET_CHILD_BLENDWEIGHT(i);
				const ScalarRegister VBlendWeight(GET_CHILD_BLENDWEIGHT(i));

				// If this child has non-zero weight, blend it into accumulator.
				if( BlendWeight > ZERO_ANIMWEIGHT_THRESH )
				{
					// Get bone atoms from child node (if no child - skip).
					if( Children(i).Anim )
					{
						EXCLUDE_CHILD_TIME
						if( !Children(i).bMirrorSkeleton )
						{
							GetChildBoneAtoms( i, ChildAtoms, DesiredBones, ChildrenRootMotion(i), ChildrenHasRootMotion(i), ChildrenCurveKeys(i));
						}
						else
						{
							GetMirroredBoneAtoms(ChildAtoms, i, DesiredBones, ChildrenRootMotion(i), ChildrenHasRootMotion(i), ChildrenCurveKeys(i));
						}
#ifdef _DEBUG
						// Check that all bone atoms coming from animation are normalized
						for( INT ChckBoneIdx=0; ChckBoneIdx<DesiredBones.Num(); ChckBoneIdx++ )
						{
							const INT BoneIndex = DesiredBones(ChckBoneIdx);
							check( ChildAtoms(BoneIndex).IsRotationNormalized() );
						}
#endif
					}
					else
					{	
						continue;
					}

					for(INT j=0; j<DesiredBones.Num(); j++)
					{
						const INT BoneIndex = DesiredBones(j);
						FBoneAtom::BlendFromIdentityAndAccumulate(Atoms(BoneIndex), ChildAtoms(BoneIndex), VBlendWeight);
					}

					// If additive animation has root motion, then add it!
					if( ChildrenHasRootMotion(i) )
					{
						// If we didn't have non additive root motion, then it's all coming from additive.
						// So we need to set that up
						if( !bHasRootMotion )
						{
							bHasRootMotion = 1;
							RootMotionDelta.SetIdentity();
						}

						// Normalize rotation quaternion at the end.
						RootMotionDelta.Accumulate(ChildrenRootMotion(i), VBlendWeight);
						RootMotionDelta.NormalizeRotation();
					}
				}
			}
		}
	}

#ifdef _DEBUG
	// Check that all bone atoms coming from animation are normalized
	for( INT ChckBoneIdx=0; ChckBoneIdx<DesiredBones.Num(); ChckBoneIdx++ )
	{
		const INT BoneIndex = DesiredBones(ChckBoneIdx);
		check( Atoms(BoneIndex).IsRotationNormalized() );
	}

	if( bHasRootMotion )
	{
		check( RootMotionDelta.IsRotationNormalized() );
	}
#endif

	// returns result of blending
	if (GIsEditor || SkelComponent->bRecentlyRendered)
	{
		FCurveKeyArray NewCurveKeys;
		if ( ChildrenCurveKeys.Num() > 1 && BlendCurveWeights(ChildrenCurveKeys, NewCurveKeys)  > 0 )
		{
			CurveKeys += NewCurveKeys;
		}
		else if (ChildrenCurveKeys.Num() == 1)
		{
			CurveKeys += ChildrenCurveKeys(0);
		}

#if WITH_EDITORONLY_DATA
#if !FINAL_RELEASE
		if ( GIsEditor )
		{
			if (ChildrenCurveKeys.Num() == 1)
			{
				LastUpdatedAnimMorphKeys = ChildrenCurveKeys(0);
			}
			else
			{
				// editor only variable for morph debugging
				LastUpdatedAnimMorphKeys = NewCurveKeys;
			}
		}
#endif
#endif // WITH_EDITORONLY_DATA
	}

	SaveCachedResults(Atoms, RootMotionDelta, bHasRootMotion, CurveKeys, DesiredBones.Num());
#endif
}

void UAnimNodeBlendBase::GetChildBoneAtoms( INT ChildIdx, FBoneAtomArray& Atoms, const TArray<BYTE>& DesiredBones, FBoneAtom& RootMotionDelta, INT& bHasRootMotion, FCurveKeyArray& CurveKeys )
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	const FAnimBlendChild& Child = Children(ChildIdx);
	if (!Child.Anim)
	{
		RootMotionDelta.SetIdentity();
		bHasRootMotion = 0;
		FillWithRefPose(Atoms,DesiredBones,SkelComponent->SkeletalMesh->RefSkeleton);
	}
	else if (Child.bMirrorSkeleton)
	{
		GetMirroredBoneAtoms(Atoms,ChildIdx,DesiredBones,RootMotionDelta,bHasRootMotion,CurveKeys);
	}
	else
	{
		Child.Anim->GetBoneAtoms(Atoms,DesiredBones,RootMotionDelta,bHasRootMotion,CurveKeys);
	}
#else
	Children(ChildIdx).Anim->GetBoneAtoms( Atoms, DesiredBones, RootMotionDelta, bHasRootMotion, CurveKeys );
#endif
}

UBOOL UAnimNodeSequence::GetCachedResults(FBoneAtomArray& OutAtoms, FBoneAtom& OutRootMotionDelta, INT& bOutHasRootMotion, FCurveKeyArray& OutCurveKeys, INT NumDesiredBones)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (CachedBoneAtoms.Num() != OutAtoms.Num())
	{
		return FALSE;
	}
	CopyCachedPose(OutAtoms,CachedBoneAtoms);
	OutRootMotionDelta = CachedRootMotionDelta;
	bOutHasRootMotion = bCachedHasRootMotion;
	return TRUE;
#else
	check(SkelComponent);

	// See if cached array is the same size as the target array.
	// Don't check for CachedAtomsTag as if the animation is paused, we don't want to recache it.
	if( !bDisableCaching && CachedNumDesiredBones == NumDesiredBones && CachedBoneAtoms.Num() == OutAtoms.Num() )
	{
		OutAtoms = CachedBoneAtoms;
		OutCurveKeys += CachedCurveKeys;

		// Only use cached root motion if animation has been cached this frame.
		// We don't want a paused animation to send our mesh drifting away.
		if( NodeCachedAtomsTag == SkelComponent->CachedAtomsTag )
		{
			OutRootMotionDelta = CachedRootMotionDelta;
			bOutHasRootMotion = bCachedHasRootMotion;
		}
		else
		{
			OutRootMotionDelta.SetIdentity();
			bOutHasRootMotion = 0;
		}
		return TRUE;
	}
	else
	{
		return FALSE;
	}
#endif
}

UBOOL UAnimNodeSequence::ShouldSaveCachedResults()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	return SkelComponent->bCacheAnimSequenceNodes || Super::ShouldSaveCachedResults();
#else
	return ( !bPlaying || GetGlobalPlayRate() <= KINDA_SMALL_NUMBER 
		|| (SkelComponent->bPauseAnims && !bTickDuringPausedAnims) 
		|| (AnimSeq && AnimSeq->NumFrames < 2) 
		|| Super::ShouldSaveCachedResults() );
#endif
}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
UBOOL UAnimNodeSequence::ShouldKeepCachedResult()
{
	// keep cached result if playing and if pause
	return (!bPlaying ||  GetGlobalPlayRate() <= KINDA_SMALL_NUMBER 
		|| (SkelComponent->bPauseAnims && !bTickDuringPausedAnims)
		|| (AnimSeq && AnimSeq->NumFrames < 2));
}
#endif

void UAnimNodeSequence::GetBoneAtoms(FBoneAtomArray& Atoms, const TArray<BYTE>& DesiredBones, FBoneAtom& RootMotionDelta, INT& bHasRootMotion, FCurveKeyArray& CurveKeys)
{
	START_GETBONEATOM_TIMER

	if( GetCachedResults(Atoms, RootMotionDelta, bHasRootMotion, CurveKeys, DesiredBones.Num()) )
	{
		return;
	}

	GetAnimationPose(AnimSeq, AnimLinkupIndex, Atoms, DesiredBones, RootMotionDelta, bHasRootMotion, CurveKeys);
	SaveCachedResults(Atoms, RootMotionDelta, bHasRootMotion, CurveKeys, DesiredBones.Num());
}

void UAnimNodeSequence::GetAnimationPose(UAnimSequence* InAnimSeq, INT& InAnimLinkupIndex, FBoneAtomArray& Atoms, const TArray<BYTE>& DesiredBones, FBoneAtom& RootMotionDelta, INT& bHasRootMotion, FCurveKeyArray& CurveKeys)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	RootMotionDelta.SetIdentity();
	bHasRootMotion = 0;
	const USkeletalMesh& Mesh = *SkelComponent->SkeletalMesh;

	if (!InAnimSeq || InAnimLinkupIndex == INDEX_NONE)
	{
		FillWithRefPose(Atoms,DesiredBones,Mesh.RefSkeleton);
		return;
	}

	const UAnimSet& AnimSet = *InAnimSeq->GetAnimSet();
	const FAnimSetMeshLinkup& Linkup = AnimSet.LinkupCache(InAnimLinkupIndex);
	const UBOOL bDoingRootMotion = RootBoneOption[0] != RBA_Default || RootBoneOption[1] != RBA_Default ||
		RootBoneOption[2] != RBA_Default || RootRotationOption[0] != RRO_Default ||
		RootRotationOption[1] != RRO_Default || RootRotationOption[2] != RRO_Default;
	const UBOOL bLoopingInterpolation = bLooping && !InAnimSeq->bNoLoopingInterpolation;
	const UBOOL bUseRawData = SkelComponent->bUseRawData;

	for (INT DesiredIndex = 0; DesiredIndex < DesiredBones.Num(); ++DesiredIndex)
	{
		const INT BoneIndex = DesiredBones(DesiredIndex);
		const INT TrackIndex = Linkup.BoneToTrackTable(BoneIndex);
		const FMeshBone& RefBone = Mesh.RefSkeleton(BoneIndex);
		FBoneAtom& Atom = Atoms(BoneIndex);
		if (TrackIndex == INDEX_NONE)
		{
			Atom.SetComponents(RefBone.BonePos.Orientation,RefBone.BonePos.Position);
			continue;
		}

		if (BoneIndex != 0)
		{
			InAnimSeq->GetBoneAtom(Atom,TrackIndex,CurrentTime,bLoopingInterpolation,bUseRawData);
			if (AnimSet.bAnimRotationOnly && !Linkup.BoneUseAnimTranslation(BoneIndex))
			{
				Atom.SetTranslation(RefBone.BonePos.Position);
			}
			FQuat Rotation = Atom.GetRotation();
			Rotation.W = -Rotation.W;
			Atom.SetRotation(Rotation);
		}
		else
		{
			InAnimSeq->GetBoneAtom(Atom,TrackIndex,CurrentTime,bLoopingInterpolation && !bDoingRootMotion,bUseRawData);
			if (bIgnoreRootOffset || InAnimSeq->bIgnoreInitialRootOffset)
			{
				FBoneAtom FirstFrame;
				InAnimSeq->GetBoneAtom(FirstFrame,TrackIndex,0.f,bLoopingInterpolation,bUseRawData);
				Atom.SetTranslation(Atom.GetTranslation() - FirstFrame.GetTranslation());
			}
			if (bDoingRootMotion)
			{
				ExtractRootMotion(InAnimSeq,TrackIndex,Atom,RootMotionDelta,bHasRootMotion);
			}
			if (bZeroRootRotation)
			{
				Atom.SetRotation(FQuat::Identity);
			}
			if (bZeroRootTranslation)
			{
				Atom.SetTranslation(FVector::ZeroVector);
			}
		}

		if (bUseLegRotationHack2 && BoneIndex == 1 && ParentNodes(0)->NodeName == FName(TEXT("Custom_FullBody")))
		{
			Atom.SetTranslation(AdjustForLegRotationSpaceHack.TransformFVector(Atom.GetTranslation()));
		}
	}
#else
	SCOPE_CYCLE_COUNTER(STAT_GetAnimationPose);

	check(SkelComponent);
	check(SkelComponent->SkeletalMesh);

	// Set root motion delta to identity, so it's always initialized, even when not extracted.
	RootMotionDelta.SetIdentity();
	bHasRootMotion	= 0;

	if( !InAnimSeq || InAnimLinkupIndex == INDEX_NONE )
	{
#if 0
		debugf(TEXT("UAnimNodeSequence::GetAnimationPose - %s - No animation data!"), *GetFName());
#endif
		FillWithRefPose(Atoms, DesiredBones, SkelComponent->SkeletalMesh->RefSkeleton);
		return;
	}

	// Get the reference skeleton
	TArray<FMeshBone>& RefSkel = SkelComponent->SkeletalMesh->RefSkeleton;
	const INT NumBones = RefSkel.Num();
	check(NumBones == Atoms.Num());

	UAnimSet* AnimSet = InAnimSeq->GetAnimSet();
	check(InAnimLinkupIndex < AnimSet->LinkupCache.Num());

	FAnimSetMeshLinkup* AnimLinkup = &AnimSet->LinkupCache(InAnimLinkupIndex);

	// @remove me, trying to figure out why this is failing
	if( AnimLinkup->BoneToTrackTable.Num() != NumBones )
	{
		debugf(TEXT("AnimLinkup->BoneToTrackTable.Num() != NumBones, BoneToTrackTable.Num(): %d, NumBones: %d, AnimName: %s, Owner: %s, Mesh: %s"), AnimLinkup->BoneToTrackTable.Num(), NumBones, *InAnimSeq->SequenceName.ToString(), *SkelComponent->GetOwner()->GetName(), *SkelComponent->SkeletalMesh->GetName());
	}
	check(AnimLinkup->BoneToTrackTable.Num() == NumBones);

	// bAnimRotationOnly settings.
	const UBOOL bAnimRotationOnly = (SkelComponent->AnimRotationOnly == EARO_AnimSet) ? AnimSet->bAnimRotationOnly : (SkelComponent->AnimRotationOnly == EARO_ForceEnabled ? TRUE : FALSE); 
	
	// Are we doing root motion for this node?
	const UBOOL bDoRootTranslation	= (RootBoneOption[0] != RBA_Default) || (RootBoneOption[1] != RBA_Default) || (RootBoneOption[2] != RBA_Default);
	const UBOOL bDoRootRotation		= (RootRotationOption[0] != RRO_Default) || (RootRotationOption[1] != RRO_Default) || (RootRotationOption[2] != RRO_Default);
	const UBOOL	bDoingRootMotion	= bDoRootTranslation || bDoRootRotation;

	// Is the skeletal mesh component requesting that raw animation data be used?
	UBOOL bUseRawData = SkelComponent->bUseRawData;
#if WITH_EDITORONLY_DATA
	bUseRawData |= GIsEditor && (AnimSet->bAnimRotationOnly != InAnimSeq->bWasCompressedWithoutTranslations);
#endif // WITH_EDITORONLY_DATA

	// Handle Last Frame to First Frame interpolation when looping.
	// It is however disabled for the Root Bone.
	// And the 'bNoLoopingInterpolation' flag on the animation can also disable that behavior.
	const UBOOL bLoopingInterpolation = bLooping && !InAnimSeq->bNoLoopingInterpolation;

	// Never process bone indices higher than our static array size to avoid crashes for malformed assets
	const INT DesiredBoneCount = Min( MAX_BONES, DesiredBones.Num() );

#if (USE_ANIMATION_CODEC_BATCH_SOLVER)
	if (!bUseRawData && DesiredBones.Num()>0 && InAnimSeq->CompressedTrackOffsets.Num() > 0)
	{
		// Note: These are static to avoid allocation. This makes it non-threadsafe.
		static BoneTrackArray RotationPairs;
		static BoneTrackArray TranslationPairs;
		check( IsInGameThread() );

		// build a list of desired bones
		RotationPairs.Empty();
		TranslationPairs.Empty();

		UBOOL NonRootEncountered = FALSE;
		for( INT DesiredIndex=0; DesiredIndex < DesiredBoneCount; DesiredIndex++ )
		{
			// Find which track in the sequence we look in for this bones data
			const INT BoneIndex = DesiredBones(DesiredIndex);
			checkSlow( BoneIndex < MAX_BONES );

			const INT	TrackIndex = AnimLinkup->BoneToTrackTable(BoneIndex);

			if( TrackIndex == INDEX_NONE )
			{
				// use the default rotation and translation for this bone
				if( InAnimSeq->bIsAdditive )
				{
					Atoms(BoneIndex).SetIdentity();
				}
				else
				{
					Atoms(BoneIndex).SetComponents(RefSkel(BoneIndex).BonePos.Orientation, RefSkel(BoneIndex).BonePos.Position);
				}
			}
			else if (BoneIndex > 0)
			{
				NonRootEncountered = TRUE;
				RotationPairs.AddItem(BoneTrackPair(BoneIndex, TrackIndex));

				// If doing 'rotation only' case, use ref pose for all non-root bones that are not in the BoneUseAnimTranslation array.
				if(	!InAnimSeq->bIsAdditive && ((bAnimRotationOnly && !AnimSet->BoneUseAnimTranslation(TrackIndex)) || AnimSet->ForceUseMeshTranslation(TrackIndex)) )
				{
					// use the default translation for this bone
					Atoms(BoneIndex).SetComponents(FQuat::Identity, RefSkel(BoneIndex).BonePos.Position);  //@TODO: mnoland - Altered behavior to avoid relying on uninitialized memory
				}
				else
				{
					Atoms(BoneIndex).SetIdentity(); //@TODO: mnoland - Altered behavior to avoid relying on uninitialized memory
					TranslationPairs.AddItem(BoneTrackPair(BoneIndex, TrackIndex));
				}
			}
			else
			{
				// Otherwise read it from the sequence.
				FBoneAtom& RootAtom = Atoms(0);

				AnimationFormat_GetBoneAtom(	
					RootAtom,
					*InAnimSeq,
					TrackIndex,
					CurrentTime,
					bLoopingInterpolation && !bDoingRootMotion);

				InAnimSeq->GetCurveData(CurrentTime, bLooping, CurveKeys);

#if WITH_EDITORONLY_DATA
#if !FINAL_RELEASE
				if ( GIsEditor )
				{
					LastUpdatedAnimMorphKeys = CurveKeys;
				}
#endif
#endif // WITH_EDITORONLY_DATA
				// If doing root motion for this animation, extract it!
				if( bDoingRootMotion )
				{
					ExtractRootMotion(InAnimSeq, TrackIndex, RootAtom, RootMotionDelta, bHasRootMotion);
				}

				// If desired, zero out Root Bone rotation.
				if( bZeroRootRotation )
				{
					RootAtom.SetRotation(FQuat::Identity);
				}

				// If desired, zero out Root Bone translation.
				if( bZeroRootTranslation )
				{
					RootAtom.SetTranslation(FVector::ZeroVector);
				}
			}
		}

		// get the remaining bone atoms
		if (NonRootEncountered)
		{
			AnimationFormat_GetAnimationPose(	
				Atoms, 
				RotationPairs,
				TranslationPairs,
				*InAnimSeq,
				CurrentTime,
				bLoopingInterpolation);
		}
	}
	else
	{
#endif
	// For each desired bone...
	for( INT i=0; i < DesiredBoneCount; i++ )
	{
		const INT BoneIndex = DesiredBones(i);
		checkSlow( BoneIndex < MAX_BONES );

		// Find which track in the sequence we look in for this bones data
		const INT	TrackIndex = AnimLinkup->BoneToTrackTable(BoneIndex);

		// If there is no track for this bone, we just use the reference pose.
		if( TrackIndex == INDEX_NONE )
		{
			if( InAnimSeq->bIsAdditive )
			{
				Atoms(BoneIndex).SetIdentity();
			}
			else
			{
				Atoms(BoneIndex).SetComponents(RefSkel(BoneIndex).BonePos.Orientation, RefSkel(BoneIndex).BonePos.Position);
			}
		}
		else 
		{
			// Non Root Bone
			if( BoneIndex > 0 )
			{
				// Otherwise read it from the sequence.
				InAnimSeq->GetBoneAtom(Atoms(BoneIndex), TrackIndex, CurrentTime, bLoopingInterpolation, bUseRawData);

				// If doing 'rotation only' case, use ref pose for all non-root bones that are not in the BoneUseAnimTranslation array.
				if(	!InAnimSeq->bIsAdditive && ((bAnimRotationOnly && !AnimSet->BoneUseAnimTranslation(TrackIndex)) || AnimSet->ForceUseMeshTranslation(TrackIndex)) )
				{
 					Atoms(BoneIndex).SetTranslation(RefSkel(BoneIndex).BonePos.Position);
				}

				// Apply quaternion fix for ActorX-exported quaternions.
				Atoms(BoneIndex).FlipSignOfRotationW();
			}
			// Root Bone
			else
			{
				// Otherwise read it from the sequence.
				InAnimSeq->GetBoneAtom(Atoms(BoneIndex), TrackIndex, CurrentTime, bLoopingInterpolation && !bDoingRootMotion, bUseRawData, &CurveKeys);

#if WITH_EDITORONLY_DATA
#if !FINAL_RELEASE
				if ( GIsEditor )
				{
					LastUpdatedAnimMorphKeys = CurveKeys;
				}
#endif
#endif // WITH_EDITORONLY_DATA
				// If doing root motion for this animation, extract it!
				if( bDoingRootMotion )
				{
					ExtractRootMotion(InAnimSeq, TrackIndex, Atoms(0), RootMotionDelta, bHasRootMotion);
				}

				// If desired, zero out Root Bone rotation.
				if( bZeroRootRotation )
				{
					Atoms(0).SetRotation(FQuat::Identity);
				}

				// If desired, zero out Root Bone translation.
				if( bZeroRootTranslation )
				{
					Atoms(0).SetTranslation(FVector::ZeroVector);
				}
			}
		}
	}
#if (USE_ANIMATION_CODEC_BATCH_SOLVER)
	}
#endif

	// Check that all bone atoms coming from animation are normalized
#if !FINAL_RELEASE && !CONSOLE
	for( INT i=0; i<DesiredBoneCount; i++ )
	{
		const INT	BoneIndex = DesiredBones(i);
		check( Atoms(BoneIndex).IsRotationNormalized() );
	}
#endif

// In Editor, show additive animation added to its ref pose
// Made into a separate branch, so we don't add a branch test for each bone when we only care about this in the editor.
#if 1 && !CONSOLE
	if( bEditorOnlyAddRefPoseToAdditiveAnimation && InAnimSeq->bIsAdditive )
	{
		for( INT i=0; i<DesiredBoneCount; i++ )
		{
			const INT	BoneIndex = DesiredBones(i);
			// Find which track in the sequence we look in for this bones data
			const INT	TrackIndex = AnimLinkup->BoneToTrackTable(BoneIndex);

			if( TrackIndex == INDEX_NONE )
			{
				Atoms(BoneIndex).SetComponents(RefSkel(BoneIndex).BonePos.Orientation, RefSkel(BoneIndex).BonePos.Position);				
			}
			else
			{
				FBoneAtom	RefBoneAtom;
				InAnimSeq->GetAdditiveBasePoseBoneAtom(RefBoneAtom, TrackIndex, CurrentTime, bLoopingInterpolation);

				// If doing 'rotation only' case, use ref pose for all non-root bones that are not in the BoneUseAnimTranslation array.
				if(	BoneIndex > 0 && ((bAnimRotationOnly && !AnimSet->BoneUseAnimTranslation(TrackIndex)) || AnimSet->ForceUseMeshTranslation(TrackIndex)) )
				{
					Atoms(BoneIndex).AddToTranslation(RefSkel(BoneIndex).BonePos.Position);
				}
				else
				{
					Atoms(BoneIndex).AddToTranslation(RefBoneAtom.GetTranslation());
				}

				// Apply quaternion fix for ActorX-exported quaternions.
				FQuat RefRot = RefBoneAtom.GetRotation();
				if( BoneIndex > 0 )
				{
					RefRot.W *= -1.0f;
				}

				// Add ref pose relative animation to base animation, only if rotation is significant.
				if( Square(Atoms(BoneIndex).GetRotation().W) < 1.f - DELTA * DELTA )
				{
					Atoms(BoneIndex).ConcatenateRotation(RefRot);
					Atoms(BoneIndex).NormalizeRotation();
				}
				else
				{
					Atoms(BoneIndex).SetRotation(RefRot);
				}
			}
		}
	}
#endif

#endif
}

void UAnimNodeSequence::ExtractRootMotionUsingSpecifiedTimespan (UAnimSequence* InAnimSeq, const INT &TrackIndex, FBoneAtom& CurrentFrameAtom, FBoneAtom& DeltaMotionAtom, INT& bHasRootMotion, FLOAT StartTime, FLOAT EndTime) const
{
	// SkeletalMesh has a transformation that is applied between the component and the actor, 
	// instead of being between mesh and component. 
	// So we have to take that into account when doing operations happening in component space (such as per Axis masking/locking).
	const FMatrix MeshToCompTM = FRotationMatrix(SkelComponent->SkeletalMesh->RotOrigin);
	// Inverse transform, from component space to mesh space.
	const FMatrix CompToMeshTM = MeshToCompTM.Inverse();

	// Get the exact translation of the root bone on the first frame of the animation
	FBoneAtom FirstFrameAtom;
	// technically you don't need to get curve keys here, so giving dummy variable 
	InAnimSeq->GetBoneAtom(FirstFrameAtom, TrackIndex, 0.f, FALSE, SkelComponent->bUseRawData);

	// Do we need to extract root motion?
	const UBOOL bExtractRootTranslation	= (RootBoneOption[0] == RBA_Translate) || (RootBoneOption[1] == RBA_Translate) || (RootBoneOption[2] == RBA_Translate);
	const UBOOL bExtractRootRotation	= (RootRotationOption[0] == RRO_Extract) || (RootRotationOption[1] == RRO_Extract) || (RootRotationOption[2] == RRO_Extract);
	const UBOOL	bExtractRootMotion		= bExtractRootTranslation || bExtractRootRotation;

	// Calculate bone motion
	if( bExtractRootMotion )
	{
		// We are extracting root motion, so set the flag to TRUE
		bHasRootMotion	= 1;		

		/** 
		 * If FromTime == ToTime, then we can't give a root delta for this frame.
		 * To avoid delaying it to next frame, because physics may need it right away,
		 * see if we can make up one by simulating forward.
		 */
		if( StartTime == EndTime )
		{
			// Only try to make up movement if animation is allowed to play
			if( bPlaying && InAnimSeq )
			{
				// See how much time would have passed on this frame
				const FLOAT DeltaTime = Rate * InAnimSeq->RateScale * SkelComponent->GlobalAnimRateScale * GWorld->GetDeltaSeconds();

				// If we can push back FromTime, then do so.
				if( StartTime > DeltaTime )
				{
					StartTime -= DeltaTime;
				}
				else
				{
					// otherwise, advance in time, to predict the movement
					EndTime += DeltaTime;

					// See if we passed the end of the animation.
					if( EndTime > InAnimSeq->SequenceLength )
					{
						// If we are looping, wrap over. If not, snap time to end of sequence.
						EndTime = bLooping ? appFmod(EndTime, InAnimSeq->SequenceLength) : InAnimSeq->SequenceLength;
					}
				}
			}
			else
			{
				// If animation is done playing we're not extracting root motion anymore.
				bHasRootMotion = 0;
			}
		}

		// If time has passed, compute root delta movement
		if( StartTime != EndTime )
		{
			UBOOL bReversePlaying = ((Rate * InAnimSeq->RateScale * SkelComponent->GlobalAnimRateScale) < 0.f);

			// Get Root Bone Position of start of movement
			FBoneAtom StartAtom;
			if( StartTime != CurrentTime )
			{
				InAnimSeq->GetBoneAtom(StartAtom, TrackIndex, StartTime, FALSE, SkelComponent->bUseRawData);
			}
			else
			{
				StartAtom = CurrentFrameAtom;
			}

			// Get Root Bone Position of end of movement
			FBoneAtom EndAtom;
			if( EndTime != CurrentTime )
			{
				InAnimSeq->GetBoneAtom(EndAtom, TrackIndex, EndTime, FALSE, SkelComponent->bUseRawData);
			}
			else
			{
				EndAtom = CurrentFrameAtom;
			}

			// Get position on last frame if we extract translation and/or rotation
			// if looping, we need last frame
			FBoneAtom LastFrameAtom;
			if( bLooping && (bExtractRootTranslation || bExtractRootRotation) )
			{
				// Get the exact root position of the root bone on the last frame of the animation
				InAnimSeq->GetBoneAtom(LastFrameAtom, TrackIndex, InAnimSeq->SequenceLength, FALSE, SkelComponent->bUseRawData);
			}

			// We don't support scale
			DeltaMotionAtom.SetScale(0.f);

			// If extracting root translation, filter out any axis
			if( bExtractRootTranslation )
			{
				// Handle case if animation looped
				if( bLooping )
				{
					// if not backward, and start time > end time, looped
					if (!bReversePlaying && StartTime > EndTime)
					{
						// Handle proper translation wrapping. We don't want the mesh to translate back to origin. So split that in 2 moves.
						DeltaMotionAtom.SetTranslation((LastFrameAtom.GetTranslation() - StartAtom.GetTranslation()) + (EndAtom.GetTranslation() - FirstFrameAtom.GetTranslation()));
					}
					// it's backward, and starttime is smaller than end time, looped
					else if (bReversePlaying && StartTime < EndTime)
					{
						// Handle proper translation wrapping. We don't want the mesh to translate back to origin. So split that in 2 moves.
						DeltaMotionAtom.SetTranslation((EndAtom.GetTranslation() - LastFrameAtom.GetTranslation()) + (FirstFrameAtom.GetTranslation() - StartAtom.GetTranslation()));

					}
					else
					{
						// Delta motion of the root bone in mesh space
						DeltaMotionAtom.SetTranslation(EndAtom.GetTranslation() - StartAtom.GetTranslation());
					}
				}
				else
				{
					// Delta motion of the root bone in mesh space
					DeltaMotionAtom.SetTranslation(EndAtom.GetTranslation() - StartAtom.GetTranslation());
				}

				// Only do that if an axis needs to be filtered out.
				if( RootBoneOption[0] != RBA_Translate || RootBoneOption[1] != RBA_Translate || RootBoneOption[2] != RBA_Translate )
				{
					// Convert Delta translation from mesh space to component space
					// We do this for axis filtering
					FVector CompDeltaTranslation = MeshToCompTM.TransformNormal(DeltaMotionAtom.GetTranslation());

					// Filter out any of the X, Y, Z channels in mesh space
					if( RootBoneOption[0] != RBA_Translate )
					{
						CompDeltaTranslation.X = 0.f;
					}
					if( RootBoneOption[1] != RBA_Translate )
					{
						CompDeltaTranslation.Y = 0.f;
					}
					if( RootBoneOption[2] != RBA_Translate )
					{
						CompDeltaTranslation.Z = 0.f;
					}

					// Convert back to mesh space.
					DeltaMotionAtom.SetTranslation(MeshToCompTM.InverseTransformNormal(CompDeltaTranslation));
				}
#if 0
				debugf(TEXT("%3.2f [%s] [%s] Extracted Root Motion Trans: %3.3f, Vect: %s, StartTime: %3.3f, EndTime: %3.3f, Weight : %0.3f"), GWorld->GetTimeSeconds(), *SkelComponent->GetOwner()->GetName(), *AnimSeqName.ToString(), DeltaMotionAtom.GetTranslation().Size(), *DeltaMotionAtom.GetTranslation().ToString(), StartTime, EndTime, NodeTotalWeight);
#endif
			}
			else
			{
				// Otherwise, don't extract any translation
				DeltaMotionAtom.SetTranslation(FVector::ZeroVector);
			}

			// If extracting root translation, filter out any axis
			if( bExtractRootRotation )
			{
				// Delta rotation
				// Handle case if animation looped
				if( bLooping )
				{
					if ( !bReversePlaying && StartTime > EndTime )
					{
						// Handle proper Rotation wrapping. We don't want the mesh to rotate back to origin. So split that in 2 turns.
						DeltaMotionAtom.SetRotation((LastFrameAtom.GetRotation() * (-StartAtom.GetRotation())) * (EndAtom.GetRotation() * (-FirstFrameAtom.GetRotation())));
					}
					// it's backward, and starttime is smaller than end time, looped
					else if (bReversePlaying && StartTime < EndTime)
					{
						// Handle proper Rotation wrapping. We don't want the mesh to rotate back to origin. So split that in 2 turns.
						DeltaMotionAtom.SetRotation((LastFrameAtom.GetRotation() * (-EndAtom.GetRotation())) * (StartAtom.GetRotation() * (-FirstFrameAtom.GetRotation())));
					}
					else
					{
						// Delta motion of the root bone in mesh space
						DeltaMotionAtom.SetRotation(EndAtom.GetRotation() * (-StartAtom.GetRotation()));
					}
				}
				else
				{
					// Delta motion of the root bone in mesh space
					DeltaMotionAtom.SetRotation(EndAtom.GetRotation() * (-StartAtom.GetRotation()));
				}
				DeltaMotionAtom.NormalizeRotation();

#if 0 // DEBUG ROOT ROTATION
				debugf(TEXT("%3.2f Root Rotation StartAtom: %s, EndAtom: %s, DeltaMotionAtom: %s"), GWorld->GetTimeSeconds(), 
					*(FQuatRotationTranslationMatrix(StartAtom.GetRotation(), FVector(0.f)).Rotator()).ToString(), 
					*(FQuatRotationTranslationMatrix(EndAtom.GetRotation(), FVector(0.f)).Rotator()).ToString(), 
					*(FQuatRotationTranslationMatrix(DeltaMotionAtom.GetRotation(), FVector(0.f)).Rotator()).ToString());
#endif

				// Only do that if an axis needs to be filtered out.
				if( RootRotationOption[0] != RRO_Extract || RootRotationOption[1] != RRO_Extract || RootRotationOption[2] != RRO_Extract )
				{
					FQuat	MeshToCompQuat(MeshToCompTM);

					// Turn delta rotation from mesh space to component space
					FQuat	CompDeltaQuat = MeshToCompQuat * DeltaMotionAtom.GetRotation() * (-MeshToCompQuat);
					CompDeltaQuat.Normalize();

#if 0 // DEBUG ROOT ROTATION
					debugf(TEXT("%3.2f Mesh To Comp Delta: %s"), GWorld->GetTimeSeconds(), *(FQuatRotationTranslationMatrix(CompDeltaQuat, FVector(0.f)).Rotator()).ToString());
#endif

					// Turn component space delta rotation to FRotator
					// @note going through rotators introduces some errors. See if this can be done using quaterions instead.
					FRotator CompDeltaRot = FQuatRotationTranslationMatrix(CompDeltaQuat, FVector(0.f)).Rotator();

					// Filter out any of the Roll (X), Pitch (Y), Yaw (Z) channels in mesh space
					if( RootRotationOption[0] != RRO_Extract )
					{
						CompDeltaRot.Roll	= 0;
					}
					if( RootRotationOption[1] != RRO_Extract )
					{
						CompDeltaRot.Pitch	= 0;
					}
					if( RootRotationOption[2] != RRO_Extract )
					{
						CompDeltaRot.Yaw	= 0;
					}

					// Turn back filtered component space delta rotator to quaternion
					FQuat CompNewDeltaQuat	= CompDeltaRot.Quaternion();

					// Turn component space delta to mesh space.
					DeltaMotionAtom.SetRotation((-MeshToCompQuat) * CompNewDeltaQuat * MeshToCompQuat);
					DeltaMotionAtom.NormalizeRotation();

#if 0 // DEBUG ROOT ROTATION
					debugf(TEXT("%3.2f Post Comp Filter. CompDelta: %s, MeshDelta: %s"), GWorld->GetTimeSeconds(), 
						*(FQuatRotationTranslationMatrix(CompNewDeltaQuat, FVector(0.f)).Rotator()).ToString(), 
						*(FQuatRotationTranslationMatrix(DeltaMotionAtom.GetRotation(), FVector(0.f)).Rotator()).ToString());
#endif

				}

#if 0 // DEBUG ROOT ROTATION
				FQuat	MeshToCompQuat(MeshToCompTM);

				// Transform mesh space delta rotation to component space.
				FQuat	CompDeltaQuat	= MeshToCompQuat * DeltaMotionAtom.GetRotation() * (-MeshToCompQuat);
				CompDeltaQuat.Normalize();

				debugf(TEXT("%3.2f Extracted Root Rotation: %s"), GWorld->GetTimeSeconds(), *(FQuatRotationTranslationMatrix(CompDeltaQuat, FVector(0.f)).Rotator()).ToString());
#endif

				// Transform delta translation by this delta rotation.
				// This is to compensate the fact that the rotation will rotate the actor, and affect the translation.
				// This assumes that root rotation won't be weighted down the tree, and that Actor will actually use it...
				// Also we don't filter rotation per axis here.. what is done for delta root rotation, should be done here as well.
				if( !DeltaMotionAtom.GetTranslation().IsZero() )
				{
					// Delta rotation since first frame
					// Remove delta we just extracted, because translation is going to be applied with current rotation, not new one.
					FQuat	MeshDeltaRotQuat = (CurrentFrameAtom.GetRotation() * (-FirstFrameAtom.GetRotation())) * (-DeltaMotionAtom.GetRotation());
					MeshDeltaRotQuat.Normalize();

					// Only do that if an axis needs to be filtered out.
					if( RootRotationOption[0] != RRO_Extract || RootRotationOption[1] != RRO_Extract || RootRotationOption[2] != RRO_Extract )
					{
						FQuat	MeshToCompQuat(MeshToCompTM);

						// Turn delta rotation from mesh space to component space
						FQuat	CompDeltaQuat = MeshToCompQuat * MeshDeltaRotQuat * (-MeshToCompQuat);
						CompDeltaQuat.Normalize();

						// Turn component space delta rotation to FRotator
						// @note going through rotators introduces some errors. See if this can be done using quaterions instead.
						FRotator CompDeltaRot = FQuatRotationTranslationMatrix(CompDeltaQuat, FVector(0.f)).Rotator();

						// Filter out any of the Roll (X), Pitch (Y), Yaw (Z) channels in mesh space
						if( RootRotationOption[0] != RRO_Extract )
						{
							CompDeltaRot.Roll	= 0;
						}
						if( RootRotationOption[1] != RRO_Extract )
						{
							CompDeltaRot.Pitch	= 0;
						}
						if( RootRotationOption[2] != RRO_Extract )
						{
							CompDeltaRot.Yaw	= 0;
						}

						// Turn back filtered component space delta rotator to quaternion
						FQuat CompNewDeltaQuat = CompDeltaRot.Quaternion();

						// Turn component space delta to mesh space.
						MeshDeltaRotQuat = (-MeshToCompQuat) * CompNewDeltaQuat * MeshToCompQuat;
						MeshDeltaRotQuat.Normalize();
					}

					FMatrix	MeshDeltaRotTM		= FQuatRotationTranslationMatrix(MeshDeltaRotQuat, FVector(0.f));
					DeltaMotionAtom.SetTranslation(MeshDeltaRotTM.InverseTransformNormal( DeltaMotionAtom.GetTranslation() ));
				}
			}
			else
			{			
				// If we're not extracting rotation, then set to identity
				DeltaMotionAtom.SetRotation(FQuat::Identity);
			}
		}
		else // if( StartTime != EndTime )
		{
			// Root Motion cannot be extracted.
			DeltaMotionAtom.SetIdentity();
		}
	}

	// Apply bone locking, with axis filtering (in component space)
	// Bone is locked to its position on the first frame of animation.
	{
		// Lock full rotation to first frame.
		if( RootRotationOption[0] != RRO_Default && RootRotationOption[1] != RRO_Default && RootRotationOption[2] != RRO_Default)
		{
			CurrentFrameAtom.SetRotation(FirstFrameAtom.GetRotation());
		}
		// Do we need to lock at least one axis of the bone's rotation to the first frame's value?
		else if( RootRotationOption[0] != RRO_Default || RootRotationOption[1] != RRO_Default || RootRotationOption[2] != RRO_Default )
		{
			FQuat	MeshToCompQuat(MeshToCompTM);

			// Find delta between current frame and first frame
			FQuat	CompFirstQuat	= MeshToCompQuat * FirstFrameAtom.GetRotation();
			FQuat	CompCurrentQuat	= MeshToCompQuat * CurrentFrameAtom.GetRotation();
			FQuat	CompDeltaQuat	= CompCurrentQuat * (-CompFirstQuat);
			CompDeltaQuat.Normalize();

			FRotator CompDeltaRot = FQuatRotationTranslationMatrix(CompDeltaQuat, FVector(0.f)).Rotator();

			// Filter out any of the Roll (X), Pitch (Y), Yaw (Z) channels in mesh space
			if( RootRotationOption[0] != RRO_Default )
			{
				CompDeltaRot.Roll	= 0;
			}
			if( RootRotationOption[1] != RRO_Default )
			{
				CompDeltaRot.Pitch	= 0;
			}
			if( RootRotationOption[2] != RRO_Default )
			{
				CompDeltaRot.Yaw	= 0;
			}

			// Use new delta and first frame to find out new current rotation.
			FQuat	CompNewDeltaQuat	= CompDeltaRot.Quaternion();
			FQuat	CompNewCurrentQuat	= CompNewDeltaQuat * CompFirstQuat;
			CompNewCurrentQuat.Normalize();

			CurrentFrameAtom.SetRotation((-MeshToCompQuat) * CompNewCurrentQuat);
			CurrentFrameAtom.NormalizeRotation();
		}

		// Lock full bone translation to first frame
		if( RootBoneOption[0] != RBA_Default && RootBoneOption[1] != RBA_Default && RootBoneOption[2] != RBA_Default )
		{
			CurrentFrameAtom.SetTranslation(FirstFrameAtom.GetTranslation());

#if 0
			debugf(TEXT("%3.2f Lock Root Bone to first frame translation: %s"), GWorld->GetTimeSeconds(), *FirstFrameAtom.GetTranslation().ToString());
#endif
		}
		// Do we need to lock at least one axis of the bone's translation to the first frame's value?
		else if( RootBoneOption[0] != RBA_Default || RootBoneOption[1] != RBA_Default || RootBoneOption[2] != RBA_Default )
		{
			FVector CompCurrentFrameTranslation			= MeshToCompTM.TransformNormal(CurrentFrameAtom.GetTranslation());
			const	FVector	CompFirstFrameTranslation	= MeshToCompTM.TransformNormal(FirstFrameAtom.GetTranslation());

			// Lock back to first frame position any of the X, Y, Z axis
			if( RootBoneOption[0] != RBA_Default  )
			{
				CompCurrentFrameTranslation.X = CompFirstFrameTranslation.X;
			}
			if( RootBoneOption[1] != RBA_Default  )
			{
				CompCurrentFrameTranslation.Y = CompFirstFrameTranslation.Y;
			}
			if( RootBoneOption[2] != RBA_Default  )
			{
				CompCurrentFrameTranslation.Z = CompFirstFrameTranslation.Z;
			}

			// convert back to mesh space
			CurrentFrameAtom.SetTranslation(MeshToCompTM.InverseTransformNormal(CompCurrentFrameTranslation));
		}
	}				
}

void UAnimNode::EnsureParentsPresent(TArray<BYTE>& BoneIndices, USkeletalMesh* SkelMesh)
{
	// Iterate through existing array.
	INT i=0;
	while( i<BoneIndices.Num() )
	{
		const BYTE BoneIndex = BoneIndices(i);

		// For the root bone, just move on.
		if( BoneIndex > 0 )
		{
#if	!FINAL_RELEASE
			// Warn if we're getting bad data.
			// Bones are matched as INT, and a non found bone will be set to INDEX_NONE == -1
			// This will be turned into a 255 BYTE
			// This should never happen, so if it does, something is wrong!
			if( BoneIndex >= SkelMesh->RefSkeleton.Num() )
			{
				debugf(TEXT("UAnimNode::EnsureParentsPresent, BoneIndex >= SkelMesh->RefSkeleton.Num()."));
				i++;
				continue;
			}
#endif
			const BYTE ParentIndex = SkelMesh->RefSkeleton(BoneIndex).ParentIndex;

			// If we do not have this parent in the array, we add it in this location, and leave 'i' where it is.
			if( !BoneIndices.ContainsItem(ParentIndex) )
			{
				BoneIndices.Insert(i);
				BoneIndices(i) = ParentIndex;
			}
			// If parent was in array, just move on.
			else
			{
				i++;
			}
		}
		else
		{
			i++;
		}
	}
}

void UAnimNodeBlendBase::GetMirroredBoneAtoms(FBoneAtomArray& Atoms, INT ChildIndex, const TArray<BYTE>& DesiredBones, FBoneAtom& RootMotionDelta, INT& bHasRootMotion, FCurveKeyArray& CurveKeys)
{
	USkeletalMesh* SkelMesh = SkelComponent->SkeletalMesh;
	check(SkelMesh);

	// If mirroring is enabled, and the mirror info array is initialized correctly.
	if( SkelMesh->SkelMirrorTable.Num() == Atoms.Num() )
	{
		if( Children(ChildIndex).Anim )
		{
			GetChildBoneAtoms(ChildIndex, Atoms, DesiredBones, RootMotionDelta, bHasRootMotion, CurveKeys);
		}
		else
		{
			RootMotionDelta	= FBoneAtom::Identity;
			bHasRootMotion	= 0;
			FillWithRefPose(Atoms, DesiredBones, SkelMesh->RefSkeleton);
		}

#ifdef _DEBUG
		// Check that all bone atoms coming from animation are normalized
		for( INT ChckBoneIdx=0; ChckBoneIdx<DesiredBones.Num(); ChckBoneIdx++ )
		{
			const INT	BoneIndex = DesiredBones(ChckBoneIdx);
			check( Atoms(BoneIndex).IsRotationNormalized() );
		}
#endif
		{
			SCOPE_CYCLE_COUNTER(STAT_MirrorBoneAtoms);


			// We build the mesh-space matrices of the source bones.
			FBoneAtomArray BoneTM;
			BoneTM.Add(SkelMesh->RefSkeleton.Num());

			FBoneAtom* AtomsData = Atoms.GetTypedData();
			FBoneAtom* BoneTMData = BoneTM.GetTypedData();

			for(INT i=0; i<DesiredBones.Num(); i++)
			{	
				INT const BoneIndex = DesiredBones(i);

				if( BoneIndex != 0 )
				{
					const INT ParentIndex = SkelMesh->RefSkeleton(BoneIndex).ParentIndex;
					FBoneAtom::Multiply(BoneTMData + BoneIndex, AtomsData + BoneIndex, BoneTMData + ParentIndex);
				}
				else
				{
					BoneTM(0) =  Atoms(0);
				}
			}

			// Then we do the mirroring.

			// Make array of flags to track which bones have already been mirrored.
			TArray<UBOOL> BoneMirrored;
			BoneMirrored.InsertZeroed(0, Atoms.Num());

			for(INT i=0; i<DesiredBones.Num(); i++)
			{
				INT const BoneIndex = DesiredBones(i);
				if( BoneMirrored(BoneIndex) )
				{
					continue;
				}

				BYTE const BoneFlipAxis = SkelMesh->SkelMirrorTable(BoneIndex).BoneFlipAxis;

				// In Editor AXIS_BLANK can be selected.
				// This will result in no mirroring done for the selected bone.
				if( BoneFlipAxis != 3 )
				{
					// Get 'flip axis' from SkeletalMesh, unless we have specified an override for that bone.
					BYTE const FlipAxis = (BoneFlipAxis != AXIS_None) ? BoneFlipAxis : SkelMesh->SkelMirrorFlipAxis;

					// Mirror the root motion delta
					// @fixme laurent -- add support for root rotation and mirroring
					if( BoneIndex == 0 && bHasRootMotion )
					{
						FQuatRotationTranslationMatrix RootTM(RootMotionDelta.GetRotation(), RootMotionDelta.GetTranslation());
						RootTM.Mirror(SkelMesh->SkelMirrorAxis, FlipAxis);
						RootMotionDelta.SetTranslation(RootTM.GetOrigin());
						RootMotionDelta.SetRotation(RootTM.Rotator().Quaternion());
					}

					INT const SourceIndex = SkelMesh->SkelMirrorTable(BoneIndex).SourceIndex;

					if( BoneIndex == SourceIndex )
					{
						BoneTM(BoneIndex).Mirror(SkelMesh->SkelMirrorAxis, FlipAxis);
						BoneMirrored(BoneIndex) = TRUE;
					}
					else
					{
						// get source flip axis
						BYTE const SourceBoneFlipAxis = SkelMesh->SkelMirrorTable(SourceIndex).BoneFlipAxis;
						BYTE const SourceFlipAxis = (SourceBoneFlipAxis != AXIS_None) ? SourceBoneFlipAxis : SkelMesh->SkelMirrorFlipAxis;

						FBoneAtom BoneTransform0 = BoneTM(BoneIndex);
						FBoneAtom BoneTransform1 = BoneTM(SourceIndex);
						BoneTransform0.Mirror(SkelMesh->SkelMirrorAxis, SourceFlipAxis);
						BoneTransform1.Mirror(SkelMesh->SkelMirrorAxis, FlipAxis);
						BoneTM(BoneIndex)			= BoneTransform1;
						BoneTM(SourceIndex)			= BoneTransform0;
						BoneMirrored(BoneIndex)		= TRUE;
						BoneMirrored(SourceIndex)	= TRUE;
					}
				}
			}

			// Now we need to convert this back into local space transforms.
			for(INT i=0; i<DesiredBones.Num(); i++)
			{
				const INT BoneIndex = DesiredBones(i);

				BYTE const BoneFlipAxis = SkelMesh->SkelMirrorTable(BoneIndex).BoneFlipAxis;
				// In Editor AXIS_BLANK can be selected.
				// This will result in no mirroring done for the selected bone.
				// In that case no need to transform to local space transform, since that hasn't changed.
				if( BoneFlipAxis != 3 )
				{
					if( BoneIndex == 0 )
					{
						Atoms(BoneIndex) = BoneTM(BoneIndex);
					}
					else
					{
						const FBoneAtom ParentTM = BoneTM(SkelMesh->RefSkeleton(BoneIndex).ParentIndex);
						Atoms(BoneIndex) = BoneTM(BoneIndex) * ParentTM.InverseSafe();
					}
					// Normalize rotation quaternion after the mirroring has been done.
					Atoms(BoneIndex).NormalizeRotation();
				}
				// However update world transform, in case a child needs to be updated from world to local.
				else
				{
					if( BoneIndex != 0 )
					{
						INT const ParentIndex = SkelMesh->RefSkeleton(BoneIndex).ParentIndex;

						FBoneAtom::Multiply(BoneTMData + BoneIndex, AtomsData + BoneIndex, BoneTMData + ParentIndex);
					}
					else
					{
						BoneTM(0) = Atoms(0);
					}
				}

#ifdef _DEBUG
				check( Atoms(BoneIndex).IsRotationNormalized() );
#endif
			}
		}
	}
	// Otherwise, just pass right through.
	else
	{
		if( Children(ChildIndex).Anim )
		{
			GetChildBoneAtoms(ChildIndex, Atoms, DesiredBones, RootMotionDelta, bHasRootMotion, CurveKeys);
		}
		else
		{
			RootMotionDelta	= FBoneAtom::Identity;
			bHasRootMotion	= 0;
			FillWithRefPose(Atoms, DesiredBones, SkelComponent->SkeletalMesh->RefSkeleton);
		}
	}
}
