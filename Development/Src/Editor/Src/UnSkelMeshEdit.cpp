#if UE3_RETAIL_TD
/*=============================================================================
	UnSkelMeshEdit.cpp: ActorX animation import.
	Copyright 2004 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "../../UnrealEd/Inc/Editor.h"
#include "UnSkeletalMesh.h"
#include "EngineAnimClasses.h"
#include "../../UnrealEd/Inc/SkelImport.h"
#include "../Inc/ActorXAnimationReader.h"
#include <cstring>

namespace
{
	struct FPSAKey
	{
		FVector Position;
		FQuatNoAlign Orientation;
		FLOAT Time;
	};
	static_assert(sizeof(FNamedBoneBinary) == 120);
	static_assert(sizeof(AnimInfoBinary) == 168);
	static_assert(sizeof(VChunkHeader) == 32);
	static_assert(sizeof(FPSAKey) == 32);

	template <class T>
	UBOOL ReadPSATable(FArchive& Archive, const char* Chunk, TArray<T>& Rows)
	{
		if (Archive.TotalSize() - Archive.Tell() < sizeof(VChunkHeader))
		{
			return FALSE;
		}
		VChunkHeader Header;
		Archive.Serialize(&Header, sizeof(Header));
		if (Archive.IsError() || appMemcmp(Header.ChunkID, Chunk, std::strlen(Chunk)) != 0 ||
			Header.DataSize != sizeof(T) || Header.DataCount < 0 ||
			Header.DataCount > (Archive.TotalSize() - Archive.Tell()) / sizeof(T))
		{
			return FALSE;
		}
		Rows.Add(Header.DataCount);
		if (Rows.Num())
		{
			Archive.Serialize(Rows.GetData(), Rows.Num() * sizeof(T));
		}
		return !Archive.IsError();
	}

	FName ImportName(const ANSICHAR (&Name)[64])
	{
		ANSICHAR Buffer[65];
		appMemcpy(Buffer, Name, sizeof(Name));
		Buffer[64] = 0;
		appTrimSpaces(Buffer);
		return FName(ANSI_TO_TCHAR(Buffer));
	}
}

void UE3::RetailEditor::ImportPSAIntoAnimSet(UAnimSet* AnimSet, const TCHAR* Filename, USkeletalMesh* FillInMesh,
	UBOOL bSilence)
{
	FArchive* File = GFileManager->CreateFileReader(Filename, 0, GLog);
	if (!File)
	{
		if (!bSilence) appMsgf(AMT_OK, TEXT("Could not open %s."), Filename);
		return;
	}

	TArray<FNamedBoneBinary> Bones;
	TArray<AnimInfoBinary> Infos;
	TArray<FPSAKey> Keys;
	VChunkHeader Header;
	UBOOL bRead = (File->TotalSize() >= sizeof(Header));
	if (bRead)
	{
		File->Serialize(&Header, sizeof(Header));
		bRead = !File->IsError() && appMemcmp(Header.ChunkID, "ANIMHEAD", 8) == 0 &&
			ReadPSATable(*File, "BONENAMES", Bones) &&
			ReadPSATable(*File, "ANIMINFO", Infos) &&
			ReadPSATable(*File, "ANIMKEYS", Keys);
	}
	delete File;
	if (!bRead || !Bones.Num() || !Infos.Num())
	{
		if (!bSilence) appMsgf(AMT_OK, TEXT("Invalid ActorX animation %s."), Filename);
		return;
	}

	for (INT Index = 0; Index < Infos.Num(); ++Index)
	{
		const AnimInfoBinary& Info = Infos(Index);
		const INT TotalFrames = Keys.Num() / Bones.Num();
		if (Info.TotalBones != Bones.Num() || Info.FirstRawFrame < 0 || Info.NumRawFrames <= 0 ||
			Info.NumRawFrames > TotalFrames || Info.FirstRawFrame > TotalFrames - Info.NumRawFrames ||
			!(Info.AnimRate > 0.f) || !(Info.TrackTime > 0.f))
		{
			if (!bSilence) appMsgf(AMT_OK, TEXT("Invalid animation track data in %s."), Filename);
			return;
		}
	}

	TArray<FName> SourceNames;
	for (INT Index = 0; Index < Bones.Num(); ++Index)
	{
		SourceNames.AddItem(ImportName(Bones(Index).Name));
	}
	TArray<INT> Tracks;
	if (AnimSet->TrackBoneNames.Num())
	{
		for (INT Index = 0; Index < AnimSet->TrackBoneNames.Num(); ++Index)
		{
			const INT Track = SourceNames.FindItemIndex(AnimSet->TrackBoneNames(Index));
			if (Track == INDEX_NONE)
			{
				if (!bSilence) appMsgf(AMT_OK, TEXT("Missing animation track %s."), *AnimSet->TrackBoneNames(Index).ToString());
				return;
			}
			Tracks.AddItem(Track);
		}
	}
	else
	{
		for (INT Index = 0; Index < SourceNames.Num(); ++Index)
		{
			AnimSet->TrackBoneNames.AddItem(SourceNames(Index));
			Tracks.AddItem(Index);
		}
	}
	AnimSet->LinkupCache.Empty();
	if (FillInMesh)
	{
		AnimSet->PreviewSkelMeshName = FName(*FillInMesh->GetPathName());
	}

	for (INT Index = 0; Index < Infos.Num(); ++Index)
	{
		const AnimInfoBinary& Info = Infos(Index);
		const FName Name = ImportName(Info.Name);
		UAnimSequence* Sequence = AnimSet->FindAnimSequence(Name);
		if (Sequence && !bSilence && !appMsgf(AMT_YesNo, TEXT("Replace the existing sequence %s?"), *Name.ToString()))
		{
			continue;
		}
		if (!Sequence)
		{
			Sequence = ConstructObject<UAnimSequence>(UAnimSequence::StaticClass(), AnimSet, NAME_None, RF_Transactional);
			AnimSet->Sequences.AddItem(Sequence);
		}
		Sequence->Modify();
		Sequence->SequenceName = Name;
		Sequence->SequenceLength = Info.TrackTime / Info.AnimRate;
		Sequence->NumFrames = Info.NumRawFrames;
		Sequence->RawAnimData.Empty(Tracks.Num());
		Sequence->RawAnimData.AddZeroed(Tracks.Num());
		for (INT TrackIndex = 0; TrackIndex < Tracks.Num(); ++TrackIndex)
		{
			FRawAnimSequenceTrack& Track = Sequence->RawAnimData(TrackIndex);
			for (INT Frame = 0; Frame < Info.NumRawFrames; ++Frame)
			{
				const FPSAKey& Key = Keys((Info.FirstRawFrame + Frame) * Bones.Num() + Tracks(TrackIndex));
				Track.PosKeys.AddItem(FVector(Key.Position.X, -Key.Position.Y, Key.Position.Z));
				Track.RotKeys.AddItem(FQuat(Key.Orientation.X, -Key.Orientation.Y, Key.Orientation.Z, -Key.Orientation.W));
				Track.KeyTimes.AddItem(Sequence->SequenceLength * Frame / Info.NumRawFrames);
			}
		}
		Sequence->CompressedTrackOffsets.Empty();
		Sequence->CompressedByteStream.Empty();
		Sequence->CompressedOffsetPtr = NULL;
		Sequence->CompressedStreamPtr = NULL;
		Sequence->CompressedStreamSize = 0;
		Sequence->TranslationData.Empty();
		Sequence->RotationData.Empty();
		Sequence->MarkPackageDirty();
	}
	AnimSet->MarkPackageDirty();
}
#else
/*=============================================================================
	UnSkelMeshEdit.cpp: Unreal editor skeletal mesh/anim support
	Copyright 2004 Epic Games, Inc. All Rights Reserved.

	Revision history:
		* Created by James Golding
=============================================================================*/

