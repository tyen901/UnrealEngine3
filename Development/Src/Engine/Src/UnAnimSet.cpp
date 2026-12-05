/*=============================================================================
	UnAnimSet.cpp: Animation set lookup and skeletal pose linkups.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"

IMPLEMENT_CLASS(UAnimSet)
extern UBOOL GShouldTraceAnimationUsage;

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
namespace UE3::RetailEngine
{
UClass* StaticClassAnimSet()
{
	return UAnimSet::StaticClass();
}
}

static_assert(sizeof(FAnimSetMeshLinkup) == 0x28);
static_assert(offsetof(FAnimSetMeshLinkup, BoneToTrackTable) == 0x10);
static_assert(offsetof(FAnimSetMeshLinkup, BoneUseAnimTranslation) == 0x1c);
static_assert(sizeof(UAnimSet) == 0x78);
static_assert(offsetof(UAnimSet, TrackBoneNames) == 0x40);
static_assert(offsetof(UAnimSet, Sequences) == 0x4c);
static_assert(offsetof(UAnimSet, LinkupCache) == 0x58);
static_assert(offsetof(UAnimSet, UseTranslationBoneNames) == 0x64);
#endif

void FAnimSetMeshLinkup::BuildLinkup(USkeletalMesh* InSkelMesh, UAnimSet* InAnimSet)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	const INT NumBones = InSkelMesh->RefSkeleton.Num();
	BoneToTrackTable.Empty(NumBones);
	BoneToTrackTable.AddZeroed(NumBones);
	BoneUseAnimTranslation.Empty(NumBones);
	BoneUseAnimTranslation.AddZeroed(NumBones);

	for (INT Index = 0; Index < NumBones; ++Index)
	{
		const FName BoneName = InSkelMesh->RefSkeleton(Index).Name;
		BoneToTrackTable(Index) = InAnimSet->FindTrackWithName(BoneName);
		BoneUseAnimTranslation(Index) = InAnimSet->UseTranslationBoneNames.ContainsItem(BoneName) != 0;
	}
	SkelMeshLinkupGUID = InSkelMesh->SkelMeshGUID;
#else
	INT const NumBones = InSkelMesh->RefSkeleton.Num();

	// Bone to Track mapping.
	BoneToTrackTable.Empty(NumBones);
	BoneToTrackTable.Add(NumBones);

	// For each bone in skeletal mesh, find which track to pull from in the AnimSet.
	for(INT i=0; i<NumBones; i++)
	{
		FName const BoneName = InSkelMesh->RefSkeleton(i).Name;

		// FindTrackWithName will return INDEX_NONE if no track exists.
		BoneToTrackTable(i) = InAnimSet->FindTrackWithName(BoneName);
	}

	// Check here if we've properly cached those arrays.
	if( InAnimSet->BoneUseAnimTranslation.Num() != InAnimSet->TrackBoneNames.Num() )
	{
		INT const NumTracks = InAnimSet->TrackBoneNames.Num();

		InAnimSet->BoneUseAnimTranslation.Empty(NumTracks);
		InAnimSet->BoneUseAnimTranslation.Add(NumTracks);

		InAnimSet->ForceUseMeshTranslation.Empty(NumTracks);
		InAnimSet->ForceUseMeshTranslation.Add(NumTracks);

		for(INT TrackIndex = 0; TrackIndex<NumTracks; TrackIndex++)
		{
			FName const TrackBoneName = InAnimSet->TrackBoneNames(TrackIndex);

			// Cache whether to use the translation from this bone or from ref pose.
			InAnimSet->BoneUseAnimTranslation(TrackIndex) = InAnimSet->UseTranslationBoneNames.ContainsItem(TrackBoneName);
			InAnimSet->ForceUseMeshTranslation(TrackIndex) = InAnimSet->ForceMeshTranslationBoneNames.ContainsItem(TrackBoneName);
		}
	}

#if !FINAL_RELEASE
	TArray<UBOOL> TrackUsed;
	TrackUsed.AddZeroed(InAnimSet->TrackBoneNames.Num());
	const INT AnimLinkupIndex = InAnimSet->GetMeshLinkupIndex( InSkelMesh );
	const FAnimSetMeshLinkup& AnimLinkup = InAnimSet->LinkupCache( AnimLinkupIndex );
	for(INT BoneIndex=0; BoneIndex<NumBones; BoneIndex++)
	{
		const INT TrackIndex = AnimLinkup.BoneToTrackTable(BoneIndex);

		if( TrackIndex == INDEX_NONE )
		{
			continue;
		}

		if( TrackUsed(TrackIndex) )
		{
			warnf(TEXT("%s has multiple bones sharing the same track index!!!"), *InAnimSet->GetFullName());	
			for(INT DupeBoneIndex=0; DupeBoneIndex<NumBones; DupeBoneIndex++)
			{
				const INT DupeTrackIndex = AnimLinkup.BoneToTrackTable(DupeBoneIndex);
				if( DupeTrackIndex == TrackIndex )
				{
					warnf(TEXT(" BoneIndex: %i, BoneName: %s, TrackIndex: %i, TrackBoneName: %s"), DupeBoneIndex, *InSkelMesh->RefSkeleton(DupeBoneIndex).Name.ToString(), DupeTrackIndex, *InAnimSet->TrackBoneNames(DupeTrackIndex).ToString());	
				}
			}
		}

		TrackUsed(TrackIndex) = TRUE;
	}
#endif
#endif
}

void UAnimSet::PreSave()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	Super::PreSave();
#else
	// Will need to check if bad outer still happens or not
	// We could not repro this, but now we're going to monitor to see if this happens.
	for (INT J=0; J<Sequences.Num(); ++J)
	{
		UAnimSequence * AnimSeq = Sequences(J);
		AnimSeq->FixUpBadAnimNotifiers();
	}

	Super::PreSave();
#endif
}

void UAnimSet::PostLoad()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	Super::PostLoad();
	if (GetOutermost()->ContainsMap() && HasAnyFlags(RF_Standalone))
	{
		ClearFlags(RF_Standalone);
		for (INT Index = 0; Index < Sequences.Num(); ++Index)
		{
			UAnimSequence* const Sequence = Sequences(Index);
			if (Sequence)
			{
				Sequence->ClearFlags(RF_Standalone);
			}
		}
	}
#else
	Super::PostLoad();

	// Populate sequence cache.
	for( INT i=0; i<Sequences.Num(); i++ )
	{
		UAnimSequence* AnimSequence = Sequences(i);
		if( AnimSequence )
		{
			SequenceCache.Set( AnimSequence->SequenceName, i ); 
		}
	}
	
	// Make sure that AnimSets (and sequences) within level packages are not marked as standalone.
	if(GetOutermost()->ContainsMap() && HasAnyFlags(RF_Standalone))
	{
		ClearFlags(RF_Standalone);

		for(INT i=0; i<Sequences.Num(); i++)
		{
			UAnimSequence* Seq = Sequences(i);
			if(Seq)
			{
				Seq->ClearFlags(RF_Standalone);
			}
		}
	}

	// If we're tracing animation usage, start
	if ( GShouldTraceAnimationUsage )
	{
		TraceAnimationUsage();
	}
#endif
}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void UAnimSet::BeginDestroy()
{
	if ( GShouldTraceAnimationUsage )
	{
		RecordAnimationUsage();
	}

	Super::BeginDestroy();
}
#endif

UAnimSequence* UAnimSet::FindAnimSequence(FName SequenceName)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (SequenceName != NAME_None)
	{
		for (INT Index = 0; Index < Sequences.Num(); ++Index)
		{
			UAnimSequence* const Sequence = Sequences(Index);
			if (Sequence->SequenceName == SequenceName)
			{
				return Sequence;
			}
		}
	}
	return NULL;
#else
	UAnimSequence* AnimSequence = NULL;

	if( SequenceName != NAME_None )
	{
		const INT* IndexPtr = SequenceCache.Find( SequenceName );
		if( IndexPtr )
		{
			// Check for mismatch and clear entire cache if that happens.
			AnimSequence = Sequences(Min(*IndexPtr,Sequences.Num()-1));
			if( AnimSequence->SequenceName != SequenceName )
			{
				check(GIsEditor);
				AnimSequence = NULL;
				SequenceCache.Empty();
			}
		}		
		// Modifications in the editor might have invalidated the cache or there are new entries.
		if( GIsEditor && AnimSequence == NULL )
		{
			for(INT i=0; i<Sequences.Num(); i++)
			{
				if( Sequences(i)->SequenceName == SequenceName )
				{				
					AnimSequence = Sequences(i);
					// Populate cache on demand with new entries.
					SequenceCache.Set( SequenceName, i );
					break;
				}
			}
		}
	}

	return AnimSequence;
#endif
}

INT UAnimSet::GetMeshLinkupIndex(USkeletalMesh* InSkelMesh)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	for (INT Index = 0; Index < LinkupCache.Num(); ++Index)
	{
		if (LinkupCache(Index).SkelMeshLinkupGUID == InSkelMesh->SkelMeshGUID)
		{
			return Index;
		}
	}

	const INT Index = LinkupCache.AddZeroed();
	LinkupCache(Index).BuildLinkup(InSkelMesh,this);
	return Index;
#else
	// First, see if we have a cached link-up between this animation and the given skeletal mesh.
	check(InSkelMesh);

	// Get SkeletalMesh path name
	FName SkelMeshName = FName( *InSkelMesh->GetPathName() );

	// See if we have already cached this Skeletal Mesh.
	const INT* IndexPtr = SkelMesh2LinkupCache.Find( SkelMeshName );

	// If not found, create a new entry
	if( IndexPtr == NULL )
	{
		// No linkup found - so create one here and add to cache.
		const INT NewLinkupIndex = LinkupCache.AddZeroed();

		// Add it to our cache
		SkelMesh2LinkupCache.Set( SkelMeshName, NewLinkupIndex );
		
		// Fill it up
		FAnimSetMeshLinkup* NewLinkup = &LinkupCache(NewLinkupIndex);
		NewLinkup->BuildLinkup(InSkelMesh, this);

		return NewLinkupIndex;
	}

	return (*IndexPtr);
#endif
}

INT UAnimSet::GetResourceSize()
{
	if (GExclusiveResourceSizeMode)
	{
		// This object only references others, it doesn't have any real resource bytes
		return 0;
	}
	else
	{
		FArchiveCountMem CountBytesSize( this );
		INT ResourceSize = CountBytesSize.GetNum();
		for( INT i=0; i<Sequences.Num(); i++ )
		{
			UAnimSequence* AnimSeq = Sequences(i);
			if( AnimSeq )
			{
				ResourceSize += AnimSeq->GetResourceSize();
			}			
		}
		return ResourceSize;
	}
}

#if UE3_RETAIL_NATIVE_LOOKUP
UBOOL UAnimSet::CanPlayOnSkeletalMesh(USkeletalMesh* SkelMesh) const
{
	if (!SkelMesh)
	{
		return FALSE;
	}

	UBOOL bAllTracksMatch = TRUE;
	INT MatchingBones = 0;
	TArray<BYTE> MappedBones;
	MappedBones.AddZeroed(SkelMesh->RefSkeleton.Num());
	for (INT Index = 0; Index < TrackBoneNames.Num(); ++Index)
	{
		const INT BoneIndex = SkelMesh->MatchRefBone(TrackBoneNames(Index));
		if (BoneIndex == INDEX_NONE)
		{
			bAllTracksMatch = FALSE;
		}
		else if (!MappedBones(BoneIndex))
		{
			MappedBones(BoneIndex) = TRUE;
			++MatchingBones;
		}
	}

	return bAllTracksMatch || MatchingBones == SkelMesh->RefSkeleton.Num();
}

void UAnimSet::ClearAllAnimSetLinkupCaches()
{
	TArray<UAnimSet*> AnimSets;
	TArray<USkeletalMeshComponent*> SkelComponents;
	for (TObjectIterator<UObject> It; It; ++It)
	{
		UObject* Object = *It;
		if (Object->IsPendingKill() || Object->IsTemplate())
		{
			continue;
		}
		if (UAnimSet* AnimSet = Cast<UAnimSet>(Object))
		{
			AnimSets.AddItem(AnimSet);
		}
		if (USkeletalMeshComponent* SkelComponent = Cast<USkeletalMeshComponent>(Object))
		{
			SkelComponents.AddItem(SkelComponent);
		}
	}

	for (INT Index = 0; Index < AnimSets.Num(); ++Index)
	{
		AnimSets(Index)->LinkupCache.Empty();
	}
	for (INT Index = 0; Index < SkelComponents.Num(); ++Index)
	{
		SkelComponents(Index)->UpdateAnimations();
	}
}
#endif

UAnimSet* UAnimSequence::GetAnimSet() const
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	return static_cast<UAnimSet*>(GetOuter());
#else
	return CastChecked<UAnimSet>( GetOuter() );
#endif
}
