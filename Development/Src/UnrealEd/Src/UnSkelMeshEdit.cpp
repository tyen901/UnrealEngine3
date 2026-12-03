/*=============================================================================
	UnSkelMeshEdit.cpp: Unreal editor skeletal mesh/anim support
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "UnrealEd.h"
#include "EngineAnimClasses.h"
#include "SkelImport.h"
#include "AnimationUtils.h"
#include "DlgCheckBoxList.h"



#if WITH_FBX
#include "UnFbxSkeletalAnimation.h"
#include "UnFbxSkeletalSource.h"
#include "UnFbxAnimationTracks.h"
#include "UnFbxStaticImport.h"
#endif // WITH_FBX

IMPLEMENT_COMPARE_CONSTREF( INT, UnSkelMeshEdit, { return (A - B); } )

static UBOOL GetTrackMapAndExtend(UAnimSet* AnimSet, TArray<FName> &RawBoneNames, USkeletalMesh* FillInMesh, TArray<INT> &TrackMap, UBOOL &bAnimSetTrackChanged, TArray<UAnimSequence*> &SequencesRequiringRecompression, UBOOL bSilence)
{
	// Calculate track mapping from target tracks in AnimSet to the source among those we are loading.
	INT NumTracks = RawBoneNames.Num();
	INT bSkipSkeletonConsitencyPatching=-1;	
	if(AnimSet->TrackBoneNames.Num() == 0)
	{
		AnimSet->TrackBoneNames.Add( NumTracks );
		TrackMap.Add( NumTracks );

		for(INT IncomingTrackIndex=0; IncomingTrackIndex<NumTracks; IncomingTrackIndex++)
		{
			// If an empty AnimSet, we create the AnimSet track name table from this PSA file.
			AnimSet->TrackBoneNames(IncomingTrackIndex) = RawBoneNames(IncomingTrackIndex);
			TrackMap(IncomingTrackIndex) = IncomingTrackIndex;
		}
	}
	else
	{
		// Otherwise, ensure right track goes to right place.
		// If we are missing a track, we give a warning and refuse to import into this set.

		TrackMap.Add( AnimSet->TrackBoneNames.Num() );

		// For each track in the AnimSet, find its index in the imported data
		for(INT AnimSetBoneIndex=0; AnimSetBoneIndex<AnimSet->TrackBoneNames.Num(); AnimSetBoneIndex++)
		{
			FName TrackName = AnimSet->TrackBoneNames(AnimSetBoneIndex);

			TrackMap(AnimSetBoneIndex) = INDEX_NONE;

			for(INT IncomingTrackIndex=0; IncomingTrackIndex<NumTracks; IncomingTrackIndex++)
			{
				FName TestName = RawBoneNames(IncomingTrackIndex);
				if(TestName == TrackName)
				{	
					if( TrackMap(AnimSetBoneIndex) != INDEX_NONE )
					{
						debugf( TEXT(" DUPLICATE TRACK IN INCOMING DATA: %s"), *TrackName.ToString() );
					}
					TrackMap(AnimSetBoneIndex) = IncomingTrackIndex;
				}
			}
			if (bSkipSkeletonConsitencyPatching == 0)
			{
				continue;
			}
			// If we failed to find a track we need in the imported data - see if we want to patch it using the skeletal mesh ref pose.
			if(TrackMap(AnimSetBoneIndex) == INDEX_NONE)
			{
				// we need to skip patching of animset with whan we want only to import by existing tracks
				if (bSkipSkeletonConsitencyPatching == -1)
				{
					if ( appMsgf(AMT_YesNo, *LocalizeUnrealEd(TEXT("Error_Skip_AnimsetPatching"))) )
					{
						debugf( TEXT("Patching of animset skipped!") );
						bSkipSkeletonConsitencyPatching =0;
						continue;
					}
					else
					{
						bSkipSkeletonConsitencyPatching =1;
					}					
				}
				UBOOL bDoPatching = appMsgExf(AMT_YesNo, TRUE, bSilence, LocalizeSecure(LocalizeUnrealEd("Error_CouldNotFindTrack"), *TrackName.ToString()));
				
				if( bDoPatching )
				{
					// Check the selected skel mesh has a bone called that. If we can't find it - fail.
					INT PatchBoneIndex = FillInMesh->MatchRefBone(TrackName);
					if(PatchBoneIndex == INDEX_NONE)
					{
						appMsgExf(AMT_OK, TRUE, bSilence, LocalizeSecure(LocalizeUnrealEd("Error_CouldNotFindPatchBone"), *TrackName.ToString()));
						return FALSE;
					}
				}
				else
				{
					return FALSE;
				}
			}
		}
	}
	// we need to skip patching of animset with whan we want only to import by existing tracks
	if (bSkipSkeletonConsitencyPatching == 0)
	{
		return TRUE;
	}

	// Now we see if there are any tracks in the incoming data which do not have a use in the AnimSet. 
	// These will be thrown away unless we extend the AnimSet name table.
	TArray<FName> AnimSetMissingNames;
	for(INT IncomingTrackIndex=0; IncomingTrackIndex<NumTracks; IncomingTrackIndex++)
	{
		if(!TrackMap.ContainsItem(IncomingTrackIndex))
		{
			if (bSkipSkeletonConsitencyPatching == 0)
			{
				continue;
			}
			FName IncomingTrackName = RawBoneNames(IncomingTrackIndex);
			// we need to skip patching of animset with whan we want only to import by existing tracks
			if (bSkipSkeletonConsitencyPatching == -1)
			{
				if ( appMsgf(AMT_YesNo, *LocalizeUnrealEd(TEXT("Error_Skip_AnimsetPatching"))) )
				{
					debugf( TEXT("Patching of animset skipped!") );
					bSkipSkeletonConsitencyPatching =0;
					continue;
				}
				else
				{
					bSkipSkeletonConsitencyPatching =1;
				}					
			}
			UBOOL bDoExtension = appMsgExf(AMT_YesNo, FALSE, bSilence, LocalizeSecure(LocalizeUnrealEd("Error_ExtraInfoInAnimFile"), *IncomingTrackName.ToString()));
			if(bDoExtension)
			{
				INT PatchBoneIndex = FillInMesh->MatchRefBone(IncomingTrackName);

				// If we can't find the extra track in the SkelMesh to create an animation from, warn and fail.
				if(PatchBoneIndex == INDEX_NONE)
				{
					appMsgExf(AMT_OK, TRUE, bSilence, LocalizeSecure(LocalizeUnrealEd("Error_CouldNotFindPatchBone"), *IncomingTrackName.ToString()));
					return FALSE;
				}
				// If we could, add to all animations in the AnimSet, and add to track table.
				else
				{
					AnimSet->TrackBoneNames.AddItem(IncomingTrackName);
					bAnimSetTrackChanged = TRUE;

					// Iterate over all existing sequences in this set and add an extra track to the end.
					for(INT SetAnimIndex=0; SetAnimIndex<AnimSet->Sequences.Num(); SetAnimIndex++)
					{
						UAnimSequence* ExtendSeq = AnimSet->Sequences(SetAnimIndex);

						// Remove any compression on the sequence so that it will be recomputed with the new track.
						if ( ExtendSeq->CompressedTrackOffsets.Num() > 0 )
						{
							ExtendSeq->CompressedTrackOffsets.Empty();
							// Mark the sequence as requiring recompression.
							SequencesRequiringRecompression.AddUniqueItem( ExtendSeq );
						}

						// Add an extra track to the end, based on the ref skeleton.
						ExtendSeq->RawAnimationData.AddZeroed();
						FRawAnimSequenceTrack& RawTrack = ExtendSeq->RawAnimationData( ExtendSeq->RawAnimationData.Num()-1 );

						// Create 1-frame animation from the reference pose of the skeletal mesh.
						// This is basically what the compression does, so should be fine.
						if( ExtendSeq->bIsAdditive )
						{
							RawTrack.PosKeys.AddItem(FVector(0.f));

							FQuat RefOrientation = FQuat::Identity;
							// To emulate ActorX-exported animation quat-flipping, we do it here.
							if( PatchBoneIndex > 0 )
							{
								RefOrientation.W *= -1.f;
							}
							RawTrack.RotKeys.AddItem(RefOrientation);

							// Extend AdditiveBasePose
							const FMeshBone& RefSkelBone = FillInMesh->RefSkeleton(PatchBoneIndex);

							FBoneAtom RefBoneAtom(
								RefSkelBone.BonePos.Orientation,
								RefSkelBone.BonePos.Position);
							if( PatchBoneIndex > 0)
							{
								RefBoneAtom.FlipSignOfRotationW(); // As above - flip if necessary
							}

							// Save off RefPose into destination AnimSequence
							ExtendSeq->AdditiveBasePose.AddZeroed();
							FRawAnimSequenceTrack& BasePoseTrack = ExtendSeq->AdditiveBasePose( ExtendSeq->AdditiveBasePose.Num()-1 );
							BasePoseTrack.PosKeys.AddItem(RefBoneAtom.GetTranslation());
							BasePoseTrack.RotKeys.AddItem(RefBoneAtom.GetRotation());
						}
						else
						{
							const FVector RefPosition = FillInMesh->RefSkeleton(PatchBoneIndex).BonePos.Position;
							RawTrack.PosKeys.AddItem(RefPosition);

							FQuat RefOrientation = FillInMesh->RefSkeleton(PatchBoneIndex).BonePos.Orientation;
							// To emulate ActorX-exported animation quat-flipping, we do it here.
							if( PatchBoneIndex > 0 )
							{
								RefOrientation.W *= -1.f;
							}
							RawTrack.RotKeys.AddItem(RefOrientation);
						}
					}

					// So now the new incoming track 'IncomingTrackIndex' maps to the last track in the AnimSet.
					TrackMap.AddItem(IncomingTrackIndex);
				}
			}
		}
	}
	
	return TRUE;
}

static void PostProcessSequence(UAnimSequence* DestSeq, TArray<AdditiveAnimRebuildInfo> &AdditiveAnimRebuildList, UBOOL bSilence = FALSE)
{
	// Lossless compression for Raw data
	UBOOL bMarkDirty = DestSeq->CompressRawAnimData();

	// Apply compression
	FAnimationUtils::CompressAnimSequence(DestSeq, NULL, FALSE, FALSE);

	DestSeq->MarkPackageDirty(bMarkDirty);

	// Rebuild additive animations if necessary
	if( AdditiveAnimRebuildList.Num() > 0 )
	{
		// Show dialog to select which animations should be rebuilt.
		WxGenericDlgCheckBoxList<INT> dlg;
		for ( INT I=0; I<AdditiveAnimRebuildList.Num(); ++I )
		{
			dlg.AddCheck(I, AdditiveAnimRebuildList(I).AdditivePose->SequenceName.ToString(), TRUE);
		}

		// Show and confirm
		FIntPoint WindowSize(300, 500);
		INT Result = wxID_OK;
		
		if (!bSilence)
		{
			Result = dlg.ShowDialog( TEXT("Rebuilt Additive Animations"), TEXT("Automatically Rebuild Additive Animations"), WindowSize, TEXT("AutoRebuildAdditiveAnimations"));
		}

		if( Result == wxID_OK )
		{
			// Delete elements that were unchecked
			TArray<INT> KeysToDelete;
			dlg.GetResults(KeysToDelete, FALSE);
			if( KeysToDelete.Num() > 0 )
			{
				// Make sure indices are sorted in increasing order.
				Sort<USE_COMPARE_CONSTREF(INT, UnSkelMeshEdit)>(&KeysToDelete(0), KeysToDelete.Num());

				// Go through all sequence
				for(INT KeyIndex=KeysToDelete.Num()-1; KeyIndex>=0; KeyIndex--)
				{
					AdditiveAnimRebuildList.Remove( KeysToDelete(KeyIndex), 1 );
				}
			}
			FAnimationUtils::RebuildAdditiveAnimations(AdditiveAnimRebuildList);
		}
	}
}

static void FlushLinkupCache(UAnimSet* AnimSet, TArray<UAnimSequence*> &SequencesRequiringRecompression)
{
	AnimSet->LinkupCache.Empty();
	AnimSet->SkelMesh2LinkupCache.Empty();

	// We need to re-init any skeletal mesh components now, because they might still have references to linkups in this set.
	for(TObjectIterator<USkeletalMeshComponent> It;It;++It)
	{
		USkeletalMeshComponent* SkelComp = *It;
		if(!SkelComp->IsPendingKill() && !SkelComp->IsTemplate())
		{
			SkelComp->InitAnimTree();
		}
	}

	// Recompress any sequences that need it.
	for( INT SequenceIndex = 0 ; SequenceIndex < SequencesRequiringRecompression.Num() ; ++SequenceIndex )
	{
		UAnimSequence* AnimSeq = SequencesRequiringRecompression( SequenceIndex );
		FAnimationUtils::CompressAnimSequence(AnimSeq, NULL, FALSE, FALSE);
	}
}

/**
 * Performs any updates and recalculations on notifiers attached to an animset.  This is useful to recalculate data
 * (such as AnimTrail info) in the event that an animation or mesh has been reimported.
 */
