/*=============================================================================
	UnAnimTreeRuntime.cpp: Animation tree initialization and runtime subtree lookup.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "UnAnimTree.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
static_assert(sizeof(UAnimTree) == 0x17c);
static_assert(offsetof(UAnimTree,PriorityList) == 0xe4);
static_assert(offsetof(UAnimTree,SkelControlLists) == 0xfc);
static_assert(sizeof(FSkelControlListHead) == 0x10);
static_assert(sizeof(FAnimGroup) == 0x20);

namespace
{
void UpdateGroupMasters(FAnimGroup& Group)
{
	UAnimNodeSequence* ForcedSync = NULL;
	FLOAT ForcedWeight = 0.f;
	FLOAT SyncWeight = 0.f;
	FLOAT NotifyWeight = 0.f;
	for (INT Index = 0; Index < Group.SeqNodes.Num(); ++Index)
	{
		UAnimNodeSequence* const Node = Group.SeqNodes(Index);
		if (!Node || !Node->bRelevant || !Node->AnimSeq)
		{
			continue;
		}
		const FLOAT Weight = Node->NodeTotalWeight;
		if (Node->bSynchronize)
		{
			if (Node->bForceAlwaysMaster && Weight > ForcedWeight)
			{
				ForcedSync = Node;
				ForcedWeight = Weight;
			}
			if (!Node->bForceAlwaysSlave && Weight > SyncWeight)
			{
				Group.SynchMaster = Node;
				SyncWeight = Weight;
			}
		}
		if (!Node->bNoNotifies && Weight > NotifyWeight)
		{
			Group.NotifyMaster = Node;
			NotifyWeight = Weight;
		}
	}
	if (ForcedSync)
	{
		Group.SynchMaster = ForcedSync;
	}
}
}

void UAnimTree::InitAnim(USkeletalMeshComponent* MeshComp,UAnimNodeBlendBase* Parent)
{
	Super::InitAnim(MeshComp,Parent);
	if (MeshComp)
	{
		MeshComp->BuildPrioritizedBranchList(PriorityList);
	}
	if (!Children(0).Anim)
	{
		return;
	}

	TArray<UAnimNodeSequence*> Nodes;
	Nodes.Empty(64);
	Children(0).Anim->GetAnimSeqNodes(Nodes);
	for (INT GroupIndex = 0; GroupIndex < AnimGroups.Num(); ++GroupIndex)
	{
		FAnimGroup& Group = AnimGroups(GroupIndex);
		Group.SeqNodes.Empty();
		Group.SynchMaster = NULL;
		Group.NotifyMaster = NULL;
		if (Group.GroupName == NAME_None)
		{
			continue;
		}
		for (INT NodeIndex = 0; NodeIndex < Nodes.Num(); ++NodeIndex)
		{
			UAnimNodeSequence* const Node = Nodes(NodeIndex);
			if (Node->SynchGroupName == Group.GroupName)
			{
				Group.SeqNodes.AddItem(Node);
			}
		}
		UpdateGroupMasters(Group);
	}
}

void UAnimTree::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	if (Event.Property && SkelComponent)
	{
		const FName PropertyName = Event.Property->GetFName();
		if (PropertyName == FName(TEXT("PrioritizedSkelBranches")))
		{
			SkelComponent->BuildPrioritizedBranchList(PriorityList);
		}
		if (PropertyName == FName(TEXT("PreviewSkelMesh")) || PropertyName == FName(TEXT("PreviewAnimSets")))
		{
			SkelComponent->InitAnimTree(TRUE);
		}
	}
	Super::PostEditChangeProperty(Event);
}
#else
void UAnimTree::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* Parent)
{
	START_INITANIM_TIMER
	{
		EXCLUDE_PARENT_TIME
		Super::InitAnim(meshComp, Parent);
	}

	if( meshComp )
	{
		// Calling this here isn't ideal and should be fixed.
		// This should be called when a new AnimTree is set, and provides new ComposePrePassBoneNames and ComposePostPassBoneNames.
		// @note when fixed, special care should be taken as some code calls InitAnimTree() directly without calling SetAnimTree();
		meshComp->bUpdateComposeSkeletonPasses = TRUE;
	}
}

void UAnimTree::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	UProperty* PropertyThatChanged = PropertyChangedEvent.Property;
	if( PropertyThatChanged 
		&& (PropertyThatChanged->GetFName() == FName(TEXT("ComposePrePassBoneNames")) || PropertyThatChanged->GetFName() == FName(TEXT("ComposePostPassBoneNames"))) )
	{
		if( SkelComponent )
		{
			SkelComponent->bUpdateComposeSkeletonPasses = TRUE;
		}
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

/** Get all SkelControls within this AnimTree. */
void UAnimTree::GetSkelControls(TArray<USkelControlBase*>& OutControls)
{
	OutControls.Empty();

	// Iterate over array of list-head structs.
	for(INT i=0; i<SkelControlLists.Num(); i++)
	{
		// Then walk down each list, adding the SkelControl if its not already in the array.
		USkelControlBase* Control = SkelControlLists(i).ControlHead;
		while(Control)
		{
			OutControls.AddUniqueItem(Control);
			Control = Control->NextControl;
		}
	}
}

