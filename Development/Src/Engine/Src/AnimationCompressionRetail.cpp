#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "AnimationCompression.h"
#include "AnimationUtils.h"

#if UE3_RETAIL_NATIVE_LOOKUP

// Steam reducers populate TranslationData and RotationData. The base Reduce
// writes the constant-rate PC stream after the selected virtual reducer.
class UAnimationCompressionAlgorithm_RevertToRaw : public UAnimationCompressionAlgorithm
{
	public:
	DECLARE_BASE_CLASS(UAnimationCompressionAlgorithm_RevertToRaw, UAnimationCompressionAlgorithm, 0, CASTCLASS_None, Engine)
	DECLARE_SERIALIZER_AND_DTOR(UAnimationCompressionAlgorithm_RevertToRaw)
	enum { IsIntrinsic = 0 };
	static void InternalConstructor(void* Memory) { new (static_cast<EInternal*>(Memory)) UAnimationCompressionAlgorithm_RevertToRaw; }

protected:
	void DoReduction(UAnimSequence* Sequence, USkeletalMesh*, const TArray<FBoneData>&) override;
};

IMPLEMENT_CLASS(UAnimationCompressionAlgorithm);
IMPLEMENT_CLASS(UAnimationCompressionAlgorithm_BitwiseCompressOnly);
IMPLEMENT_CLASS(UAnimationCompressionAlgorithm_RemoveEverySecondKey);
IMPLEMENT_CLASS(UAnimationCompressionAlgorithm_RemoveTrivialKeys);
IMPLEMENT_CLASS(UAnimationCompressionAlgorithm_RevertToRaw);

static_assert(sizeof(UAnimationCompressionAlgorithm) == 0x50);
static_assert(sizeof(UAnimationCompressionAlgorithm_BitwiseCompressOnly) == 0x50);
static_assert(sizeof(UAnimationCompressionAlgorithm_RemoveEverySecondKey) == 0x58);
static_assert(sizeof(UAnimationCompressionAlgorithm_RemoveTrivialKeys) == 0x58);
static_assert(sizeof(UAnimationCompressionAlgorithm_RevertToRaw) == 0x50);

