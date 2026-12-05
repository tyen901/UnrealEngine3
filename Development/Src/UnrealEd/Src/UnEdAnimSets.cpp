#include "Editor.h"
#include "EngineAnimClasses.h"
#include "EngineInterpolationClasses.h"

namespace
{
UBOOL SkipsAnimSet(const UAnimSet& AnimSet, TMap<FString, UBOOL>* Skip)
{
	return Skip && Skip->FindRef(AnimSet.GetPathName());
}

template<class Operation>
void ForLevelAnimKeys(ULevel& Level, const Operation& Visit)
{
	for (TObjectIterator<UInterpGroup> It; It; ++It)
	{
		UInterpGroup* Group = *It;
		if (!Group->IsIn(&Level))
			continue;
		UInterpData* Data = CastChecked<UInterpData>(Group->GetOuter());
		for (INT TrackIndex = 0; TrackIndex < Group->InterpTracks.Num(); ++TrackIndex)
		{
			UInterpTrackAnimControl* Track = Cast<UInterpTrackAnimControl>(Group->InterpTracks(TrackIndex));
			if (!Track)
				continue;
			for (INT KeyIndex = 0; KeyIndex < Track->AnimSeqs.Num(); ++KeyIndex)
			{
				if (UAnimSequence* Sequence = Track->FindAnimSequenceFromName(Track->AnimSeqs(KeyIndex).AnimSeqName))
					Visit(*Sequence, *Track, KeyIndex, *Data);
			}
		}
	}
}

struct FAnimSequenceUsageInfo
{
	UInterpTrackAnimControl* Track;
	INT KeyIndex;
	FLOAT StartOffset;
	FLOAT EndOffset;
};
}

UBOOL UEditorEngine::BakeAnimSetsInLevel(ULevel* Level, TMap<FString, UBOOL>* Skip)
{
	TMap<UAnimSet*, TArray<UAnimSequence*> > UsedSets;
	ForLevelAnimKeys(*Level, [&](UAnimSequence& Sequence, UInterpTrackAnimControl&, INT, UInterpData&)
	{
		UAnimSet* Set = Sequence.GetAnimSet();
		if (Set && !SkipsAnimSet(*Set, Skip))
		{
			TArray<UAnimSequence*>* Used = UsedSets.Find(Set);
			if (!Used)
				Used = &UsedSets.Set(Set, TArray<UAnimSequence*>());
			Used->AddUniqueItem(&Sequence);
		}
	});

	TMap<UAnimSet*, UAnimSet*> BakedSets;
	for (TMap<UAnimSet*, TArray<UAnimSequence*> >::TIterator It(UsedSets); It; ++It)
	{
		UAnimSet* Source = It.Key();
		FString Name = Source->GetFName().GetNameString();
		if (!Name.StartsWith(TEXT("Baked_")))
			Name = FString(TEXT("Baked_")) + Name;
		FName BakedName(*Name, UE3::Core::NAME_NO_NUMBER_INTERNAL);
		while (FindObject<UAnimSet>(Level, *BakedName.ToString()))
			BakedName = FName(BakedName.GetIndex(), BakedName.GetNumber() + 1);
		UAnimSet* Baked = CastChecked<UAnimSet>(UObject::StaticDuplicateObject(
			Source, Source, Level, *BakedName.ToString(), ~RF_Standalone));
		for (INT Index = Source->Sequences.Num() - 1; Index >= 0; --Index)
		{
			if (!It.Value().ContainsItem(Source->Sequences(Index)))
				Baked->Sequences.Remove(Index);
		}
		BakedSets.Set(Source, Baked);
	}

	for (TObjectIterator<UInterpGroup> It; It; ++It)
	{
		UInterpGroup* Group = *It;
		if (Group->IsIn(Level))
		{
			for (INT Index = Group->GroupAnimSets.Num() - 1; Index >= 0; --Index)
			{
				UAnimSet* Source = Group->GroupAnimSets(Index);
				if (UAnimSet* Baked = BakedSets.FindRef(Source))
					Group->GroupAnimSets(Index) = Baked;
				else if (!Source || !SkipsAnimSet(*Source, Skip))
					Group->GroupAnimSets.Remove(Index);
			}
		}
	}

	for (TObjectIterator<USkeletalMeshComponent> It; It; ++It)
	{
		USkeletalMeshComponent* Component = *It;
		if (Component->IsIn(Level))
		{
			for (INT Index = 0; Index < Component->AnimSets.Num(); ++Index)
			{
				if (UAnimSet* Baked = BakedSets.FindRef(Component->AnimSets(Index)))
					Component->AnimSets(Index) = Baked;
			}
			Component->UpdateAnimations();
		}
	}
	Level->MarkPackageDirty();
	return TRUE;
}