void UEditorEngine::UpdateAnimSetNotifiers(UAnimSet* AnimSet, UAnimNodeSequence* NodeSequence)
{
	if (AnimSet == NULL || NodeSequence == NULL)
	{
		return;
	}

	//Save off some the current setting in case we need to manipulate the sequence
	FName SavedAnimSeqName = NodeSequence->AnimSeqName;
	FLOAT SavedAnimPos = NodeSequence->CurrentTime;
	UBOOL bRestoreSeq = FALSE;

	//run through the animation sequences to update the notifiers
	INT NumSeqs = AnimSet->Sequences.Num();
	for (INT SeqIndex = 0; SeqIndex < NumSeqs; SeqIndex++)
	{
		UAnimSequence *AnimSeq = AnimSet->Sequences(SeqIndex);
		INT NumNotifiers = AnimSeq->Notifies.Num();
		for (INT NotifyIndex = 0; NotifyIndex < NumNotifiers; NotifyIndex++)
		{
			FAnimNotifyEvent* NotifierEvent = &(AnimSeq->Notifies(NotifyIndex));
			if (NotifierEvent && NotifierEvent->Notify)
			{
				UAnimNotify *Notifier = NotifierEvent->Notify;
			
				//update anim trail notifiers
				UAnimNotify_Trails *AnimTrailNotifier = Cast<UAnimNotify_Trails>(Notifier);
				if (AnimTrailNotifier)
				{
					NodeSequence->SetAnim(AnimSeq->SequenceName);
					bRestoreSeq = TRUE;
				
					AnimTrailNotifier->LastStartTime = NotifierEvent->Time;
					AnimTrailNotifier->StoreAnimationData(NodeSequence);
				}
				
				//other updates
				//@todo?
			}
		}
	}
	
	//restore the sequence to its previous state if needed
	if (bRestoreSeq)
	{
		NodeSequence->SetAnim(SavedAnimSeqName);
		NodeSequence->SetPosition(SavedAnimPos, FALSE);
		NodeSequence->SkelComponent->ForceSkelUpdate();
	}
}