namespace
{
template<class KeyType, class AllocatorType>
void MakeReductionTrack(const TArray<KeyType,AllocatorType>& Source, TArray<KeyType>& Keys,
	TArray<FLOAT>& Times, FLOAT Length, INT First, INT Step)
{
	for (INT Index = First; Index < Source.Num(); Index += Step)
	{
		Keys.AddItem(Source(Index));
	}
	if (Keys.Num() > 0)
	{
		const FLOAT Interval = Keys.Num() > 1 ? Length / FLOAT(Keys.Num() - 1) : 0.f;
		for (INT Index = 0; Index < Keys.Num(); ++Index)
		{
			Times.AddItem(Index * Interval);
		}
	}
}

template<class KeyType, class AllocatorType>
void MakeAlternatingTrack(const TArray<KeyType,AllocatorType>& Source, TArray<KeyType>& Keys,
	TArray<FLOAT>& Times, FLOAT Length, INT First, INT MinKeys)
{
	if (Source.Num() >= MinKeys && First < Source.Num())
	{
		MakeReductionTrack(Source, Keys, Times, Length, First, 2);
	}
	else
	{
		MakeReductionTrack(Source, Keys, Times, Length, 0, 1);
	}
}

template<class T>
void WriteCompressedKey(TArray<BYTE>& Stream, const T& Key)
{
	const INT Offset = Stream.Add(sizeof(T));
	appMemcpy(Stream.GetData() + Offset, &Key, sizeof(T));
}

void WriteRotationKey(TArray<BYTE>& Stream, AnimationCompressionFormat Format,
	const FQuat& Key, const FLOAT* Mins, const FLOAT* Ranges)
{
	switch (Format)
	{
	case ACF_None: WriteCompressedKey(Stream, Key); break;
	case ACF_Float96NoW: WriteCompressedKey(Stream, FQuatFloat96NoW(Key)); break;
	case ACF_Fixed48NoW: WriteCompressedKey(Stream, FQuatFixed48NoW(Key)); break;
	case ACF_Fixed32NoW: WriteCompressedKey(Stream, FQuatFixed32NoW(Key)); break;
	case ACF_IntervalFixed32NoW: WriteCompressedKey(Stream, FQuatIntervalFixed32NoW(Key,Mins,Ranges)); break;
	case ACF_Float32NoW: WriteCompressedKey(Stream, FQuatFloat32NoW(Key)); break;
	default: check(FALSE); break;
	}
}

void ClearCompressedTracks(UAnimSequence& Sequence)
{
	Sequence.CompressedTrackOffsets.Empty();
	Sequence.CompressedByteStream.Empty();
	Sequence.CompressedOffsetPtr = NULL;
	Sequence.CompressedStreamPtr = NULL;
	Sequence.CompressedStreamSize = 0;
}

void BuildReductionSkeleton(const USkeletalMesh& Mesh, TArray<FBoneData>& Bones)
{
	const TArray<FMeshBone>& Skeleton = Mesh.RefSkeleton;
	Bones.AddZeroed(Skeleton.Num());
	for (INT Index = 0; Index < Skeleton.Num(); ++Index)
	{
		const FMeshBone& Bone = Skeleton(Index);
		FBoneData& Data = Bones(Index);
		Data.Orientation = Bone.BonePos.Orientation;
		Data.Position = Bone.BonePos.Position;
		Data.Name = Bone.Name;
		if (Index > 0)
		{
			Bones(Bone.ParentIndex).Children.AddItem(Index);
			for (INT Parent = Bone.ParentIndex; ; Parent = Skeleton(Parent).ParentIndex)
			{
				Data.BonesToRoot.AddItem(Parent);
				if (Parent == 0)
				{
					break;
				}
			}
		}
	}
	for (INT Index = 0; Index < Bones.Num(); ++Index)
	{
		FBoneData& Bone = Bones(Index);
		if (Bone.IsEndEffector())
		{
			Bone.EndEffectors.AddItem(Index);
			for (INT ParentIndex = 0; ParentIndex < Bone.BonesToRoot.Num(); ++ParentIndex)
			{
				Bones(Bone.BonesToRoot(ParentIndex)).EndEffectors.AddItem(Index);
			}
		}
	}
}

class FReductionOutput
{
public:
	explicit FReductionOutput(UBOOL bEnabled)
		: bEnabled(bEnabled), RawBytes(0), BeforeBytes(0), AfterBytes(0)
	{
		if (bEnabled)
		{
			GWarn->BeginSlowTask(TEXT("Compressing animations"), TRUE);
		}
	}

	void Before(UAnimSequence& Sequence, INT Index, INT Count)
	{
		if (bEnabled)
		{
			GWarn->StatusUpdatef(Index, Count, TEXT("Compressing %s (%i/%i)"),
				*Sequence.SequenceName.ToString(), Index, Count);
			RawBytes += Sequence.GetApproxRawSize();
			BeforeBytes += Sequence.GetApproxCompressedSize();
		}
	}

	void After(const UAnimSequence& Sequence)
	{
		if (bEnabled)
		{
			AfterBytes += Sequence.GetApproxCompressedSize();
		}
	}

	~FReductionOutput()
	{
		if (bEnabled)
		{
			GWarn->EndSlowTask();
			appMsgf(AMT_OK, TEXT("Raw: %.2fKB - Previously compressed: %.2fKB - Compressed: %.2fKB"),
				RawBytes / 1024.f, BeforeBytes / 1024.f, AfterBytes / 1024.f);
		}
	}

private:
	UBOOL bEnabled;
	INT RawBytes, BeforeBytes, AfterBytes;
};
}

void UAnimationCompressionAlgorithm::SeparateRawDataIntoTracks(
	const TArray<FRawAnimSequenceTrack>& Raw, FLOAT Length,
	TArray<FTranslationTrack>& Translations, TArray<FRotationTrack>& Rotations)
{
	Translations.Empty(Raw.Num());
	Rotations.Empty(Raw.Num());
	Translations.AddZeroed(Raw.Num());
	Rotations.AddZeroed(Raw.Num());
	for (INT Index = 0; Index < Raw.Num(); ++Index)
	{
		const FRawAnimSequenceTrack& Track = Raw(Index);
		if (Track.PosKeys.Num() && Track.RotKeys.Num())
		{
			FTranslationTrack& Translation = Translations(Index);
			FRotationTrack& Rotation = Rotations(Index);
			MakeReductionTrack(Track.PosKeys, Translation.PosKeys, Translation.Times, Length, 0, 1);
			MakeReductionTrack(Track.RotKeys, Rotation.RotKeys, Rotation.Times, Length, 0, 1);
		}
	}
}

