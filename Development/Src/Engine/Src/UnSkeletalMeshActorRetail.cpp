/*=============================================================================
	UnSkeletalMeshActorRetail.cpp: Skeletal mesh actors in the retail profile.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "EngineSequenceClasses.h"
#include "EngineInterpolationClasses.h"
#include "UnFaceFXSupport.h"
#include "UnLOI.h"

IMPLEMENT_CLASS(ASkeletalMeshActor);
IMPLEMENT_CLASS(ASkeletalMeshActorMAT);

static_assert(sizeof(ASkeletalMeshActor) == 0x1f4);
static_assert(offsetof(ASkeletalMeshActor, SkeletalMeshComponent) == 0x1c0);
static_assert(offsetof(ASkeletalMeshActor, LightEnvironment) == 0x1c4);
static_assert(offsetof(ASkeletalMeshActor, FacialAudioComp) == 0x1c8);
static_assert(offsetof(ASkeletalMeshActor, ReplicatedMesh) == 0x1cc);
static_assert(offsetof(ASkeletalMeshActor, LOILookAtDelay) == 0x1d0);
static_assert(offsetof(ASkeletalMeshActor, LOIGroups) == 0x1e4);
static_assert(offsetof(ASkeletalMeshActor, TdLOIAddOn) == 0x1f0);
static_assert(sizeof(ASkeletalMeshActorMAT) == 0x200);
static_assert(offsetof(ASkeletalMeshActorMAT, SlotNodes) == 0x1f4);

void ASkeletalMeshActor::TickSpecial(FLOAT DeltaSeconds)
{
	Super::TickSpecial(DeltaSeconds);

	if (bLOIObject && TdLOIAddOn != NULL)
	{
		TdLOIAddOn->CachedLocation = Location;
	}
}

void ASkeletalMeshActor::RefreshPreviewPose()
{
	SkeletalMeshComponent->UpdateSkelPose(0.f, FALSE);
	SkeletalMeshComponent->ConditionalUpdateTransform();
}

void ASkeletalMeshActor::PreviewBeginAnimControl(UInterpGroup* InInterpGroup)
{
	SkeletalMeshComponent->SaveAnimSets();
	SkeletalMeshComponent->AnimSets = InInterpGroup->GroupAnimSets;
	SkeletalMeshComponent->InitAnimTree(TRUE);
}

void ASkeletalMeshActor::PreviewSetAnimPosition(FName SlotName, INT ChannelIndex,
	FName InAnimSeqName, FLOAT InPosition, UBOOL bLooping, UBOOL bFireNotifies,
	UBOOL bEnableRootMotion, FLOAT DeltaTime)
{
	if (UAnimNodeSequence* Sequence = Cast<UAnimNodeSequence>(SkeletalMeshComponent->Animations))
	{
		if (Sequence->AnimSeqName != InAnimSeqName)
		{
			Sequence->SetAnim(InAnimSeqName);
		}

		// A preview seek updates the pose without replaying animation notifications.
		Sequence->bLooping = bLooping;
		Sequence->SetPosition(InPosition, FALSE);
		RefreshPreviewPose();
	}
}

void ASkeletalMeshActor::PreviewFinishAnimControl(UInterpGroup* InInterpGroup)
{
	if (UAnimNodeSequence* Sequence = Cast<UAnimNodeSequence>(SkeletalMeshComponent->Animations))
	{
		Sequence->SetAnim(NAME_None);
		RefreshPreviewPose();
		SkeletalMeshComponent->RestoreSavedAnimSets();
	}
}

void ASkeletalMeshActor::PreviewUpdateFaceFX(UBOOL bForceAnim, const FString& GroupName,
	const FString& SeqName, FLOAT InPosition)
{
	if (!bForceAnim)
	{
		SkeletalMeshComponent->UpdateSkelPose(0.f, TRUE);
		SkeletalMeshComponent->ConditionalUpdateTransform();
	}
	else if (SkeletalMeshComponent->SeekFaceFXPreview(GroupName, SeqName, InPosition))
	{
		// The forced sample already selected its position; do not advance the playback clock.
		RefreshPreviewPose();
	}
}

void ASkeletalMeshActor::PreviewActorPlayFaceFX(const FString& GroupName,
	const FString& SeqName, USoundCue* InSoundCue)
{
	SkeletalMeshComponent->PlayFaceFXAnim(NULL, SeqName, GroupName, NULL);
}

void ASkeletalMeshActor::PreviewActorStopFaceFX()
{
	SkeletalMeshComponent->StopFaceFXAnim();
}

UAudioComponent* ASkeletalMeshActor::PreviewGetFaceFXAudioComponent()
{
	return FacialAudioComp;
}

UFaceFXAsset* ASkeletalMeshActor::PreviewGetActorFaceFXAsset()
{
	USkeletalMesh* Mesh = SkeletalMeshComponent->SkeletalMesh;
	return Mesh != NULL ? Mesh->FaceFXAsset : NULL;
}

#if WITH_EDITOR
void ASkeletalMeshActor::CheckForErrors()
{
	Super::CheckForErrors();
	if (SkeletalMeshComponent != NULL && SkeletalMeshComponent->SkeletalMesh != NULL
		&& SkeletalMeshComponent->PhysicsAsset == NULL)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this,
			TEXT("SkeletalMeshActor has no PhysicsAsset assigned."), TEXT("SkelMeshActorNoPhysAsset"));
	}
}
#endif

void ASkeletalMeshActorMAT::MAT_BeginAnimControl(const TArray<UAnimSet*>& InAnimSets)
{
	SkeletalMeshComponent->SaveAnimSets();
	SkeletalMeshComponent->AnimSets.Empty();
	if (GIsEditor && !GWorld->HasBegunPlay() && InAnimSets.Num() > 0)
	{
		SkeletalMeshComponent->AnimSets.AddItem(InAnimSets(0));
	}
	else
	{
		SkeletalMeshComponent->AnimSets = InAnimSets;
	}

	SlotNodes.Empty();
	if (SkeletalMeshComponent->Animations != NULL)
	{
		TArray<UAnimNode*> Nodes;
		SkeletalMeshComponent->Animations->GetNodesByClass(Nodes, UAnimNodeSlot::StaticClass());
		for (INT Index = 0; Index < Nodes.Num(); ++Index)
		{
			if (UAnimNodeSlot* Slot = Cast<UAnimNodeSlot>(Nodes(Index)))
			{
				SlotNodes.AddItem(Slot);
			}
		}
	}
}

void ASkeletalMeshActorMAT::MAT_SetAnimPosition(FName SlotName, INT ChannelIndex,
	FName InAnimSeqName, FLOAT InPosition, UBOOL bFireNotifies, UBOOL bLooping)
{
	for (INT Index = 0; Index < SlotNodes.Num(); ++Index)
	{
		UAnimNodeSlot* Slot = SlotNodes(Index);
		if (Slot != NULL && Slot->NodeName == SlotName)
		{
			Slot->MAT_SetAnimPosition(ChannelIndex, InAnimSeqName, InPosition, bFireNotifies, bLooping);
		}
	}
}

void ASkeletalMeshActorMAT::MAT_SetAnimWeights(const TArray<FAnimSlotInfo>& SlotInfos)
{
	for (INT InfoIndex = 0; InfoIndex < SlotInfos.Num(); ++InfoIndex)
	{
		const FAnimSlotInfo& Info = SlotInfos(InfoIndex);
		for (INT SlotIndex = 0; SlotIndex < SlotNodes.Num(); ++SlotIndex)
		{
			UAnimNodeSlot* Slot = SlotNodes(SlotIndex);
			if (Slot != NULL && Slot->NodeName == Info.SlotName)
			{
				Slot->MAT_SetAnimWeights(Info);
			}
		}
	}
}

void ASkeletalMeshActorMAT::MAT_FinishAnimControl()
{
	SkeletalMeshComponent->RestoreSavedAnimSets();
	SlotNodes.Empty();
}

void ASkeletalMeshActorMAT::MAT_SetMorphWeight(FName MorphNodeName, FLOAT MorphWeight)
{
	if (SkeletalMeshComponent != NULL)
	{
		if (UMorphNodeWeight* Morph = Cast<UMorphNodeWeight>(SkeletalMeshComponent->FindMorphNode(MorphNodeName)))
		{
			Morph->SetNodeWeight(MorphWeight);
		}
	}
}

void ASkeletalMeshActorMAT::MAT_SetSkelControlScale(FName SkelControlName, FLOAT Scale)
{
	if (SkeletalMeshComponent != NULL)
	{
		if (USkelControlBase* Control = SkeletalMeshComponent->FindSkelControl(SkelControlName))
		{
			Control->BoneScale = Scale;
		}
	}
}

void ASkeletalMeshActorMAT::GetAnimControlSlotDesc(TArray<FAnimSlotDesc>& OutSlotDescs)
{
	if (SkeletalMeshComponent->Animations == NULL)
	{
		appMsgf(AMT_OK, TEXT("SkeletalMeshActorMAT has no AnimTree Instance."));
		return;
	}

	for (INT Index = 0; Index < SlotNodes.Num(); ++Index)
	{
		UAnimNodeSlot* Slot = SlotNodes(Index);
		const INT NumChannels = Slot->Children.Num() - 1;
		if (Slot->NodeName != NAME_None && NumChannels > 0)
		{
			const INT DescIndex = OutSlotDescs.Add(1);
			OutSlotDescs(DescIndex).SlotName = Slot->NodeName;
			OutSlotDescs(DescIndex).NumChannels = NumChannels;
		}
	}
}

void ASkeletalMeshActorMAT::PreviewBeginAnimControl(UInterpGroup* InInterpGroup)
{
	if (SkeletalMeshComponent->Animations == NULL && SkeletalMeshComponent->AnimTreeTemplate != NULL)
	{
		SkeletalMeshComponent->Animations = SkeletalMeshComponent->AnimTreeTemplate->CopyAnimTree(SkeletalMeshComponent);
	}
	MAT_BeginAnimControl(InInterpGroup->GroupAnimSets);
	SkeletalMeshComponent->InitAnimTree(TRUE);
}

void ASkeletalMeshActorMAT::PreviewSetAnimPosition(FName SlotName, INT ChannelIndex,
	FName InAnimSeqName, FLOAT InPosition, UBOOL bLooping, UBOOL bFireNotifies,
	UBOOL bEnableRootMotion, FLOAT DeltaTime)
{
	MAT_SetAnimPosition(SlotName, ChannelIndex, InAnimSeqName, InPosition, FALSE, bLooping);
	RefreshPreviewPose();
}

void ASkeletalMeshActorMAT::PreviewSetAnimWeights(TArray<FAnimSlotInfo>& SlotInfos)
{
	MAT_SetAnimWeights(SlotInfos);
}

void ASkeletalMeshActorMAT::PreviewFinishAnimControl(UInterpGroup* InInterpGroup)
{
	MAT_FinishAnimControl();
	SkeletalMeshComponent->Animations = NULL;
	RefreshPreviewPose();
}

void ASkeletalMeshActorMAT::PreviewSetMorphWeight(FName MorphNodeName, FLOAT MorphWeight)
{
	MAT_SetMorphWeight(MorphNodeName, MorphWeight);
	RefreshPreviewPose();
}

void ASkeletalMeshActorMAT::PreviewSetSkelControlScale(FName SkelControlName, FLOAT Scale)
{
	MAT_SetSkelControlScale(SkelControlName, Scale);
	RefreshPreviewPose();
}

void ASkeletalMeshActorMAT::execMAT_BeginAnimControl(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY(UAnimSet*, InAnimSets);
	P_FINISH;
	MAT_BeginAnimControl(InAnimSets);
}

void ASkeletalMeshActorMAT::execMAT_SetAnimPosition(FFrame& Stack, RESULT_DECL)
{
	P_GET_NAME(SlotName);
	P_GET_INT(ChannelIndex);
	P_GET_NAME(InAnimSeqName);
	P_GET_FLOAT(InPosition);
	P_GET_UBOOL(bFireNotifies);
	P_GET_UBOOL(bLooping);
	P_FINISH;
	MAT_SetAnimPosition(SlotName, ChannelIndex, InAnimSeqName, InPosition, bFireNotifies, bLooping);
}

void ASkeletalMeshActorMAT::execMAT_SetAnimWeights(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY(FAnimSlotInfo, SlotInfos);
	P_FINISH;
	MAT_SetAnimWeights(SlotInfos);
}

void ASkeletalMeshActorMAT::execMAT_FinishAnimControl(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	MAT_FinishAnimControl();
}

void ASkeletalMeshActorMAT::execMAT_SetMorphWeight(FFrame& Stack, RESULT_DECL)
{
	P_GET_NAME(MorphNodeName);
	P_GET_FLOAT(MorphWeight);
	P_FINISH;
	MAT_SetMorphWeight(MorphNodeName, MorphWeight);
}

void ASkeletalMeshActorMAT::execMAT_SetSkelControlScale(FFrame& Stack, RESULT_DECL)
{
	P_GET_NAME(SkelControlName);
	P_GET_FLOAT(Scale);
	P_FINISH;
	MAT_SetSkelControlScale(SkelControlName, Scale);
}

namespace
{
const Native* FindSkeletalMeshActorMATNative(const TCHAR* NativeName)
{
#define RETAIL_MAT_NATIVE(Name) {TEXT("intASkeletalMeshActorMAT" #Name), static_cast<Native>(&ASkeletalMeshActorMAT::Name)}
	struct FEntry
	{
		const TCHAR* Name;
		Native Pointer;
	};
	static const FEntry Natives[] =
	{
		RETAIL_MAT_NATIVE(execMAT_SetSkelControlScale),
		RETAIL_MAT_NATIVE(execMAT_SetMorphWeight),
		RETAIL_MAT_NATIVE(execMAT_FinishAnimControl),
		RETAIL_MAT_NATIVE(execMAT_SetAnimWeights),
		RETAIL_MAT_NATIVE(execMAT_SetAnimPosition),
		RETAIL_MAT_NATIVE(execMAT_BeginAnimControl),
	};
#undef RETAIL_MAT_NATIVE
	for (const FEntry& Entry : Natives)
	{
		if (appStrcmp(NativeName, Entry.Name) == 0)
		{
			return &Entry.Pointer;
		}
	}
	return NULL;
}
}

void InitializeRetailSkeletalMeshActorMATRegistrant(INT& Lookup)
{
	ASkeletalMeshActorMAT::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSkeletalMeshActorMATNative);
}

namespace UE3::RetailEngine
{
UClass* StaticClassSkeletalMeshActor()
{
	return ASkeletalMeshActor::StaticClass();
}
}