/**
 * Open a PSA file with the given name, and import each sequence into the supplied AnimSet.
 * This is only possible if each track expected in the AnimSet is found in the target file. If not the case, a warning is given and import is aborted.
 * If AnimSet is empty (ie. TrackBoneNames is empty) then we use this PSA file to form the track names array.
 */
void UEditorEngine::ImportPSAIntoAnimSet( UAnimSet* AnimSet, const TCHAR* Filename, class USkeletalMesh* FillInMesh, UBOOL bSilence )
{
	// Open skeletal animation key file and read header.
	FArchive* AnimFile = GFileManager->CreateFileReader( Filename, 0, GLog );
	if( !AnimFile )
	{
		appMsgExf( AMT_OK, TRUE, bSilence, LocalizeSecure(LocalizeUnrealEd("Error_ErrorOpeningAnimFile"), Filename) );
		return;
	}

	// Read main header
	VChunkHeader ChunkHeader;
	AnimFile->Serialize( &ChunkHeader, sizeof(VChunkHeader) );
	if( AnimFile->IsError() )
	{
		appMsgExf( AMT_OK, TRUE, bSilence, LocalizeSecure(LocalizeUnrealEd("Error_ErrorReadingAnimFile"), Filename) );
		delete AnimFile;
		return;
	}

	// First I need to verify if curve data would exist
	// if version is higher than this, curve data is expected
	UBOOL bCheckCurveData = ChunkHeader.TypeFlag >= 20090127;
	
	/////// Read the bone names - convert into array of FNames.
	AnimFile->Serialize( &ChunkHeader, sizeof(VChunkHeader) );

	INT NumPSATracks = ChunkHeader.DataCount; // Number of tracks of animation. One per bone.

	struct FNamedBoneBinaryNoAlign
	{
		ANSICHAR   Name[64];	// Bone's name
		DWORD      Flags;		// reserved
		INT        NumChildren; //
		INT		   ParentIndex;	// 0/NULL if this is the root bone.  
		VJointPosNoAlign  BonePos;	    //
	};


	/** This is due to keep the alignment working with ActorX format 
	 * FQuat in ActorX isn't 16 bit aligned, so when serialize using sizeof, this does not match up, 
	 */
	TArray<FNamedBoneBinaryNoAlign> RawBoneNamesBinNoAlign;
	RawBoneNamesBinNoAlign.Add(NumPSATracks);
	AnimFile->Serialize( &RawBoneNamesBinNoAlign(0), sizeof(FNamedBoneBinaryNoAlign) * ChunkHeader.DataCount);

	// Now copy over from no align to align
	TArray<FNamedBoneBinary> RawBoneNamesBin;
	RawBoneNamesBin.Add(NumPSATracks);

	for (INT I=0; I<RawBoneNamesBinNoAlign.Num(); ++I)
	{
		//do this before checking for duplicates, so we can have good error strings
		appMemcpy(RawBoneNamesBin(I).Name, RawBoneNamesBinNoAlign(I).Name, sizeof(ANSICHAR)*64);

		//ensure there are no duplicate names
		for(INT J = I+1; J < RawBoneNamesBinNoAlign.Num(); ++J)
		{
			if(appMemcmp( RawBoneNamesBinNoAlign(I).Name, RawBoneNamesBinNoAlign(J).Name, sizeof(ANSICHAR)*64 ) == 0)
			{
				FNamedBoneBinary& Bone = RawBoneNamesBin( I );
				FString BoneName = FSkeletalMeshBinaryImport::FixupBoneName( Bone.Name );
				appMsgExf( AMT_OK, TRUE, bSilence, LocalizeSecure( LocalizeUnrealEd("Error_DuplicateBoneName"), Filename, *BoneName ) );
				return;
			}
		}
		appMemcpy(&RawBoneNamesBin(I).Flags, &RawBoneNamesBinNoAlign(I).Flags, sizeof(DWORD)+sizeof(INT)+sizeof(INT));
		RawBoneNamesBin(I).BonePos.Orientation = FQuat(RawBoneNamesBinNoAlign(I).BonePos.Orientation.X, RawBoneNamesBinNoAlign(I).BonePos.Orientation.Y, RawBoneNamesBinNoAlign(I).BonePos.Orientation.Z, RawBoneNamesBinNoAlign(I).BonePos.Orientation.W);
		appMemcpy(&RawBoneNamesBin(I).BonePos.Position, &RawBoneNamesBinNoAlign(I).BonePos.Position, sizeof(FVector)+sizeof(FLOAT)*4);
	}

	TArray<FName> RawBoneNames;
	RawBoneNames.Add(NumPSATracks);
	for(INT i=0; i<NumPSATracks; i++)
	{
		FNamedBoneBinary& Bone = RawBoneNamesBin( i );
		FString BoneName = FSkeletalMeshBinaryImport::FixupBoneName( Bone.Name );
		RawBoneNames( i ) = FName( *BoneName );
	}

	/////// Read the animation sequence infos
	AnimFile->Serialize( &ChunkHeader, sizeof(VChunkHeader) );

	INT NumPSASequences = ChunkHeader.DataCount;

	TArray<AnimInfoBinary> RawAnimSeqInfo; // Array containing per-sequence information (sequence name, key range etc)
	RawAnimSeqInfo.Add(NumPSASequences);
	AnimFile->Serialize( &RawAnimSeqInfo(0), sizeof(AnimInfoBinary) * ChunkHeader.DataCount);


	/////// Read the raw keyframe data (1 key per
	AnimFile->Serialize( &ChunkHeader, sizeof(VChunkHeader) );

	/** This is due to keep the alignment working with ActorX format 
	* FQuat in ActorX isn't 16 bit aligned, so when serialize using sizeof, this does not match up, 
	*/
	struct VQuatAnimKeyNoAlign
	{
		FVector			Position;           // relative to parent.
		FQuatNoAlign	Orientation;        // relative to parent.
		FLOAT			Time;				// The duration until the next key (end key wraps to first...)
	};

	TArray<VQuatAnimKey> RawAnimKeys;
	RawAnimKeys.Add(ChunkHeader.DataCount);

	TArray<VQuatAnimKeyNoAlign> RawAnimKeysNoAlign;
	RawAnimKeysNoAlign.Add(ChunkHeader.DataCount);

	AnimFile->Serialize( &RawAnimKeysNoAlign(0), sizeof(VQuatAnimKeyNoAlign) * ChunkHeader.DataCount);	
	
	// Now copy over from no align to align
	for (INT I=0; I<RawAnimKeysNoAlign.Num(); ++I)
	{
		appMemcpy(&RawAnimKeys(I).Position, &RawAnimKeysNoAlign(I).Position, sizeof(FVector));
		RawAnimKeys(I).Orientation = FQuat(RawAnimKeysNoAlign(I).Orientation.X, RawAnimKeysNoAlign(I).Orientation.Y, RawAnimKeysNoAlign(I).Orientation.Z, RawAnimKeysNoAlign(I).Orientation.W);
		appMemcpy(&RawAnimKeys(I).Time, &RawAnimKeysNoAlign(I).Time, sizeof(FLOAT));
	}

	/////// Read the raw curve data information
	struct FBlendCurve
	{
		TArray<VBlendCurve> RawCurveTracks;
	};

	TArray<FBlendCurve> BlendCurves;

	if (bCheckCurveData)
	{
		// to read curve, scale data has to be read first
		// this seems legacy data, but I can't remover it - you never know who might be using this
		struct VScaleAnimKey
		{	
			FVector ScaleVector;   // If uniform scaling is required, just use the X component..
			FLOAT   Time;          // disregarded	
		};

		AnimFile->Serialize( &ChunkHeader, sizeof(VChunkHeader) );

		TArray<VScaleAnimKey> RawScaleKeys;
		RawScaleKeys.Add(ChunkHeader.DataCount);

		AnimFile->Serialize( &RawScaleKeys(0), sizeof(VScaleAnimKey) * ChunkHeader.DataCount);	
	
		// now add blend curves
		BlendCurves.AddZeroed(RawAnimSeqInfo.Num());
		
		/// for each animation, grab chunk header and read data and save it to blendcurve
		for (INT I=0; I<RawAnimSeqInfo.Num(); ++I)
		{
			AnimFile->Serialize( &ChunkHeader, sizeof(VChunkHeader) );

			// num of curves are stored in datacount
			// num of keys are the number of frames
			INT NumCurves = ChunkHeader.DataCount;
			INT NumKeys = RawAnimSeqInfo(I).NumRawFrames;
			
			BlendCurves(I).RawCurveTracks.AddZeroed(NumCurves);

			for (INT J=0; J<NumCurves; ++J)
			{
				BlendCurves(I).RawCurveTracks(J).RawWeightKeys.AddZeroed(NumKeys);
				AnimFile->Serialize( BlendCurves(I).RawCurveTracks(J).RawCurveName, 128);	
				AnimFile->Serialize( &(BlendCurves(I).RawCurveTracks(J).RawWeightKeys(0)), sizeof(FLOAT) * NumKeys);	
			}
		}
	}

	// Have now read all information from file - can release handle.
	delete AnimFile;
	AnimFile = NULL;

	// Y-flip quaternions and translations from Max/Maya/etc space into Unreal space.
	for( INT i=0; i<RawAnimKeys.Num(); i++)
	{
		FQuat Bone = RawAnimKeys(i).Orientation;
		Bone.W = - Bone.W;
		Bone.Y = - Bone.Y;
		RawAnimKeys(i).Orientation = Bone;

		FVector Pos = RawAnimKeys(i).Position;
		Pos.Y = - Pos.Y;
		RawAnimKeys(i).Position = Pos;
	}


	// Calculate track mapping from target tracks in AnimSet to the source among those we are loading.
	TArray<INT> TrackMap;
	TArray<UAnimSequence*> SequencesRequiringRecompression;
	// Flag to indicate that the AnimSet has had its TrackBoneNames array changed, and therefore its LinkupCache needs to be flushed.
	UBOOL bAnimSetTrackChanged = FALSE;
	
	if ( !GetTrackMapAndExtend(AnimSet, RawBoneNames, FillInMesh, TrackMap, bAnimSetTrackChanged, SequencesRequiringRecompression, bSilence))
	{
		return;
	}

	// For each sequence in the PSA file, find the UAnimSequence we want to import into.
	UBOOL bAskAboutReplacing = TRUE;
	UBOOL bDoReplace = FALSE;
	for(INT SeqIdx=0; SeqIdx<NumPSASequences; SeqIdx++)
	{
		AnimInfoBinary& PSASeqInfo = RawAnimSeqInfo(SeqIdx);

		// Get sequence name as an FName
		appTrimSpaces( &PSASeqInfo.Name[0] );
		FName SeqName = FName( ANSI_TO_TCHAR(&PSASeqInfo.Name[0]) );

		// See if this sequence already exists.
		UAnimSequence* DestSeq = AnimSet->FindAnimSequence(SeqName);

		// If we're overwriting an animation that had references to an additive, keep that information, so we can update the re-update the additive animations.
		TArray<AdditiveAnimRebuildInfo> AdditiveAnimRebuildList;

		// If not, create new one now.
		if(!DestSeq)
		{
			DestSeq = ConstructObject<UAnimSequence>( UAnimSequence::StaticClass(), AnimSet );
			AnimSet->Sequences.AddItem( DestSeq );
		}
		else
		{
			if (bAskAboutReplacing)
			{
				// if it's different animset, ask if they'd like to replace
				UINT MsgResult = appMsgExf(AMT_YesNoYesAllNoAll, TRUE, bSilence, LocalizeSecure(LocalizeUnrealEd("Prompt_25"), *SeqName.ToString()));
				bDoReplace = MsgResult == ART_Yes || MsgResult == ART_YesAll;
				bAskAboutReplacing = MsgResult == ART_No || MsgResult == ART_Yes;
			}

			if(!bDoReplace)
			{
				continue; // Move on to next sequence...
			}

			// We're overriding an existing animation.
			// If that animation was involved in building an additive animation, get a list of them so we can auto rebuild them with the new data.
			FAnimationUtils::GetAdditiveAnimRebuildList(DestSeq, AdditiveAnimRebuildList);
			DestSeq->RecycleAnimSequence();
		}

		DestSeq->SequenceName = SeqName;
		DestSeq->SequenceLength = PSASeqInfo.TrackTime / PSASeqInfo.AnimRate; // Time of animation if playback speed was 1.0
		DestSeq->NumFrames = PSASeqInfo.NumRawFrames;

		// Make sure data is zeroes
		DestSeq->RawAnimationData.AddZeroed( AnimSet->TrackBoneNames.Num() );
		
		// Clear before importing 
		DestSeq->CurveData.Empty();

		UBOOL bMarkDirty = FALSE;
		// add curve data if found
		if (BlendCurves.Num() > 0)
		{
			for (INT I=0; I<BlendCurves(SeqIdx).RawCurveTracks.Num(); ++I)
			{
				FCurveTrack Curve;
				appMemzero(&Curve, sizeof(FCurveTrack));
				Curve.CurveName = FName(ANSI_TO_TCHAR(BlendCurves(SeqIdx).RawCurveTracks(I).RawCurveName));
				Curve.CurveWeights.Append(BlendCurves(SeqIdx).RawCurveTracks(I).RawWeightKeys);

				// adds it if it has valid curve track
				if (Curve.IsValidCurveTrack())
				{
					bMarkDirty |= Curve.CompressCurveWeights();
					DestSeq->CurveData.AddItem(Curve);
					
				}
				
			}
		}

		DestSeq->MarkPackageDirty(bMarkDirty);

		// Structure of data is this:
		// RawAnimKeys contains all keys. 
		// Sequence info FirstRawFrame and NumRawFrames indicate full-skel frames (NumPSATracks raw keys). Ie number of elements we need to copy from RawAnimKeys is NumRawFrames * NumPSATracks.

		// Import each track.
		check( AnimSet->TrackBoneNames.Num() == DestSeq->RawAnimationData.Num() );
		for(INT TrackIdx = 0; TrackIdx < AnimSet->TrackBoneNames.Num(); TrackIdx++)
		{
			UBOOL bAnimationKeyVerified = TRUE;
			FRawAnimSequenceTrack& RawTrack = DestSeq->RawAnimationData(TrackIdx);

			// Find the source track for this one in the AnimSet
			INT SourceTrackIdx = TrackMap( TrackIdx );

			// If bone was not found in incoming data, use SkeletalMesh to create the track.
			if(SourceTrackIdx == INDEX_NONE)
			{
				FName TrackName = AnimSet->TrackBoneNames(TrackIdx);
				INT PatchBoneIndex = FillInMesh->MatchRefBone(TrackName);
				check(PatchBoneIndex != INDEX_NONE); // Should have checked for this case above!

				// Create 1-frame animation from the reference pose of the skeletal mesh.
				// This is basically what the compression does, so should be fine.

				FVector RefPosition = FillInMesh->RefSkeleton(PatchBoneIndex).BonePos.Position;
				RawTrack.PosKeys.AddItem(RefPosition);

				FQuat RefOrientation = FillInMesh->RefSkeleton(PatchBoneIndex).BonePos.Orientation;
				// To emulate ActorX-exported animation quat-flipping, we do it here.
				if(PatchBoneIndex > 0)
				{
					RefOrientation.W *= -1.f;
				}
				RawTrack.RotKeys.AddItem(RefOrientation);
			}
			else
			{
				check(SourceTrackIdx >= 0 && SourceTrackIdx < NumPSATracks);

				RawTrack.PosKeys.Add(DestSeq->NumFrames);
				RawTrack.RotKeys.Add(DestSeq->NumFrames);

				for(INT KeyIdx = 0; KeyIdx < DestSeq->NumFrames; KeyIdx++)
				{
					INT SrcKeyIdx = ((PSASeqInfo.FirstRawFrame + KeyIdx) * NumPSATracks) + SourceTrackIdx;
					
					if ( RawAnimKeys.IsValidIndex(SrcKeyIdx) )
					{
						VQuatAnimKey& RawSrcKey = RawAnimKeys(SrcKeyIdx);

						RawTrack.PosKeys(KeyIdx) = RawSrcKey.Position;
						RawTrack.RotKeys(KeyIdx) = RawSrcKey.Orientation;
					}
					else
					{
						FName TrackName = AnimSet->TrackBoneNames(TrackIdx);
						// only say once - it will be very annoying
						if (bAnimationKeyVerified)
						{
							appMsgExf( AMT_OK, TRUE, bSilence, LocalizeSecure(LocalizeUnrealEd("Prompt_40"), *SeqName.ToString(), *TrackName.ToString()) );
							bAnimationKeyVerified = FALSE;
						}

						INT PatchBoneIndex = FillInMesh->MatchRefBone(TrackName);
						check(PatchBoneIndex != INDEX_NONE); // Should have checked for this case above!
						RawTrack.PosKeys(KeyIdx) = FillInMesh->RefSkeleton(PatchBoneIndex).BonePos.Position;
						
						FQuat RefOrientation = FillInMesh->RefSkeleton(PatchBoneIndex).BonePos.Orientation;
						// To emulate ActorX-exported animation quat-flipping, we do it here.
						if(PatchBoneIndex > 0)
						{
							RefOrientation.W *= -1.f;
						}
						RawTrack.RotKeys(KeyIdx) = RefOrientation;
					}
				}
			}
		}

		PostProcessSequence(DestSeq, AdditiveAnimRebuildList, bSilence);
	}
	
	// If we need to, flush the LinkupCache.
	if (bAnimSetTrackChanged)
	{
		FlushLinkupCache(AnimSet, SequencesRequiringRecompression);
	}
}