#if UE3_RETAIL_TD
UBOOL UAnimSequence::RebuildCompressedRawTracks()
{
	ClearCompressedTracks(*this);
	if (!RawAnimData.Num())
		return TRUE;

	const UAnimSet* Set = Cast<UAnimSet>(GetOuter());
	if (Set && Set->TrackBoneNames.Num() != RawAnimData.Num())
		return FALSE;
	for (INT I = 0; I < RawAnimData.Num(); ++I)
	{
		const FRawAnimSequenceTrack& Track = RawAnimData(I);
		if (!Track.PosKeys.Num() || !Track.RotKeys.Num() ||
			Track.KeyTimes.Num() != Max(Track.PosKeys.Num(), Track.RotKeys.Num()))
			return FALSE;
	}

	// Do not repeat the source's lossy reduction on keys that are already shipped samples.
	UAnimationCompressionAlgorithm::SeparateRawDataIntoTracks(RawAnimData, SequenceLength, TranslationData, RotationData);
	UAnimationCompressionAlgorithm::BitwiseCompressAnimationTracks(this, ACF_None, ACF_None, TranslationData, RotationData);
	return CompressedByteStream.Num() != 0;
}
#endif

void UAnimationCompressionAlgorithm_BitwiseCompressOnly::DoReduction(
	UAnimSequence* Sequence, USkeletalMesh*, const TArray<FBoneData>&)
{
	SeparateRawDataIntoTracks(Sequence->RawAnimData, Sequence->SequenceLength,
		Sequence->TranslationData, Sequence->RotationData);
}

void UAnimationCompressionAlgorithm_RemoveTrivialKeys::DoReduction(
	UAnimSequence* Sequence, USkeletalMesh*, const TArray<FBoneData>&)
{
	TArray<FRawAnimSequenceTrack> Tracks = Sequence->RawAnimData;
	for (INT Index = 0; Index < Tracks.Num(); ++Index)
	{
		FRawAnimSequenceTrack& Track = Tracks(Index);
		if (!Track.KeyTimes.Num())
		{
			continue;
		}

		INT KeepPosition = 1;
		for (; KeepPosition < Track.PosKeys.Num(); ++KeepPosition)
		{
			if ((Track.PosKeys(KeepPosition) - Track.PosKeys(0)).Size() > MaxPosDiff)
			{
				break;
			}
		}
		if (KeepPosition == Track.PosKeys.Num() && KeepPosition > 1)
		{
			Track.PosKeys.Remove(1, KeepPosition - 1);
		}

		INT KeepRotation = 1;
		for (; KeepRotation < Track.RotKeys.Num(); ++KeepRotation)
		{
			if (FQuatError(Track.RotKeys(0), Track.RotKeys(KeepRotation)) > MaxAngleDiff)
			{
				break;
			}
		}
		if (KeepRotation == Track.RotKeys.Num() && KeepRotation > 1)
		{
			Track.RotKeys.Remove(1, KeepRotation - 1);
		}
	}
	SeparateRawDataIntoTracks(Tracks, Sequence->SequenceLength,
		Sequence->TranslationData, Sequence->RotationData);
}

void UAnimationCompressionAlgorithm_RemoveEverySecondKey::DoReduction(
	UAnimSequence* Sequence, USkeletalMesh*, const TArray<FBoneData>&)
{
	const TArray<FRawAnimSequenceTrack>& Raw = Sequence->RawAnimData;
	TArray<FTranslationTrack>& Translations = Sequence->TranslationData;
	TArray<FRotationTrack>& Rotations = Sequence->RotationData;
	Translations.Empty(Raw.Num());
	Rotations.Empty(Raw.Num());
	Translations.AddZeroed(Raw.Num());
	Rotations.AddZeroed(Raw.Num());
	const INT First = bStartAtSecondKey ? 1 : 0;
	for (INT Index = 0; Index < Raw.Num(); ++Index)
	{
		FTranslationTrack& Translation = Translations(Index);
		FRotationTrack& Rotation = Rotations(Index);
		MakeAlternatingTrack(Raw(Index).PosKeys, Translation.PosKeys, Translation.Times, Sequence->SequenceLength, First, MinKeys);
		MakeAlternatingTrack(Raw(Index).RotKeys, Rotation.RotKeys, Rotation.Times, Sequence->SequenceLength, First, MinKeys);
	}
}

