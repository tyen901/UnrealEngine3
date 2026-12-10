/*=============================================================================
	UnAnimSequence.cpp: Animation sequence storage and bone track sampling.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "AnimationCompression.h"
#include "AnimationEncodingFormat.h"
#include "AnimationUtils.h"

IMPLEMENT_CLASS(UAnimSequence)

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
namespace
{
struct FTrackSamplingPosition
{
	INT Key0;
	INT Key1;
	FLOAT Alpha;
};

constexpr INT CompressedTrackOffsetCount = 4;
constexpr INT RotationRangeComponentCount = 6;

struct FRotationPacking
{
	INT ComponentSize;
	INT ComponentCount;
};

const FRotationPacking GRotationPacking[] = {
	{sizeof(FLOAT),4},
	{sizeof(FLOAT),3},
	{sizeof(WORD),3},
	{sizeof(DWORD),1},
	{sizeof(DWORD),1},
	{sizeof(DWORD),1},
};

FTrackSamplingPosition TrackPosition(INT NumKeys, FLOAT Length, FLOAT Time, UBOOL bLooping)
{
	if (NumKeys <= 1 || Time <= 0.f)
	{
		return {0,0,0.f};
	}
	if (Time >= Length)
	{
		const INT Key = bLooping ? 0 : NumKeys - 1;
		return {Key,Key,0.f};
	}

	const FLOAT KeyPosition = Time / (Length / FLOAT(bLooping ? NumKeys : NumKeys - 1));
	const INT Key0 = Min(appTrunc(KeyPosition),NumKeys - 1);
	const INT NextKey = Key0 + 1;
	const INT Key1 = NextKey == NumKeys ? (bLooping ? 0 : Key0) : NextKey;
	return {Key0,Key1,KeyPosition - appFloor(KeyPosition)};
}

template<class T>
T ReadPacked(const BYTE* Data)
{
	T Value;
	appMemcpy(&Value,Data,sizeof(T));
	return Value;
}

template<class TPacked>
FQuat UnpackRotation(const BYTE* Key)
{
	FQuat Rotation;
	ReadPacked<TPacked>(Key).ToQuat(Rotation);
	return Rotation;
}

FQuat ReadRotation(const BYTE* Stream, INT NumKeys, BYTE Format, INT KeyIndex)
{
	if (NumKeys == 1)
	{
		return UnpackRotation<FQuatFloat96NoW>(Stream);
	}
	if (!NumKeys)
	{
		return FQuat::Identity;
	}

	const INT RangeSize = RotationRangeComponentCount * sizeof(FLOAT);
	const FRotationPacking& Packing = GRotationPacking[Format];
	const BYTE* Key = Stream + RangeSize + KeyIndex * Packing.ComponentSize * Packing.ComponentCount;
	switch (Format)
	{
	case ACF_None: return ReadPacked<FQuat>(Key);
	case ACF_Float96NoW: return UnpackRotation<FQuatFloat96NoW>(Key);
	case ACF_Fixed48NoW: return UnpackRotation<FQuatFixed48NoW>(Key);
	case ACF_Fixed32NoW: return UnpackRotation<FQuatFixed32NoW>(Key);
	case ACF_Float32NoW: return UnpackRotation<FQuatFloat32NoW>(Key);
	case ACF_IntervalFixed32NoW:
	{
		FLOAT Ranges[RotationRangeComponentCount];
		appMemcpy(Ranges,Stream,sizeof(Ranges));
		FQuat Rotation;
		ReadPacked<FQuatIntervalFixed32NoW>(Key).ToQuat(Rotation,Ranges,Ranges+3);
		return Rotation;
	}
	}
	appErrorf(TEXT("Unsupported retail animation rotation format: %u"),Format);
	return FQuat::Identity;
}

FQuat BlendTrackRotation(const FQuat& A,const FQuat& B,FLOAT Alpha)
{
	const FLOAT AWeight = (A | B) < 0.f ? Alpha - 1.f : 1.f - Alpha;
	FQuat Result(
		A.X*AWeight + B.X*Alpha,
		A.Y*AWeight + B.Y*Alpha,
		A.Z*AWeight + B.Z*Alpha,
		A.W*AWeight + B.W*Alpha);
	Result.Normalize();
	return Result;
}

void SwapComponents(BYTE* Data, INT NumComponents, INT ComponentSize)
{
	for (INT Index = 0; Index < NumComponents; ++Index, Data += ComponentSize)
	{
		for (INT Byte = 0; Byte < ComponentSize / 2; ++Byte)
		{
			Exchange(Data[Byte],Data[ComponentSize - Byte - 1]);
		}
	}
}

void ProcessCompressedTrackStream(TArray<BYTE>& Stream, const TArray<INT>& Offsets, BYTE Format, UBOOL bSwapBytes)
{
	if (Offsets.Num() % CompressedTrackOffsetCount || Format >= ARRAY_COUNT(GRotationPacking))
	{
		appErrorf(TEXT("Invalid retail animation track table (rotation format %u)"),Format);
	}
	for (INT Index = 0; Index < Offsets.Num(); Index += CompressedTrackOffsetCount)
	{
		const INT TranslationOffset = Offsets(Index);
		const INT TranslationKeys = Offsets(Index+1);
		const INT RotationOffset = Offsets(Index+2);
		const INT RotationKeys = Offsets(Index+3);
		const FRotationPacking Packing = RotationKeys > 1 ? GRotationPacking[Format] : GRotationPacking[ACF_Float96NoW];
		const INT RangeSize = RotationKeys > 1 ? RotationRangeComponentCount * sizeof(FLOAT) : 0;
		if (TranslationOffset < 0 || TranslationKeys < 1 || RotationOffset < 0 || RotationKeys < 1 ||
			QWORD(TranslationOffset) + QWORD(TranslationKeys)*sizeof(FVector) > QWORD(Stream.Num()) ||
			QWORD(RotationOffset) + RangeSize + QWORD(RotationKeys)*Packing.ComponentSize*Packing.ComponentCount > QWORD(Stream.Num()))
		{
			appErrorf(TEXT("Retail animation track %d points outside its compressed stream"),Index / CompressedTrackOffsetCount);
		}
		if (bSwapBytes)
		{
			if (TranslationKeys)
			{
				SwapComponents(Stream.GetData()+TranslationOffset,TranslationKeys*3,sizeof(FLOAT));
			}
			if (RotationKeys)
			{
				BYTE* Rotation = Stream.GetData() + RotationOffset;
				if (RangeSize)
				{
					SwapComponents(Rotation,RotationRangeComponentCount,sizeof(FLOAT));
				}
				SwapComponents(Rotation + RangeSize,RotationKeys*Packing.ComponentCount,Packing.ComponentSize);
			}
		}
	}
}
}

namespace UE3::RetailEngine
{
UClass* StaticClassAnimSequence()
{
	return UAnimSequence::StaticClass();
}
}

static_assert(sizeof(FRawAnimSequenceTrack) == 0x24);
static_assert(offsetof(FRawAnimSequenceTrack,KeyTimes) == 0x18);
static_assert(sizeof(UAnimSequence) == 0xb4);
static_assert(offsetof(UAnimSequence,Notifies) == 0x44);
static_assert(offsetof(UAnimSequence,SequenceLength) == 0x50);
static_assert(offsetof(UAnimSequence,RawAnimData) == 0x60);
static_assert(offsetof(UAnimSequence,CompressedTrackOffsets) == 0x8c);
static_assert(offsetof(UAnimSequence,CompressedByteStream) == 0x98);
static_assert(offsetof(UAnimSequence,CompressedOffsetPtr) == 0xa4);
static_assert(offsetof(UAnimSequence,CompressedStreamPtr) == 0xa8);

#if UE3_RETAIL_TD
UBOOL UAnimSequence::DecodeCompressedRawTracks(TArray<FRawAnimSequenceTrack>& Tracks) const
{
	check(!Tracks.Num());
	if (!CompressedTrackOffsets.Num())
		return !CompressedByteStream.Num();
	if (!CompressedByteStream.Num())
		return FALSE;

	const BYTE* Stream = CompressedByteStream.GetData();
	const INT TrackCount = CompressedTrackOffsets.Num() / CompressedTrackOffsetCount;
	Tracks.AddZeroed(TrackCount);
	for (INT I = 0; I < TrackCount; ++I)
	{
		const INT* Offsets = CompressedTrackOffsets.GetData() + I * CompressedTrackOffsetCount;
		FRawAnimSequenceTrack& Track = Tracks(I);
		const INT Positions = Offsets[1];
		const INT Rotations = Offsets[3];
		Track.PosKeys.Add(Positions);
		Track.RotKeys.Add(Rotations);
		for (INT Key = 0; Key < Positions; ++Key)
			Track.PosKeys(Key) = ReadPacked<FVector>(Stream + Offsets[0] + Key * sizeof(FVector));
		for (INT Key = 0; Key < Rotations; ++Key)
			Track.RotKeys(Key) = ReadRotation(Stream + Offsets[2], Rotations, RotationCompressionFormat, Key);

		// Retail's stream is constant-rate. Keep each channel's own sample count,
		// with the last editable key coinciding with the non-looping endpoint.
		const INT Times = Max(Positions, Rotations);
		Track.KeyTimes.Add(Times);
		const FLOAT Interval = Times > 1 ? SequenceLength / FLOAT(Times - 1) : 0.f;
		for (INT Key = 0; Key < Times; ++Key)
			Track.KeyTimes(Key) = Key == Times - 1 && Times > 1 ? SequenceLength : Key * Interval;
	}
	return TRUE;
}
#endif

UBOOL UAnimSequence::CropRawAnimData(FLOAT CurrentTime, UBOOL bFromStart)
{
	if ((GetOutermost()->PackageFlags & PKG_Cooked) || RawAnimData.Num() == 0 ||
		CurrentTime <= 0.f || CurrentTime >= SequenceLength)
	{
		return FALSE;
	}

	const FLOAT NewLength = bFromStart ? SequenceLength - CurrentTime : CurrentTime;
	const INT NewFrames = appFloor((NewLength / SequenceLength) * NumFrames);
	for (INT TrackIndex = 0; TrackIndex < RawAnimData.Num(); ++TrackIndex)
	{
		FRawAnimSequenceTrack& Track = RawAnimData(TrackIndex);
		const INT KeyCount = Max(Track.KeyTimes.Num(), Max(Track.PosKeys.Num(), Track.RotKeys.Num()));
		if (KeyCount <= 1)
			continue;
		check(Track.KeyTimes.Num() == KeyCount);

		const FLOAT KeyInterval = Track.KeyTimes(1) - Track.KeyTimes(0);
		const INT Cut = Clamp(appCeil(CurrentTime / KeyInterval), 1, KeyCount - 1);
		const INT First = bFromStart ? 0 : Cut;
		const INT Count = bFromStart ? Cut : KeyCount - Cut;
		if (Track.PosKeys.Num() > 1)
			Track.PosKeys.Remove(First, Count);
		if (Track.RotKeys.Num() > 1)
			Track.RotKeys.Remove(First, Count);
		Track.KeyTimes.Remove(First, Count);
		for (INT KeyIndex = 0; KeyIndex < Track.KeyTimes.Num(); ++KeyIndex)
		{
			Track.KeyTimes(KeyIndex) = (FLOAT(KeyIndex) / Track.KeyTimes.Num()) * NewLength;
		}
	}
	SequenceLength = NewLength;
	NumFrames = NewFrames;
	MarkPackageDirty();
	return TRUE;
}

#if !FINAL_RELEASE
void GatherAnimSequenceStats(FOutputDevice& Ar)
{
	Ar.Logf(TEXT(" %60s %s %s"), TEXT("Sequence Name"), TEXT("NTT/NRT NT1/NR1"), TEXT("TotTrnKys TotRotKys"));
	INT TotalTracks = 0;
	INT TotalSingleTranslations = 0;
	INT TotalSingleRotations = 0;
	for (TObjectIterator<UAnimSequence> It; It; ++It)
	{
		const UAnimSequence& Sequence = **It;
		const TArray<INT>& Offsets = Sequence.CompressedTrackOffsets;
		const INT Tracks = Offsets.Num() / CompressedTrackOffsetCount;
		INT SingleTranslations = 0;
		INT SingleRotations = 0;
		INT TranslationKeys = 0;
		INT RotationKeys = 0;
		for (INT Track = 0; Track < Tracks; ++Track)
		{
			const INT TranslationCount = Offsets(Track * CompressedTrackOffsetCount + 1);
			const INT RotationCount = Offsets(Track * CompressedTrackOffsetCount + 3);
			TranslationKeys += TranslationCount;
			RotationKeys += RotationCount;
			SingleTranslations += TranslationCount == 1;
			SingleRotations += RotationCount == 1;
		}
		Ar.Logf(TEXT(" %60s % 3i/%3i %3i/%3i % 10i %10i"),
			*Sequence.SequenceName.ToString(), Tracks, Tracks, SingleTranslations,
			SingleRotations, TranslationKeys, RotationKeys);
		TotalTracks += Tracks;
		TotalSingleTranslations += SingleTranslations;
		TotalSingleRotations += SingleRotations;
	}
	Ar.Logf(TEXT("======================================================================"));
	Ar.Logf(TEXT("Total Num Tracks: %i trans, %i rot, %i trans1, %i rot1"),
		TotalTracks, TotalTracks, TotalSingleTranslations, TotalSingleRotations);
}
#endif // !FINAL_RELEASE
#endif

IMPLEMENT_COMPARE_CONSTREF( FAnimNotifyEvent, UnSkeletalAnim, 
{
	if		(A.Time > B.Time)	return 1;
	else if	(A.Time < B.Time)	return -1;
	else						return 0;
} 
)

void UAnimSequence::SortNotifies()
{
	Sort<USE_COMPARE_CONSTREF(FAnimNotifyEvent,UnSkeletalAnim)>(Notifies.GetData(),Notifies.Num());
}

INT UAnimSequence::GetResourceSize()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	return GetApproxCompressedSize();
#else
	if (GExclusiveResourceSizeMode)
	{
		// Sizes below are fully covered by the count serializer used when determining Num
		return 0;
	}
	else
	{
		const INT ResourceSize = CompressedTrackOffsets.Num() == 0 ? GetApproxRawSize() : GetApproxCompressedSize();
		return ResourceSize;
	}
#endif
}

INT UAnimSequence::GetApproxRawSize() const
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	INT Total = sizeof(FRawAnimSequenceTrack)*RawAnimData.Num();
	for (INT Index = 0; Index < RawAnimData.Num(); ++Index)
	{
		const FRawAnimSequenceTrack& Track = RawAnimData(Index);
		Total += sizeof(FVector)*Track.PosKeys.Num() + sizeof(FQuat)*Track.RotKeys.Num() + sizeof(FLOAT)*Track.KeyTimes.Num();
	}
	return Total;
#else
	INT Total = sizeof(FRawAnimSequenceTrack) * RawAnimationData.Num();
	for (INT i=0;i<RawAnimationData.Num();++i)
	{
		const FRawAnimSequenceTrack& RawTrack = RawAnimationData(i);
		Total +=
			sizeof( FVector ) * RawTrack.PosKeys.Num() +
			sizeof( FQuat ) * RawTrack.RotKeys.Num();
	}
	return Total;
#endif
}

INT UAnimSequence::GetApproxCompressedSize() const
{
	const INT Total = sizeof(INT)*CompressedTrackOffsets.Num() + CompressedByteStream.Num();
	return Total;
}

void UAnimSequence::Serialize(FArchive& Ar)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	Super::Serialize(Ar);

	if (Ar.IsLoading())
	{
		INT NumBytes = 0;
		Ar << NumBytes;
		if (NumBytes < 0)
		{
			appErrorf(TEXT("Invalid byte count %d in retail animation %s"),NumBytes,*GetPathName());
		}
		CompressedByteStream.Empty(NumBytes);
		CompressedByteStream.Add(NumBytes);
		Ar.Serialize(CompressedByteStream.GetData(),NumBytes);
		ProcessCompressedTrackStream(CompressedByteStream,CompressedTrackOffsets,RotationCompressionFormat,Ar.ForceByteSwapping());
		CompressedOffsetPtr = CompressedTrackOffsets.GetData();
		CompressedStreamPtr = CompressedByteStream.GetData();
	}
	else if (Ar.IsSaving() || Ar.IsCountingMemory())
	{
		INT NumBytes = CompressedByteStream.Num();
		Ar << NumBytes;
		if (Ar.ForceByteSwapping())
		{
			TArray<BYTE> Swapped = CompressedByteStream;
			ProcessCompressedTrackStream(Swapped,CompressedTrackOffsets,RotationCompressionFormat,TRUE);
			Ar.Serialize(Swapped.GetData(),NumBytes);
		}
		else
		{
			Ar.Serialize(CompressedByteStream.GetData(),NumBytes);
		}
		CompressedByteStream.CountBytes(Ar);
	}
#else
	Super::Serialize(Ar);
	//@compatibility:
	if( Ar.Ver() < VER_NATIVE_RAWANIMDATA_SERIALIZATION )
	{
		// Deprecated old serialization. Copy the script serialized array over to the new
		// property. Sadly there is no good way to change from script to native serialization
		// in a straightforward way without introducing a new property.
		RawAnimationData = RawAnimData_DEPRECATED;
		RawAnimData_DEPRECATED.Empty();
	}
	else
	{
		Ar << RawAnimationData;
	}

	if ( Ar.IsLoading() )
	{
		// Serialize the compressed byte stream from the archive to the buffer.
		INT NumBytes;
		Ar << NumBytes;

		TArray<BYTE> SerializedData;
		SerializedData.Empty( NumBytes );
		SerializedData.Add( NumBytes );
		Ar.Serialize( SerializedData.GetData(), NumBytes );

		// Swap the buffer into the byte stream.
		FMemoryReader MemoryReader( SerializedData, TRUE );
		MemoryReader.SetByteSwapping( Ar.ForceByteSwapping() );

		// we must know the proper codecs to use
		AnimationFormat_SetInterfaceLinks(*this);

		// and then use the codecs to byte swap
		check( RotationCodec != NULL );
		((AnimationEncodingFormat*)RotationCodec)->ByteSwapIn(*this, MemoryReader, Ar.Ver());
	}
	else if( Ar.IsSaving() || Ar.IsCountingMemory() )
	{
		// Swap the byte stream into a buffer.
		TArray<BYTE> SerializedData;

		// we must know the proper codecs to use
		AnimationFormat_SetInterfaceLinks(*this);

		// and then use the codecs to byte swap
		check( RotationCodec != NULL );
		((AnimationEncodingFormat*)RotationCodec)->ByteSwapOut(*this, SerializedData, Ar.ForceByteSwapping());

		// Make sure the entire byte stream was serialized.
		check( CompressedByteStream.Num() == SerializedData.Num() );

		// Serialize the buffer to archive.
		INT Num = SerializedData.Num();
		Ar << Num;
		Ar.Serialize( SerializedData.GetData(), SerializedData.Num() );

		// Count compressed data.
		Ar.CountBytes( SerializedData.Num(), SerializedData.Num() );
	}
#endif
}

void UAnimSequence::StripData(UE3::EPlatformType PlatformsToKeep, UBOOL bStripLargeEditorData)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	Super::StripData(PlatformsToKeep,bStripLargeEditorData);
	if (!(PlatformsToKeep & ~UE3::PLATFORM_Stripped))
	{
		RawAnimData.Empty();
		TranslationData.Empty();
		RotationData.Empty();
	}
#else
	Super::StripData(PlatformsToKeep, bStripLargeEditorData); 

#if WITH_EDITORONLY_DATA
	// if we aren't keeping any non-stripped platforms, we can toss the data
	if (!(PlatformsToKeep & ~UE3::PLATFORM_Stripped))
	{
		// Remove raw animation data.
		for( INT TrackIndex = 0 ; TrackIndex < RawAnimationData.Num() ; ++TrackIndex )
		{
			FRawAnimSequenceTrack& RawTrack = RawAnimationData(TrackIndex);
			RawTrack.PosKeys.Empty();
			RawTrack.RotKeys.Empty();
		}
		RawAnimationData.Empty();

		// Remove any key-reduced data.
		TranslationData.Empty();
		RotationData.Empty();

		// Remove raw animation data.
		for(INT TrackIndex = 0; TrackIndex < AdditiveBasePose.Num(); ++TrackIndex)
		{
			FRawAnimSequenceTrack& BasePoseTrack = AdditiveBasePose(TrackIndex);
			BasePoseTrack.PosKeys.Empty();
			BasePoseTrack.RotKeys.Empty();
		}
		AdditiveBasePose.Empty();
	}
#endif // WITH_EDITORONLY_DATA
#endif
}

void UAnimSequence::PreSave()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (GIsCooking)
	{
		CompressionScheme = NULL;
	}
#else
#if WITH_EDITORONLY_DATA
	// UAnimSequence::CompressionScheme is editoronly, but animations could be compressed during cook
	// via PostLoad; so, clear the reference before saving in the cooker,
	if ( GIsCooking )
	{
		CompressionScheme = NULL;
	}
#endif // WITH_EDITORONLY_DATA
#endif
}

void UAnimSequence::PostLoad()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	Super::PostLoad();
	SortNotifies();
	if (GIsGame && !GIsEditor && RawAnimData.Num() > 0 && CompressedTrackOffsets.Num() > 0)
	{
		RawAnimData.Empty();
	}
	// The cooked PC stream owns the backing storage used by the matcher.
	CompressedOffsetPtr = CompressedTrackOffsets.GetData();
	CompressedStreamPtr = CompressedByteStream.GetData();
#else
	UBOOL bMarkDirty = FALSE;
	Super::PostLoad();

	// Convert to new base pose for additive animations if needed
	if( bIsAdditive && GetLinkerVersion() < VER_NEW_BASE_POSE_ADDITIVE_ANIM_FORMAT )
	{
		if( AdditiveRefPose_DEPRECATED.Num() > 0 && AdditiveBasePose.Num() == 0 )
		{
			AdditiveBasePose.AddZeroed( AdditiveRefPose_DEPRECATED.Num() );
			for(INT TrackIndex = 0; TrackIndex < AdditiveBasePose.Num(); ++TrackIndex)
			{
				FRawAnimSequenceTrack& BasePoseTrack = AdditiveBasePose(TrackIndex);
				BasePoseTrack.PosKeys.AddItem( AdditiveRefPose_DEPRECATED(TrackIndex).GetTranslation() );
				BasePoseTrack.RotKeys.AddItem( AdditiveRefPose_DEPRECATED(TrackIndex).GetRotation() );
			}

			AdditiveRefPose_DEPRECATED.Empty();
			bMarkDirty = TRUE;
		}
	}

	// Fix bad additive base pose data
	if( bIsAdditive && GIsEditor && GetLinkerVersion() < VER_FIXED_BAD_ADDITIVE_DATA )
	{
		UAnimSet* AnimSet = GetAnimSet();

		// Make sure AdditiveBasePose matches RawAnimationData length.
		if( AdditiveBasePose.Num() != RawAnimationData.Num() )
		{
			const INT NumAdditiveBasePose = AdditiveBasePose.Num();
			const INT NumRawAnimationData = RawAnimationData.Num();
			debugf(TEXT("Detected bad AdditiveBasePose Length (%d vs %d) for animation %s in AnimSet %s"), AdditiveBasePose.Num(), RawAnimationData.Num(), *SequenceName.ToString(), *AnimSet->GetFName().ToString());
			if( NumAdditiveBasePose > NumRawAnimationData )
			{
				AdditiveBasePose.Remove(NumRawAnimationData, NumAdditiveBasePose - NumRawAnimationData);
				AdditiveBasePose.Shrink();
				check( AdditiveBasePose.Num() == RawAnimationData.Num() );
			}
			else
			{
				FRawAnimSequenceTrack BasePoseTrack;
				BasePoseTrack.PosKeys.AddItem( FVector::ZeroVector );
				BasePoseTrack.RotKeys.AddItem( FQuat::Identity );

				for(INT i=0; i<(NumRawAnimationData-NumAdditiveBasePose); i++)
				{
					AdditiveBasePose.AddItem(BasePoseTrack);
				}
				check( AdditiveBasePose.Num() == RawAnimationData.Num() );
			}

			bMarkDirty = TRUE;
		}
	}

	// If RAW animation data exists, and needs to be recompressed, do so.
	if( GIsEditor && GetLinkerVersion() < VER_FIXED_MALFORMED_RAW_ANIM_DATA && RawAnimationData.Num() > 0 )
	{
		// Recompress Raw Animation data w/ lossless compression.
		// If some keys have been removed, then recompress animsequence with its original compression algorithm
		CompressRawAnimData();
	}

	// Convert AnimSequences BoneControlModifiers to AnimMetadata system
	if( GetLinkerVersion() < VER_ADDED_ANIM_METADATA_FIXED_QUATERROR && BoneControlModifiers_DEPRECATED.Num() > 0 )
	{
		for(INT ModifierIndex=0; ModifierIndex<BoneControlModifiers_DEPRECATED.Num(); ModifierIndex++)
		{
			FSkelControlModifier& Modifier = BoneControlModifiers_DEPRECATED(ModifierIndex);
			if( Modifier.Modifiers.Num() > 0 )
			{
				UAnimMetaData_SkelControlKeyFrame* MetadataObject = ConstructObject<UAnimMetaData_SkelControlKeyFrame>(UAnimMetaData_SkelControlKeyFrame::StaticClass(), this);
				this->MetaData.AddItem(MetadataObject);

				MetadataObject->SkelControlNameList.AddItem(Modifier.SkelControlName);
				MetadataObject->KeyFrames = Modifier.Modifiers;

				bMarkDirty = TRUE;
				warnf( TEXT("Converted BoneControlModifier to AnimMetaData_SkelControlKeyFrame (%s) for sequence %s (%s)"), *Modifier.SkelControlName.ToString(), *SequenceName.ToString(), (GetOuter() ? *GetOuter()->GetFullName() : *GetFullName()) );
			}
		}
	}

	// Fix up 'Bake and Prune' animations where their num frames doesn't match NumKeys.
#if !CONSOLE && !FINAL_RELEASE
	if( bIsAdditive && GetLinkerVersion() < VER_FIX_BAKEANDPRUNE_NUMFRAMES )
	{
		for(INT i=0; i<RawAnimationData.Num(); i++)
		{
			const INT NumPosKeys = RawAnimationData(i).PosKeys.Num();
			const INT NumRotKeys = RawAnimationData(i).RotKeys.Num();

			if( NumPosKeys > 1 || NumRotKeys > 1 )
			{
				if( (NumPosKeys != 1 && NumPosKeys != NumFrames) || (NumRotKeys != 1 && NumRotKeys != NumFrames) )
				{
					UPackage* AnimSeqPackage = GetOutermost();
					warnf(TEXT("Found animation (%s, %s, %s) where NumFrames doesn't match NumKeys!! NumFrames: %i, NumPosKeys: %i, NumRotKeys: %i"), 
						*SequenceName.ToString(), *GetAnimSet()->GetFName().ToString(), *AnimSeqPackage->GetFName().ToString(), NumFrames, NumPosKeys, NumRotKeys);

					// If saved into a level, then we know it was baked and pruned, so we just fix up NumFrames in that case
					if( AnimSeqPackage->ContainsMap() )
					{
						NumFrames = (NumPosKeys >= NumRotKeys) ? NumPosKeys : NumRotKeys;
						warnf(TEXT("Was detected as a Bake and Prune error, fixing up! NumFrames: %d"), NumFrames);
						bMarkDirty = TRUE;
					}
				}
				break;
			}
		}
	}
#endif

	// Fix up any bad notifies...
	for (INT NotifyIdx = 0; NotifyIdx < Notifies.Num(); NotifyIdx++)
	{
		FAnimNotifyEvent& CurrNotify = Notifies(NotifyIdx);
		if (CurrNotify.Notify != NULL)
		{
			if (CurrNotify.Notify->GetOuter() != this)
			{
				warnf(NAME_Error, TEXT("*** Found bad AnimNotify in %s : %s"), 
					*(GetPathName()), *(CurrNotify.Notify->GetFullName()));
				CurrNotify.Notify->Rename(NULL, this, REN_ForceNoResetLoaders|REN_DoNotDirty);
			}
		}
	}

	// Ensure notifies are sorted.
	SortNotifies();

	// Removing bad animations which contain no data from sets.
	if( GetLinkerVersion() < VER_REMOVE_BAD_ANIMSEQ 
		&& RawAnimationData.Num() == 0 
		&& CompressedTrackOffsets.Num() == 0 )
	{
#if !CONSOLE
		warnf( TEXT("Removing bad AnimSequence (%s) from %s."), *SequenceName.ToString(), (GetOuter() ? *GetOuter()->GetFullName() : *GetFullName()) );
		UAnimSet* ParentSet = GetAnimSet();
		check( ParentSet );

		// Mark package dirty for resave
		bMarkDirty = TRUE;
#endif
	}
	// No animation data is found. Warn - this should check before we check CompressedTrackOffsets size
	// Otherwise, we'll see empty data set crashing game due to no CompressedTrackOffsets
	// You can't check RawAnimationData size since it gets removed during cooking
	else if ( NumFrames == 0 )
	{
		warnf( TEXT("No animation data exists for sequence %s (%s)"), *SequenceName.ToString(), (GetOuter() ? *GetOuter()->GetFullName() : *GetFullName()) );
#if !CONSOLE
		if( GIsEditor )
		{
			warnf( TEXT("Removing bad AnimSequence (%s) from %s."), *SequenceName.ToString(), (GetOuter() ? *GetOuter()->GetFullName() : *GetFullName()) );
			UAnimSet* ParentSet = GetAnimSet();
			ParentSet->RemoveAnimSequenceFromAnimSet(this);

			// Mark package dirty for resave
			bMarkDirty = TRUE;
		}
#endif
	}
	// Raw data exists, but missing compress animation data
	else if( CompressedTrackOffsets.Num() == 0 )
	{
#if CONSOLE
		// Never compress on consoles.
		appErrorf( TEXT("No animation compression exists for sequence %s (%s)"), *SequenceName.ToString(), (GetOuter() ? *GetOuter()->GetFullName() : *GetFullName()) );
#else
		warnf( TEXT("No animation compression exists for sequence %s (%s)"), *SequenceName.ToString(), (GetOuter() ? *GetOuter()->GetFullName() : *GetFullName()) );
		// No animation compression, recompress using default settings.
		FAnimationUtils::CompressAnimSequence(this, NULL, FALSE, FALSE);
#endif // CONSOLE
	}

	static UBOOL ForcedRecompressionSetting = FAnimationUtils::GetForcedRecompressionSetting();

	// Recompress the animation if it was encoded with an old package set
	// or we are being forced to do so
	if (EncodingPkgVersion != CURRENT_ANIMATION_ENCODING_PACKAGE_VERSION ||
		ForcedRecompressionSetting)
	{
#if CONSOLE
		if (EncodingPkgVersion != CURRENT_ANIMATION_ENCODING_PACKAGE_VERSION)
		{
			// Never compress on consoles.
			appErrorf( TEXT("Animation compression method out of date for sequence %s"), *SequenceName.ToString() );
			CompressedTrackOffsets.Empty(0);
			CompressedByteStream.Empty(0);
		}
#else
		FAnimationUtils::CompressAnimSequence(this, NULL, TRUE, FALSE);
#endif // CONSOLE
	}

	// If we're in the game and compressed animation data exists, whack the raw data.
	if( GIsGame && !GIsEditor )
	{
		if( RawAnimationData.Num() > 0  && CompressedTrackOffsets.Num() > 0 )
		{
#if CONSOLE
			// Don't do this on consoles; raw animation data should have been stripped during cook!
			appErrorf( TEXT("Cooker did not strip raw animation from sequence %s"), *SequenceName.ToString() );
#else
			// Remove raw animation data.
			for ( INT TrackIndex = 0 ; TrackIndex < RawAnimationData.Num() ; ++TrackIndex )
			{
				FRawAnimSequenceTrack& RawTrack = RawAnimationData(TrackIndex);
				RawTrack.PosKeys.Empty();
				RawTrack.RotKeys.Empty();
			}
			
			RawAnimationData.Empty();
#endif // CONSOLE
		}

		// Remove raw animation data for additive base pose.
		if( AdditiveBasePose.Num() > 0 )
		{
			for(INT TrackIndex = 0; TrackIndex < AdditiveBasePose.Num(); ++TrackIndex)
			{
				FRawAnimSequenceTrack& BasePoseTrack = AdditiveBasePose(TrackIndex);
				BasePoseTrack.PosKeys.Empty();
				BasePoseTrack.RotKeys.Empty();
			}
			AdditiveBasePose.Empty();
		}
	}

#if WITH_EDITORONLY_DATA
	// swap out the deprecated revert to raw compression scheme with a least destructive compression scheme
	if (GIsEditor && GetAnimSet() && CompressionScheme && CompressionScheme->IsA(UDEPRECATED_AnimationCompressionAlgorithm_RevertToRaw::StaticClass()))
	{
		UAnimSet* AnimSet = GetAnimSet();
		warnf(TEXT("AnimSequence %s (%s) uses the deprecated revert to RAW compression scheme. Using least destructive compression scheme instead"), *GetName(), *AnimSet->GetFullName());
		USkeletalMesh* DefaultSkeletalMesh = LoadObject<USkeletalMesh>(NULL, *AnimSet->BestRatioSkelMeshName.ToString(), NULL, LOAD_None, NULL);
		UAnimationCompressionAlgorithm* NewAlgorithm = ConstructObject<UAnimationCompressionAlgorithm>( UAnimationCompressionAlgorithm_LeastDestructive::StaticClass() );
		NewAlgorithm->Reduce(this, DefaultSkeletalMesh, FALSE);
	}

	// assume that the sequence was last compressed w/ the AnimSets current bAnimRotationOnly value
	if (GIsEditor && GetAnimSet() && (GetLinkerVersion() < VER_ANIM_SEQ_TRANSLATION_STATE))
	{
		bWasCompressedWithoutTranslations = GetAnimSet()->bAnimRotationOnly;
	}
#endif // WITH_EDITORONLY_DATA

	// setup the Codec interfaces
	AnimationFormat_SetInterfaceLinks(*this);

	// verify if it has valid curve keys. If not remove it. We don't have to save it. 
	for (INT I=0; I<CurveData.Num(); ++I)
	{
		// if not valid curve track remove this
		if (CurveData(I).IsValidCurveTrack() == FALSE)
		{
			// remove the item, no reason to have it
			CurveData.Remove(I);
			bMarkDirty = TRUE;
			--I;
		}
		else
		{
			bMarkDirty = CurveData(I).CompressCurveWeights() || bMarkDirty;
		}
	}

	if( bMarkDirty && (GIsRunning || GIsUCC) )
	{
		MarkPackageDirty();
	}

	if( GIsGame && !GIsEditor )
	{
		// this probably will not show newly created animations in PIE but will show them in the game once they have been saved off
		INC_DWORD_STAT_BY( STAT_AnimationMemory, GetResourceSize() );
	}
#endif
}

void UAnimSequence::BeginDestroy()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	Super::BeginDestroy();
	CompressedOffsetPtr = NULL;
	CompressedStreamPtr = NULL;
#else
	Super::BeginDestroy();

	// clear any active codec links
	RotationCodec = NULL;
	TranslationCodec = NULL;

	if( GIsGame && !GIsEditor )
	{
		DEC_DWORD_STAT_BY( STAT_AnimationMemory, GetResourceSize() );
	}
#endif
}

void UAnimSequence::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (!IsTemplate())
	{
#if UE3_RETAIL_TD
		if (PropertyChangedEvent.Property == FindFieldChecked<UArrayProperty>(StaticClass(), TEXT("RawAnimData")) && !RebuildCompressedRawTracks())
			warnf(NAME_Error, TEXT("Invalid editable animation tracks on %s"), *GetPathName());
#elif !defined(UE3_RETAIL_NATIVE_LOOKUP)
		FixUpBadAnimNotifiers();
#endif
		MarkPackageDirty();
	}
}

void UAnimSequence::FixUpBadAnimNotifiers()
{
	// iterate over all animnotifiers
	// if any animnotifier outer != current animsequence
	// then add to map
	for (INT I=0; I<Notifies.Num(); ++I)
	{
		if (Notifies(I).Notify)
		{
			if ( Notifies(I).Notify->GetOuter()!=this )
			{
				// fix animnotifiers
				Notifies(I).Notify = CastChecked<UAnimNotify>( UObject::StaticConstructObject(Notifies(I).Notify->GetClass(), this,NAME_None,0,Notifies(I).Notify) );
				MarkPackageDirty();
			}
			if (Notifies(I).Notify->GetArchetype()!=Notifies(I).Notify->GetClass()->GetDefaultObject())
			{
				Notifies(I).Notify->SetArchetype(Notifies(I).Notify->GetClass()->GetDefaultObject());
				MarkPackageDirty();
			}
		}
	}
}

void UAnimSequence::GetBoneAtom(FBoneAtom& OutAtom, INT TrackIndex, FLOAT Time, UBOOL bLooping, UBOOL bUseRawData, FCurveKeyArray* CurveKeys) const
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (!bUseRawData && CompressedOffsetPtr)
	{
		const INT* Track = CompressedOffsetPtr + TrackIndex * CompressedTrackOffsetCount;
		const INT NumTranslationKeys = Track[1];
		const INT NumRotationKeys = Track[3];
		const BYTE* Translation = CompressedStreamPtr + Track[0];
		const BYTE* Rotation = CompressedStreamPtr + Track[2];
		const FTrackSamplingPosition T = TrackPosition(NumTranslationKeys,SequenceLength,Time,bLooping);
		const FTrackSamplingPosition R = TrackPosition(NumRotationKeys,SequenceLength,Time,bLooping);
		const FVector T0 = ReadPacked<FVector>(Translation + T.Key0*sizeof(FVector));
		const FVector Position = T.Key0 == T.Key1 ? T0 :
			Lerp(T0,ReadPacked<FVector>(Translation + T.Key1*sizeof(FVector)),T.Alpha);
		const FQuat R0 = ReadRotation(Rotation,NumRotationKeys,RotationCompressionFormat,R.Key0);
		const FQuat Orientation = R.Key0 == R.Key1 ? R0 :
			BlendTrackRotation(R0,ReadRotation(Rotation,NumRotationKeys,RotationCompressionFormat,R.Key1),R.Alpha);
		OutAtom.SetComponents(Orientation,Position);
		return;
	}

	if (!RawAnimData.Num())
	{
		OutAtom.SetIdentity();
		return;
	}
	const FRawAnimSequenceTrack& Track = RawAnimData(TrackIndex);
	if (!Track.KeyTimes.Num() || !Track.PosKeys.Num() || !Track.RotKeys.Num())
	{
		OutAtom.SetIdentity();
		return;
	}
	const FTrackSamplingPosition T = TrackPosition(Track.PosKeys.Num(),SequenceLength,Time,bLooping);
	const FTrackSamplingPosition R = TrackPosition(Track.RotKeys.Num(),SequenceLength,Time,bLooping);
	const FVector& T0 = Track.PosKeys(T.Key0);
	const FQuat& R0 = Track.RotKeys(R.Key0);
	OutAtom.SetComponents(R.Key0 == R.Key1 ? R0 : BlendTrackRotation(R0,Track.RotKeys(R.Key1),R.Alpha),
		T.Key0 == T.Key1 ? T0 : Lerp(T0,Track.PosKeys(T.Key1),T.Alpha));
#else
	// If the caller didn't request that raw animation data be used . . .
	if ( !bUseRawData )
	{
		if ( CompressedTrackOffsets.Num() > 0 )
		{
			AnimationFormat_GetBoneAtom( OutAtom, *this, TrackIndex, Time, bLooping );
			if ( CurveKeys != NULL && CurveData.Num() >  0 )
			{
				GetCurveData(Time, bLooping, *CurveKeys);
			}

			return;
		}
	}

	//const FScopedTimer Timer( TEXT("Raw") );
	OutAtom.SetScale(1.f);

	// Bail out if the animation data doesn't exists (e.g. was stripped by the cooker).
	if ( RawAnimationData.Num() == 0 )
	{
		debugf( NAME_DevAnim, TEXT("UAnimSequence::GetBoneAtom : No anim data in AnimSequence!") );
		OutAtom.SetIdentity();
		return;
	}

	const FRawAnimSequenceTrack& RawTrack = RawAnimationData(TrackIndex);

	// Bail out (with rather wacky data) if data is empty for some reason.
	if( RawTrack.PosKeys.Num() == 0 || RawTrack.RotKeys.Num() == 0 )
	{
		debugf( NAME_DevAnim, TEXT("UAnimSequence::GetBoneAtom : No anim data in AnimSequence!") );
		OutAtom.SetIdentity();
		return;
	}

   	// Check for 1-frame, before-first-frame and after-last-frame cases.
	if( Time <= 0.f || NumFrames == 1 )
	{
		OutAtom.SetTranslation(RawTrack.PosKeys(0));
		OutAtom.SetRotation(RawTrack.RotKeys(0));

		if( CurveKeys != NULL && CurveData.Num() >  0 )
		{
			GetCurveData(0.0f, FALSE, *CurveKeys);
		}
		return;
	}

	const INT LastIndex		= NumFrames - 1;
	const INT LastPosIndex	= ::Min(LastIndex, RawTrack.PosKeys.Num()-1);
	const INT LastRotIndex	= ::Min(LastIndex, RawTrack.RotKeys.Num()-1);
	if( Time >= SequenceLength )
	{
		// If we're not looping, key n-1 is the final key.
		// If we're looping, key 0 is the final key.
		OutAtom.SetTranslation( RawTrack.PosKeys( bLooping ? 0 : LastPosIndex ) );
		OutAtom.SetRotation( RawTrack.RotKeys( bLooping ? 0 : LastRotIndex ) );
		return;
	}

	// This assumes that all keys are equally spaced (ie. won't work if we have dropped unimportant frames etc).
	// by default, for looping animation, the last frame has a duration, and interpolates back to the first one.
	const INT NumKeys = bLooping ? NumFrames : NumFrames - 1;
	const FLOAT KeyPos = ((FLOAT)NumKeys * Time) / SequenceLength;

// 	debugf(TEXT(" *  *  *  GetBoneAtom. Time: %f, KeyPos: %f"), Time, KeyPos);

	// Find the integer part (ensuring within range) and that gives us the 'starting' key index.
	const INT KeyIndex1 = Clamp<INT>( appFloor(KeyPos), 0, NumFrames-1 );  // @todo should be changed to appTrunc

	// The alpha (fractional part) is then just the remainder.
	const FLOAT Alpha = KeyPos - (FLOAT)KeyIndex1;

	INT KeyIndex2 = KeyIndex1 + 1;

	// If we have gone over the end, do different things in case of looping
	if( KeyIndex2 == NumFrames )
	{
		// If looping, interpolate between last and first frame
		if( bLooping )
		{
			KeyIndex2 = 0;
		}
		// If not looping - hold the last frame.
		else
		{
			KeyIndex2 = KeyIndex1;
		}
	}

	const INT PosKeyIndex1 = ::Min(KeyIndex1, RawTrack.PosKeys.Num()-1);
	const INT RotKeyIndex1 = ::Min(KeyIndex1, RawTrack.RotKeys.Num()-1);
	const INT PosKeyIndex2 = ::Min(KeyIndex2, RawTrack.PosKeys.Num()-1);
	const INT RotKeyIndex2 = ::Min(KeyIndex2, RawTrack.RotKeys.Num()-1);

// 	debugf(TEXT(" *  *  *  Position. PosKeyIndex1: %3d, PosKeyIndex2: %3d, Alpha: %f"), PosKeyIndex1, PosKeyIndex2, Alpha);
// 	debugf(TEXT(" *  *  *  Rotation. RotKeyIndex1: %3d, RotKeyIndex2: %3d, Alpha: %f"), RotKeyIndex1, RotKeyIndex2, Alpha);
	OutAtom.SetTranslation( Lerp(RawTrack.PosKeys(PosKeyIndex1), RawTrack.PosKeys(PosKeyIndex2), Alpha) );

#if !USE_SLERP
	// Fast linear quaternion interpolation.
	// To ensure the 'shortest route', we make sure the dot product between the two keys is positive.
	if( (RawTrack.RotKeys(RotKeyIndex1) | RawTrack.RotKeys(RotKeyIndex2)) < 0.f )
	{
		// To clarify the code here: a slight optimization of inverting the parametric variable as opposed to the quaternion.
		OutAtom.SetRotation(  (RawTrack.RotKeys(RotKeyIndex1) * (1.f-Alpha)) + (RawTrack.RotKeys(RotKeyIndex2) * -Alpha) );
	}
	else
	{
		OutAtom.SetRotation(  (RawTrack.RotKeys(RotKeyIndex1) * (1.f-Alpha)) + (RawTrack.RotKeys(RotKeyIndex2) * Alpha) );
	}
#else
	OutAtom.SetRotation( SlerpQuat( RawTrack.RotKeys(RotKeyIndex1), RawTrack.RotKeys(RotKeyIndex2), Alpha ) );
#endif
	OutAtom.NormalizeRotation();
	
	// get curve keys if any
	if ( CurveKeys != NULL && CurveData.Num() >  0 )
	{
		GetCurveData(Time, bLooping, *CurveKeys);
	}
#endif
}