#if WITH_FBX

void UEditorEngine::ImportFbxANIMIntoAnimSet(UAnimSet* Set, const TCHAR* InFilename, USkeletalMesh* Mesh,
	UBOOL bImportMorphTracks, UBOOL& bHideMissingTrackError)
{
	GWarn->BeginSlowTask(*LocalizeUnrealEd(TEXT("ImportingFbxAnimations")), TRUE);
	UnFbx::FSourceScene Source;
	ufbx_error Error;
	if (!Source.Load(TCHAR_TO_UTF8(InFilename), UnFbx::ESceneContent::Full, &Error))
	{
		char Message[512];
		ufbx_format_error(Message, sizeof(Message), &Error);
		GWarn->Logf(NAME_Error, TEXT("%s: %s"), InFilename, UTF8_TO_TCHAR(Message));
	}
	else if (Mesh && Mesh->RefSkeleton.Num())
	{
		const ufbx_scene& Scene = *Source.Get();
		const FString RootName = Mesh->RefSkeleton(0).Name.ToString();
		const ufbx_node* Root = ufbx_find_node(&Scene, TCHAR_TO_UTF8(*RootName));
		if (!Root)
		{
			for (size_t I = 0; I < Scene.nodes.count; ++I)
			{
				const ufbx_node& Node = *Scene.nodes.data[I];
				if (!Node.is_root && UnFbx::GetSourceBoneName(Node) == RootName)
				{
					Root = &Node;
					break;
				}
			}
		}
		if (!Root)
		{
			if (!bHideMissingTrackError)
				appMsgf(AMT_OK, LocalizeSecure(LocalizeUnrealEd("Error_CouldNotFindFbxTrack"), *RootName));
			bHideMissingTrackError = TRUE;
		}
		else
		{
			TArray<const ufbx_node*> Bones;
			UnFbx::GatherSourceBones(*Root, Bones);
			if (!Bones.Num())
				appMsgf(AMT_OK, *LocalizeUnrealEd("Error_CouldNotBuildValidSkeleton"));
			else
			{
				TArray<const ufbx_node*> Meshes;
				if (bImportMorphTracks)
				{
					for (size_t I = 0; I < Scene.nodes.count; ++I)
					{
						const ufbx_node* Node = Scene.nodes.data[I];
						if (Node->mesh && Node->mesh->blend_deformers.count) Meshes.AddItem(Node);
					}
				}
				UnFbx::ImportSkeletalAnimations(Scene, *Mesh, Bones, Meshes, Mesh->GetOuter(), FFilename(InFilename),
					GetDefault<UFbxImportUI>()->bResampleAnimations, bImportMorphTracks, *GWarn, Set);
			}
		}
	}
	GWarn->EndSlowTask();
}