UBOOL UEditorEngine::PruneAnimSetsInLevel(ULevel* Level, TMap<FString, UBOOL>* Skip)
{
	TMap<UAnimSequence*, TArray<FAnimSequenceUsageInfo> > Usages;
	ForLevelAnimKeys(*Level, [&](UAnimSequence& Sequence, UInterpTrackAnimControl& Track, INT Index, UInterpData& Data)
	{
		if (!Sequence.IsIn(Level) || (Sequence.GetOutermost()->PackageFlags & PKG_Cooked) ||
			SkipsAnimSet(*Sequence.GetAnimSet(), Skip))
			return;
		const FAnimControlTrackKey& Key = Track.AnimSeqs(Index);
		FLOAT StartOffset = 0.f;
		FLOAT EndOffset = 0.f;
		if (!Key.bLooping)
		{
			StartOffset = Min(Key.AnimStartOffset + Max(0.f, -Key.StartTime) * Key.AnimPlayRate,
				Sequence.SequenceLength - Key.AnimEndOffset);
			const FLOAT EndTime = Track.AnimSeqs.IsValidIndex(Index + 1) ?
				Track.AnimSeqs(Index + 1).StartTime : Data.InterpLength;
			const FLOAT EndPosition = (EndTime - Key.StartTime) * Key.AnimPlayRate + Key.AnimStartOffset;
			EndOffset = Max(Key.AnimEndOffset, Sequence.SequenceLength - EndPosition);
		}
		TArray<FAnimSequenceUsageInfo>* Uses = Usages.Find(&Sequence);
		if (!Uses)
			Uses = &Usages.Set(&Sequence, TArray<FAnimSequenceUsageInfo>());
		const FAnimSequenceUsageInfo Use = { &Track, Index, StartOffset, EndOffset };
		Uses->AddItem(Use);
	});

	UBOOL bSucceeded = TRUE;
	for (TMap<UAnimSequence*, TArray<FAnimSequenceUsageInfo> >::TIterator It(Usages); It; ++It)
	{
		UAnimSequence* Sequence = It.Key();
		const TArray<FAnimSequenceUsageInfo>& Uses = It.Value();
		FLOAT TrimStart = Uses(0).StartOffset;
		FLOAT TrimEnd = Uses(0).EndOffset;
		for (INT Index = 1; Index < Uses.Num(); ++Index)
		{
			TrimStart = Min(TrimStart, Uses(Index).StartOffset);
			TrimEnd = Min(TrimEnd, Uses(Index).EndOffset);
		}
		if (Sequence->RawAnimData.Num() == 0 || TrimStart + TrimEnd >= Sequence->SequenceLength)
			continue;
		UAnimationCompressionAlgorithm* Compressor = Sequence->CompressionScheme;
		if (!Compressor)
		{
			Compressor = ConstructObject<UAnimationCompressionAlgorithm_BitwiseCompressOnly>(
				UAnimationCompressionAlgorithm_BitwiseCompressOnly::StaticClass());
		}
		if (Compressor->bNeedsSkeleton)
		{
			bSucceeded = FALSE;
			continue;
		}

		if (TrimStart <= KINDA_SMALL_NUMBER || !Sequence->CropRawAnimData(TrimStart, TRUE))
			TrimStart = 0.f;
		if (TrimEnd <= KINDA_SMALL_NUMBER || !Sequence->CropRawAnimData(Sequence->SequenceLength - TrimEnd, FALSE))
			TrimEnd = 0.f;

		for (INT Index = 0; Index < Uses.Num(); ++Index)
		{
			const FAnimSequenceUsageInfo& Use = Uses(Index);
			FAnimControlTrackKey& Key = Use.Track->AnimSeqs(Use.KeyIndex);
			if (!Key.bLooping && Key.StartTime < 0.f)
			{
				Key.AnimStartOffset -= Key.StartTime * Key.AnimPlayRate;
				Key.StartTime = 0.f;
			}
			Key.AnimStartOffset -= TrimStart;
			Key.AnimEndOffset = Max(0.f, Key.AnimEndOffset - TrimEnd);
		}
		if (TrimStart > 0.f || TrimEnd > 0.f)
			bSucceeded = Compressor->Reduce(Sequence, NULL, FALSE) && bSucceeded;
	}
	return bSucceeded;
}