void UAnimationCompressionAlgorithm_RevertToRaw::DoReduction(
	UAnimSequence* Sequence, USkeletalMesh*, const TArray<FBoneData>&)
{
	Sequence->TranslationData.Empty();
	Sequence->RotationData.Empty();
	ClearCompressedTracks(*Sequence);
}

void UAnimationCompressionAlgorithm::BitwiseCompressAnimationTracks(
	UAnimSequence* Sequence, AnimationCompressionFormat TranslationFormat,
	AnimationCompressionFormat RotationFormat, const TArray<FTranslationTrack>& Translations,
	const TArray<FRotationTrack>& Rotations, UBOOL IncludeKeyTable)
{
	ClearCompressedTracks(*Sequence);
	if (TranslationFormat != ACF_None || RotationFormat < ACF_None || RotationFormat > ACF_Float32NoW)
	{
		Sequence->TranslationCompressionFormat = ACF_None;
		Sequence->RotationCompressionFormat = ACF_None;
		appMsgf(AMT_OK, TEXT("Unsupported animation compression formats (%i, %i)"), INT(TranslationFormat), INT(RotationFormat));
	}
	else
	{
		check(!IncludeKeyTable);
		check(Translations.Num() == Rotations.Num());
		Sequence->TranslationCompressionFormat = TranslationFormat;
		Sequence->RotationCompressionFormat = RotationFormat;
		TArray<INT>& Offsets = Sequence->CompressedTrackOffsets;
		TArray<BYTE>& Stream = Sequence->CompressedByteStream;
		for (INT TrackIndex = 0; TrackIndex < Rotations.Num(); ++TrackIndex)
		{
			const TArray<FVector>& Positions = Translations(TrackIndex).PosKeys;
			const TArray<FQuat>& Orientations = Rotations(TrackIndex).RotKeys;
			if (!Positions.Num() || !Orientations.Num())
			{
				ClearCompressedTracks(*Sequence);
				break;
			}

			Offsets.AddItem(Stream.Num());
			Offsets.AddItem(Positions.Num());
			for (INT Index = 0; Index < Positions.Num(); ++Index)
			{
				WriteCompressedKey(Stream, Positions(Index));
			}
			Offsets.AddItem(Stream.Num());
			Offsets.AddItem(Orientations.Num());

			if (Orientations.Num() == 1)
			{
				WriteCompressedKey(Stream, FQuatFloat96NoW(Orientations(0)));
			}
			else
			{
				FVector Mins(1.f,1.f,1.f), Maxs(-1.f,-1.f,-1.f);
				for (INT Index = 0; Index < Orientations.Num(); ++Index)
				{
					FQuat Key = Orientations(Index);
					if (Key.W < 0.f)
					{
						Key = Key * -1.f;
					}
					Key.Normalize();
					const FVector XYZ(Key.X,Key.Y,Key.Z);
					Mins = FVector(Min(Mins.X,XYZ.X),Min(Mins.Y,XYZ.Y),Min(Mins.Z,XYZ.Z));
					Maxs = FVector(Max(Maxs.X,XYZ.X),Max(Maxs.Y,XYZ.Y),Max(Maxs.Z,XYZ.Z));
				}
				const FVector Range = Maxs - Mins;
				const FLOAT MinData[3] = {Mins.X, Mins.Y, Mins.Z};
				const FLOAT Ranges[3] = {Range.X ? Range.X : 1.f, Range.Y ? Range.Y : 1.f, Range.Z ? Range.Z : 1.f};
				WriteCompressedKey(Stream, MinData);
				WriteCompressedKey(Stream, Ranges);
				for (INT Index = 0; Index < Orientations.Num(); ++Index)
				{
					WriteRotationKey(Stream, RotationFormat, Orientations(Index), MinData, Ranges);
				}
			}
			while (Stream.Num() & 3)
			{
				Stream.AddItem(0x55);
			}
		}
		Stream.Shrink();
		Sequence->CompressedOffsetPtr = Offsets.Num() ? Offsets.GetData() : NULL;
		Sequence->CompressedStreamPtr = Stream.Num() ? Stream.GetData() : NULL;
		Sequence->CompressedStreamSize = Stream.Num();
	}
	Sequence->TranslationData.Empty();
	Sequence->RotationData.Empty();
}