UBOOL UnFbx::ImportSkeletalAnimations(const ufbx_scene& Scene, USkeletalMesh& Mesh,
	const TArray<const ufbx_node*>& Bones, const TArray<const ufbx_node*>& Meshes,
	UObject* Parent, const FFilename& Filename, UBOOL bResample, UBOOL bImportMorphTracks,
	FFeedbackContext& Warn, UAnimSet* Set)
{
	if (!Bones.Num() || !Scene.anim_stacks.count) return TRUE;
	const INT Rate = GetAnimationSampleRate(Scene, &Bones(0), Bones.Num(), bResample != FALSE);
	TArray<FSourceAnimationTake> Takes;
	size_t NameCount = Scene.anim_stacks.count;
	for (size_t I = 0; I < Scene.anim_stacks.count; ++I)
	{
		FSourceAnimationTake& Take = *new(Takes) FSourceAnimationTake();
		if (!Take.Prepare(*Scene.anim_stacks.data[I], *Bones(0), Meshes, bImportMorphTracks != FALSE, Rate))
		{
			Warn.Logf(NAME_Error, TEXT("Invalid FBX sample interval for %s."), UTF8_TO_TCHAR(Scene.anim_stacks.data[I]->name.data));
			return FALSE;
		}
		if (Take.MorphCurves.Num()) ++NameCount;
	}
	TArray<FName> Names;
	for (INT I = 0; I < Bones.Num(); ++I)
	{
		const FString BoneName = GetSourceBoneName(*Bones(I));
		const FName Name(*BoneName);
		if (Names.ContainsItem(Name))
		{
			appMsgf(AMT_OK, LocalizeSecure(LocalizeUnrealEd("Error_DuplicateBoneName"), *Filename, *BoneName));
			return FALSE;
		}
		Names.AddItem(Name);
	}
	if (!Set)
		Set = ConstructObject<UAnimSet>(UAnimSet::StaticClass(), Parent, *MakeImportName(Bones(0)->name.data), RF_Public|RF_Standalone);
	TArray<INT> TrackMap;
	TArray<UAnimSequence*> Recompress;
	UBOOL bChanged = FALSE;
	if (!GetTrackMapAndExtend(Set, Names, &Mesh, TrackMap, bChanged, Recompress, FALSE)) return FALSE;

	UBOOL bAsk = TRUE, bReplace = FALSE, bSuccess = TRUE;
	for (INT I = 0; I < Takes.Num(); ++I)
	{
		const ufbx_anim_stack& Stack = *Scene.anim_stacks.data[I];
		FString Name = Filename.GetBaseFilename();
		if (NameCount > 1) Name += FString(TEXT("_")) + UTF8_TO_TCHAR(Stack.name.data);
		UAnimSequence* Seq = Set->FindAnimSequence(FName(*Name));
		if (Seq)
		{
			if (bAsk)
			{
				const UINT Reply = appMsgf(AMT_YesNoYesAllNoAll, LocalizeSecure(LocalizeUnrealEd("Prompt_25"), *Name));
				bReplace = Reply == ART_Yes || Reply == ART_YesAll;
				bAsk = Reply == ART_Yes || Reply == ART_No;
			}
			if (!bReplace) continue;
		}
		FImportedAnimationTracks Samples;
		if (!Samples.Sample(Scene, Stack, Takes(I), Bones, *Set, Mesh, TrackMap, Warn))
		{
			bSuccess = FALSE;
			break;
		}
		TArray<AdditiveAnimRebuildInfo> Additives;
		if (Seq)
		{
			FAnimationUtils::GetAdditiveAnimRebuildList(Seq, Additives);
			Seq->RecycleAnimSequence();
		}
		else
		{
			Seq = ConstructObject<UAnimSequence>(UAnimSequence::StaticClass(), Set);
			Set->Sequences.AddItem(Seq);
		}
		Seq->SequenceName = FName(*Name);
		Samples.Store(*Seq, Takes(I).Clock);
		if (Samples.bFoundScaledBone)
			Warn.Logf(TEXT("%s"), LocalizeSecure(LocalizeUnrealEd("Prompt_NoIdentityScaleForBone"), UTF8_TO_TCHAR(Bones(0)->name.data)));
		PostProcessSequence(Seq, Additives);
	}
	if (bChanged) FlushLinkupCache(Set, Recompress);
	return bSuccess;
}
#endif // WITH_FBX