#include "EditorPrivate.h"
#include "EngineAnimClasses.h"
#include "SkelImport.h"

// Open a PSA file with the given name, and import each sequence into the supplied AnimSet.
// This is only possible if each track expected in the AnimSet is found in the target file. If not the case, a warning is given and import is aborted.
// If AnimSet is empty (ie. TrackBoneNames is empty) then we use this PSA file to form the track names array.

void UEditorEngine::ImportPSAIntoAnimSet( UAnimSet* AnimSet, const TCHAR* Filename )
{
	// Open skeletal animation key file and read header.
	FArchive* AnimFile = GFileManager->CreateFileReader( Filename, 0, GLog );
	if( !AnimFile )
	{
		appMsgf( 0, TEXT("Error opening animation file %s"), Filename );
		return;
	}

	// Read main header
	VChunkHeader ChunkHeader;
	AnimFile->Serialize( &ChunkHeader, sizeof(VChunkHeader) );
	if( AnimFile->IsError() )
	{
		appMsgf( 0, TEXT("Error reading animation file %s"), Filename );
	}

	/////// Read the bone names - convert into array of FNames.
	AnimFile->Serialize( &ChunkHeader, sizeof(VChunkHeader) );

	INT NumPSATracks = ChunkHeader.DataCount; // Number of tracks of animation. One per bone.

	TArray<FNamedBoneBinary> RawBoneNamesBin;
	RawBoneNamesBin.Add(NumPSATracks);
	AnimFile->Serialize( &RawBoneNamesBin(0), sizeof(FNamedBoneBinary) * ChunkHeader.DataCount);

	TArray<FName> RawBoneNames;
	RawBoneNames.Add(NumPSATracks);
	for(INT i=0; i<NumPSATracks; i++)
	{
		appTrimSpaces( &RawBoneNamesBin(i).Name[0] );
		RawBoneNames(i) = FName( ANSI_TO_TCHAR(&RawBoneNamesBin(i).Name[0]) );
	}

	/////// Read the animation sequence infos
	AnimFile->Serialize( &ChunkHeader, sizeof(VChunkHeader) );

	INT NumPSASequences = ChunkHeader.DataCount;

	TArray<AnimInfoBinary> RawAnimSeqInfo; // Array containing per-sequence information (sequence name, key range etc)
	RawAnimSeqInfo.Add(NumPSASequences);
	AnimFile->Serialize( &RawAnimSeqInfo(0), sizeof(AnimInfoBinary) * ChunkHeader.DataCount);


	/////// Read the raw keyframe data (1 key per
	AnimFile->Serialize( &ChunkHeader, sizeof(VChunkHeader) );

	TArray<VQuatAnimKey> RawAnimKeys;
	RawAnimKeys.Add(ChunkHeader.DataCount);

	AnimFile->Serialize( &RawAnimKeys(0), sizeof(VQuatAnimKey) * ChunkHeader.DataCount);	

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


	// Calculate track mapping from target tracks in AnimSet to the source amoung those we are loading.
	TArray<INT> TrackMap;

	if(AnimSet->TrackBoneNames.Num() == 0)
	{
		AnimSet->TrackBoneNames.Add( NumPSATracks );
		TrackMap.Add( AnimSet->TrackBoneNames.Num() );

		for(INT i=0; i<AnimSet->TrackBoneNames.Num(); i++)
		{
			// If an empty AnimSet, we create the AnimSet track name table from this PSA file.
			AnimSet->TrackBoneNames(i) = RawBoneNames(i);

			TrackMap(i) = i;
		}
	}
	else
	{
		// Otherwise, ensure right track goes to right place.
		// If we are missing a track, we give a warning and refuse to import into this set.

		TrackMap.Add( AnimSet->TrackBoneNames.Num() );

		// For each track in the AnimSet, find its index in the imported data
		for(INT i=0; i<AnimSet->TrackBoneNames.Num(); i++)
		{
			FName TrackName = AnimSet->TrackBoneNames(i);

			TrackMap(i) = INDEX_NONE;

			for(INT j=0; j<NumPSATracks; j++)
			{
				FName TestName = RawBoneNames(j);
				if(TestName == TrackName)
				{	
					if( TrackMap(i) != INDEX_NONE )
					{
						debugf( TEXT(" DUPLICATE TRACK IN INCOMING DATA: %s"), *TrackName );
					}
					TrackMap(i) = j;
				}
			}

			// If we failed to find a track we need in the imported data - complain and give up.
			if(TrackMap(i) == INDEX_NONE)
			{
				appMsgf(0, TEXT("Could not find needed track (%s) for this AnimSet."), *TrackName);
				return;
			}
		}
	}

	// For each sequence in the PSA file, find the UAnimSequence we want to import into.
	for(INT SeqIdx=0; SeqIdx<NumPSASequences; SeqIdx++)
	{
		AnimInfoBinary& PSASeqInfo = RawAnimSeqInfo(SeqIdx);

		// Get sequence name as an FName
		appTrimSpaces( &PSASeqInfo.Name[0] );
		FName SeqName = FName( ANSI_TO_TCHAR(&PSASeqInfo.Name[0]) );

		// See if this sequence already exists.
		UAnimSequence* DestSeq = AnimSet->FindAnimSequence(SeqName);

		// If not, create new one now.
		if(!DestSeq)
		{
			DestSeq = ConstructObject<UAnimSequence>( UAnimSequence::StaticClass(), AnimSet );
			AnimSet->Sequences.AddItem( DestSeq );
		}
		else
		{
			UBOOL bDoReplace = appMsgf( 1, TEXT("This will replace the existing AnimSequence (%s).\nAre you sure?"), *SeqName );
			if(!bDoReplace)
			{
				continue; // Move on to next sequence...
			}

			DestSeq->RawAnimData.Load();
			DestSeq->RawAnimData.Empty();
		}

		DestSeq->SequenceName = SeqName;
		DestSeq->SequenceLength = PSASeqInfo.TrackTime / PSASeqInfo.AnimRate; // Time of animation if playback speed was 1.0
		DestSeq->NumFrames = PSASeqInfo.NumRawFrames;

		// Make sure data is zeroes
		DestSeq->RawAnimData.AddZeroed( AnimSet->TrackBoneNames.Num() );

		// Structure of data is this:
		// RawAnimKeys contains all keys. 
		// Sequence info FirstRawFrame and NumRawFrames indicate full-skel frames (NumPSATracks raw keys). Ie number of elements we need to copy from RawAnimKeys is NumRawFrames * NumPSATracks.

		// Import each track.
		for(INT TrackIdx = 0; TrackIdx < AnimSet->TrackBoneNames.Num(); TrackIdx++)
		{
			FRawAnimSequenceTrack& RawTrack = DestSeq->RawAnimData(TrackIdx);
			RawTrack.PosKeys.Add(DestSeq->NumFrames);
			RawTrack.RotKeys.Add(DestSeq->NumFrames);
			RawTrack.KeyTimes.Add(DestSeq->NumFrames);

			// Find the source track for this one in the AnimSet
			INT SourceTrackIdx = TrackMap( TrackIdx );
			check(SourceTrackIdx >= 0 && SourceTrackIdx < NumPSATracks);

			for(INT KeyIdx = 0; KeyIdx < DestSeq->NumFrames; KeyIdx++)
			{
				INT SrcKeyIdx = ((PSASeqInfo.FirstRawFrame + KeyIdx) * NumPSATracks) + SourceTrackIdx;
				check( SrcKeyIdx < RawAnimKeys.Num() );

				VQuatAnimKey& RawSrcKey = RawAnimKeys(SrcKeyIdx);

				RawTrack.PosKeys(KeyIdx) = RawSrcKey.Position;
				RawTrack.RotKeys(KeyIdx) = RawSrcKey.Orientation;
				RawTrack.KeyTimes(KeyIdx) = ((FLOAT)KeyIdx/(FLOAT)DestSeq->NumFrames) * DestSeq->SequenceLength;
			}
		}

		// Remove any redundant duplicate frames.
		DestSeq->CompressRawAnimData();

		// Detach loader - so any future calls to Load will not clobber the new data in the LazyArray
		DestSeq->RawAnimData.Detach();
	}
}
#endif