UBOOL UAnimationCompressionAlgorithm::Reduce(UAnimSequence* Sequence, USkeletalMesh* Mesh, UBOOL bOutput)
{
	if ((!Mesh && bNeedsSkeleton) || Sequence->GetOutermost()->PackageFlags & PKG_Cooked)
	{
		return FALSE;
	}

	TArray<FBoneData> Bones;
	if (Mesh)
	{
		BuildReductionSkeleton(*Mesh, Bones);
	}
	UAnimationCompressionAlgorithm_RemoveTrivialKeys* Trivial =
		ConstructObject<UAnimationCompressionAlgorithm_RemoveTrivialKeys>(UAnimationCompressionAlgorithm_RemoveTrivialKeys::StaticClass());
	FReductionOutput Output(bOutput);
	Output.Before(*Sequence,0,1);
	static_cast<UAnimationCompressionAlgorithm*>(Trivial)->DoReduction(Sequence,Mesh,Bones);
	DoReduction(Sequence,Mesh,Bones);
	BitwiseCompressAnimationTracks(Sequence,
		static_cast<AnimationCompressionFormat>(TranslationCompressionFormat),
		static_cast<AnimationCompressionFormat>(RotationCompressionFormat),
		Sequence->TranslationData,Sequence->RotationData);
	Sequence->CompressionScheme = static_cast<UAnimationCompressionAlgorithm*>(
		StaticDuplicateObject(this,this,Sequence,TEXT("None"),~RF_RootSet));
	Sequence->MarkPackageDirty();
	Output.After(*Sequence);
	return TRUE;
}

UBOOL UAnimationCompressionAlgorithm::Reduce(UAnimSet* Set, USkeletalMesh* Mesh, UBOOL bOutput)
{
	if ((!Mesh && bNeedsSkeleton) || Set->GetOutermost()->PackageFlags & PKG_Cooked)
	{
		return FALSE;
	}

	TArray<FBoneData> Bones;
	if (Mesh)
	{
		BuildReductionSkeleton(*Mesh, Bones);
	}
	UAnimationCompressionAlgorithm_RemoveTrivialKeys* Trivial =
		ConstructObject<UAnimationCompressionAlgorithm_RemoveTrivialKeys>(UAnimationCompressionAlgorithm_RemoveTrivialKeys::StaticClass());
	FReductionOutput Output(bOutput);
	for (INT Index = 0; Index < Set->Sequences.Num(); ++Index)
	{
		UAnimSequence* Sequence = Set->Sequences(Index);
		Output.Before(*Sequence,Index,Set->Sequences.Num());
		static_cast<UAnimationCompressionAlgorithm*>(Trivial)->DoReduction(Sequence,Mesh,Bones);
		DoReduction(Sequence,Mesh,Bones);
		BitwiseCompressAnimationTracks(Sequence,
			static_cast<AnimationCompressionFormat>(TranslationCompressionFormat),
			static_cast<AnimationCompressionFormat>(RotationCompressionFormat),
			Sequence->TranslationData,Sequence->RotationData);
		Sequence->CompressionScheme = static_cast<UAnimationCompressionAlgorithm*>(
			StaticDuplicateObject(this,this,Sequence,TEXT("None"),~RF_RootSet));
		Output.After(*Sequence);
	}
	Set->MarkPackageDirty();
	return TRUE;
}

namespace UE3::RetailEngine
{
UClass* StaticClassAnimationCompressionAlgorithm() { return UAnimationCompressionAlgorithm::StaticClass(); }
UClass* StaticClassAnimationCompressionAlgorithm_BitwiseCompressOnly() { return UAnimationCompressionAlgorithm_BitwiseCompressOnly::StaticClass(); }
UClass* StaticClassAnimationCompressionAlgorithm_RemoveEverySecondKey() { return UAnimationCompressionAlgorithm_RemoveEverySecondKey::StaticClass(); }
UClass* StaticClassAnimationCompressionAlgorithm_RemoveTrivialKeys() { return UAnimationCompressionAlgorithm_RemoveTrivialKeys::StaticClass(); }
UClass* StaticClassAnimationCompressionAlgorithm_RevertToRaw() { return UAnimationCompressionAlgorithm_RevertToRaw::StaticClass(); }
}
#endif