/** Get all MorphNodes within this AnimTree. */
void UAnimTree::GetMorphNodes(TArray<UMorphNodeBase*>& OutNodes)
{
	#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	OutNodes.Empty();
#endif

	// Iterate over each node connected to the root.
	for(INT i=0; i<RootMorphNodes.Num(); i++)
	{
		// If non-NULL, call GetNodes. This will add itself and any children.
		if( RootMorphNodes(i) )
		{
			RootMorphNodes(i)->GetNodes(OutNodes);
		}
	}
}

/** Calls GetActiveMorphs on each element of the RootMorphNodes array. */
void UAnimTree::GetTreeActiveMorphs(TArray<FActiveMorph>& OutMorphs)
{
	// Iterate over each node connected to the root.
	for(INT i=0; i<RootMorphNodes.Num(); i++)
	{
		// If non-NULL, call GetNodes. This will add itself and any children.
		if( RootMorphNodes(i) )
		{
			RootMorphNodes(i)->GetActiveMorphs(OutMorphs);
		}
	}
}

/** Call InitMorph on all morph nodes attached to the tree. */
void UAnimTree::InitTreeMorphNodes(USkeletalMeshComponent* InSkelComp)
{
	TArray<UMorphNodeBase*>	AllNodes;
	GetMorphNodes(AllNodes);

	for(INT i=0; i<AllNodes.Num(); i++)
	{
		if(AllNodes(i))
		{
			AllNodes(i)->InitMorphNode(InSkelComp);
		}
	}
}

/** Utility for find a SkelControl in an AnimTree by name. */
USkelControlBase* UAnimTree::FindSkelControl(FName InControlName)
{
	// Always return NULL if we did not pass in a name.
	if(InControlName == NAME_None)
	{
		return NULL;
	}

	// Iterate over array of list-head structs.
	for(INT i=0; i<SkelControlLists.Num(); i++)
	{
		// Then walk down each list, adding the SkelControl if its not already in the array.
		USkelControlBase* Control = SkelControlLists(i).ControlHead;
		while(Control)
		{
			if( Control->ControlName == InControlName )
			{
				return Control;
			}
			Control = Control->NextControl;
		}
	}

	return NULL;
}

/** Utility for find a MorphNode in an AnimTree by name. */
UMorphNodeBase* UAnimTree::FindMorphNode(FName InNodeName)
{
	// Always return NULL if we did not pass in a name.
	if(InNodeName == NAME_None)
	{
		return NULL;
	}

	TArray<UMorphNodeBase*>	MorphNodes;
	GetMorphNodes(MorphNodes);

	for(INT i=0; i<MorphNodes.Num(); i++)
	{
		if(MorphNodes(i)->NodeName == InNodeName)
		{
			return MorphNodes(i);
		}
	}

	return NULL;
}
