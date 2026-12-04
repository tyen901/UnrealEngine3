/*=============================================================================
	UnAnimTreeRuntime.cpp: Animation tree initialization and runtime subtree lookup.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "UnAnimTree.h"

IMPLEMENT_CLASS(UAnimTree);

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
#include "UnCoreNative.h"

static_assert(sizeof(UAnimTree) == 0x17c);
static_assert(offsetof(UAnimTree,PriorityList) == 0xe4);
static_assert(offsetof(UAnimTree,SkelControlLists) == 0xfc);
static_assert(sizeof(FSkelControlListHead) == 0x10);
static_assert(sizeof(FAnimGroup) == 0x20);

namespace
{
void UpdateGroupMasters(FAnimGroup& Group)
{
	if (Group.SynchMaster && (!Group.SynchMaster->bRelevant || !Group.SynchMaster->bForceAlwaysSlave ||
		!Group.SynchMaster->AnimSeq || !Group.SynchMaster->bSynchronize))
	{
		Group.SynchMaster = NULL;
	}
	if (Group.NotifyMaster && (!Group.NotifyMaster->bRelevant || !Group.NotifyMaster->AnimSeq || Group.NotifyMaster->bNoNotifies))
	{
		Group.NotifyMaster = NULL;
	}
	if (Group.SynchMaster && Group.NotifyMaster && Group.SynchMaster->bForceAlwaysMaster &&
		Group.SynchMaster->NodeTotalWeight >= 1.f - ZERO_ANIMWEIGHT_THRESH &&
		Group.NotifyMaster->NodeTotalWeight >= 1.f - ZERO_ANIMWEIGHT_THRESH)
	{
		return;
	}

	UAnimNodeSequence* ForcedSync = NULL;
	FLOAT ForcedWeight = 0.f;
	FLOAT SyncWeight = Group.SynchMaster ? Group.SynchMaster->NodeTotalWeight : 0.f;
	FLOAT NotifyWeight = Group.NotifyMaster ? Group.NotifyMaster->NodeTotalWeight : 0.f;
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

void RefreshGroupMembership(UAnimTree& Tree)
{
	if (!Tree.Children(0).Anim)
	{
		return;
	}

	TArray<UAnimNodeSequence*> Nodes;
	Nodes.Empty(64);
	Tree.Children(0).Anim->GetAnimSeqNodes(Nodes);
	for (INT GroupIndex = 0; GroupIndex < Tree.AnimGroups.Num(); ++GroupIndex)
	{
		FAnimGroup& Group = Tree.AnimGroups(GroupIndex);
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

void AdvanceGroupNode(UAnimNodeSequence& Node,FLOAT GroupDelta,FLOAT DeltaSeconds,const FAnimGroup& Group)
{
	Node.PreviousTime = Node.CurrentTime;
	if (Node.AnimSeq && Node.bPlaying)
	{
		const FLOAT MoveDelta = GroupDelta * (Node.AnimSeq->RateScale * Node.Rate);
		Node.AdvanceBy(MoveDelta,DeltaSeconds,&Node == Group.NotifyMaster);
	}
}
}

namespace
{
const Native* FindRetailAnimTreeNative(const TCHAR* Name)
{
	struct FEntry
	{
		const TCHAR* Name;
		Native Callback;
	};
	static const FEntry Entries[] = {
#define RETAIL_ANIM_TREE_NATIVE(Function) {TEXT("intUAnimTree" #Function), static_cast<Native>(&UAnimTree::Function)}
		RETAIL_ANIM_TREE_NATIVE(execGetGroupIndex),
		RETAIL_ANIM_TREE_NATIVE(execSetGroupRateScale),
		RETAIL_ANIM_TREE_NATIVE(execGetGroupRelativePosition),
		RETAIL_ANIM_TREE_NATIVE(execForceGroupRelativePosition),
		RETAIL_ANIM_TREE_NATIVE(execGetGroupNotifyMaster),
		RETAIL_ANIM_TREE_NATIVE(execGetGroupSynchMaster),
		RETAIL_ANIM_TREE_NATIVE(execSetAnimGroupForNode),
		RETAIL_ANIM_TREE_NATIVE(execFindMorphNode),
		RETAIL_ANIM_TREE_NATIVE(execFindSkelControl),
#undef RETAIL_ANIM_TREE_NATIVE
	};
	for (const FEntry& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Callback;
		}
	}
	return NULL;
}
}

void InitializeRetailAnimTreeRegistrant(INT& Lookup)
{
	UAnimTree::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindRetailAnimTreeNative);
}

UBOOL UAnimTree::SetAnimGroupForNode(UAnimNodeSequence* SeqNode, FName GroupName, UBOOL bCreateIfNotFound)
{
	if (!SeqNode)
	{
		return FALSE;
	}
	if (SeqNode->SynchGroupName == GroupName)
	{
		return TRUE;
	}

	const INT PreviousGroupIndex = GetGroupIndex(SeqNode->SynchGroupName);
	if (PreviousGroupIndex != INDEX_NONE)
	{
		FAnimGroup& Previous = AnimGroups(PreviousGroupIndex);
		SeqNode->SynchGroupName = NAME_None;
		Previous.SeqNodes.RemoveItem(SeqNode);
		const UBOOL bRemovesSynchMaster = Previous.SynchMaster == SeqNode;
		const UBOOL bRemovesNotifyMaster = Previous.NotifyMaster == SeqNode;
		if (bRemovesSynchMaster)
		{
			Previous.SynchMaster = NULL;
		}
		if (bRemovesNotifyMaster)
		{
			Previous.NotifyMaster = NULL;
		}
		if (bRemovesSynchMaster || bRemovesNotifyMaster)
		{
			UpdateGroupMasters(Previous);
		}
	}

	if (GroupName != NAME_None)
	{
		INT GroupIndex = GetGroupIndex(GroupName);
		if (GroupIndex == INDEX_NONE && bCreateIfNotFound)
		{
			GroupIndex = AnimGroups.AddZeroed();
			AnimGroups(GroupIndex).GroupName = GroupName;
			AnimGroups(GroupIndex).RateScale = 1.f;
		}
		if (GroupIndex != INDEX_NONE)
		{
			SeqNode->SynchGroupName = GroupName;
			AnimGroups(GroupIndex).SeqNodes.AddUniqueItem(SeqNode);
			if (SeqNode->AnimSeq && SeqNode->bSynchronize)
			{
				SeqNode->SetPosition(SeqNode->FindGroupPosition(GetGroupRelativePosition(GroupName)), FALSE);
			}
		}
	}

	return SeqNode->SynchGroupName == GroupName;
}

void UAnimTree::ForceGroupRelativePosition(FName GroupName, FLOAT RelativePosition)
{
	for (INT GroupIndex = 0; GroupIndex < AnimGroups.Num(); ++GroupIndex)
	{
		FAnimGroup& Group = AnimGroups(GroupIndex);
		if (Group.GroupName == GroupName)
		{
			for (INT NodeIndex = 0; NodeIndex < Group.SeqNodes.Num(); ++NodeIndex)
			{
				UAnimNodeSequence* Node = Group.SeqNodes(NodeIndex);
				if (Node && Node->AnimSeq && Node->bSynchronize)
				{
					Node->SetPosition(Node->FindGroupPosition(RelativePosition), FALSE);
				}
			}
			return;
		}
	}
}

FLOAT UAnimTree::GetGroupRelativePosition(FName GroupName)
{
	const UAnimNodeSequence* Master = GetGroupSynchMaster(GroupName);
	return Master ? Master->GetGroupRelativePosition() : 0.f;
}

void UAnimTree::InitAnim(USkeletalMeshComponent* MeshComp,UAnimNodeBlendBase* Parent)
{
	Super::InitAnim(MeshComp,Parent);
	if (MeshComp)
	{
		MeshComp->BuildPrioritizedBranchList(PriorityList);
	}
	RefreshGroupMembership(*this);
}

void UAnimTree::UpdateAnimNodeSeqGroups(FLOAT DeltaSeconds)
{
	if (GIsEditor && !GIsGame)
	{
		RefreshGroupMembership(*this);
	}

	for (INT GroupIndex = 0; GroupIndex < AnimGroups.Num(); ++GroupIndex)
	{
		FAnimGroup& Group = AnimGroups(GroupIndex);
		UpdateGroupMasters(Group);
		const FLOAT GroupDelta = SkelComponent->GlobalAnimRateScale * Group.RateScale * DeltaSeconds;
		UAnimNodeSequence* const Master = Group.SynchMaster;
		if (!Master || !Master->AnimSeq || !Master->bSynchronize || !Master->bRelevant)
		{
			for (INT Index = 0; Index < Group.SeqNodes.Num(); ++Index)
			{
				if (UAnimNodeSequence* Node = Group.SeqNodes(Index))
				{
					AdvanceGroupNode(*Node,GroupDelta,DeltaSeconds,Group);
				}
			}
			continue;
		}

		const FLOAT MasterMove = GroupDelta * (Master->AnimSeq->RateScale * Master->Rate);
		AdvanceGroupNode(*Master,GroupDelta,DeltaSeconds,Group);
		if (Group.SynchMaster != Master)
		{
			continue;
		}

		const FLOAT Position = Master->GetGroupRelativePosition();
		for (INT Index = 0; Index < Group.SeqNodes.Num(); ++Index)
		{
			UAnimNodeSequence* const Node = Group.SeqNodes(Index);
			if (!Node || Node == Master)
			{
				continue;
			}

			if (Node->AnimSeq && Node->bSynchronize && Node->AnimSeq->SequenceLength > 0.f)
			{
				Node->PreviousTime = Node->CurrentTime;
				const FLOAT Length = Node->AnimSeq->SequenceLength;
				FLOAT Move = appFmod(Node->FindGroupPosition(Position) - Node->CurrentTime,Length);
				if (Move * MasterMove < 0.f)
				{
					Move += Move >= 0.f ? -Length : Length;
				}
				Node->AdvanceBy(Move,DeltaSeconds,Node == Group.NotifyMaster);
			}
			else
			{
				AdvanceGroupNode(*Node,GroupDelta,DeltaSeconds,Group);
			}
		}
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

#if PERF_SHOW_COPYANIMTREE_TIMES
static FName NAME_CopyAnimTree_CopyAnimNodes_ConstructObjects = FName(TEXT("CopyAnimTree_CopyAnimNodes_ConstructObjects"));
static FName NAME_CopyAnimTree_CopyAnimNodes_FixUpPointers = FName(TEXT("CopyAnimTree_CopyAnimNodes_FixUpPointers"));
#endif

void UAnimTree::CopyAnimNodes(const TArray<UAnimNode*>& SrcNodes, UObject* NewOuter, TArray<UAnimNode*>& DestNodes, TMap<UAnimNode*,UAnimNode*>& SrcToDestNodeMap)
{
	DWORD OldHackFlags = GUglyHackFlags;
	GUglyHackFlags |= HACK_DisableSubobjectInstancing;
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	GUglyHackFlags |= HACK_FastPathUniqueNameGeneration;
#endif

	// Duplicate each AnimNode in tree.
	{
		POSTANIMNODEINSTANCE_CUSTOM(NAME_CopyAnimTree_CopyAnimNodes_ConstructObjects)
		for(INT i=0; i<SrcNodes.Num(); i++)
		{
			UAnimNode* NewNode = ConstructObject<UAnimNode>( SrcNodes(i)->GetClass(), NewOuter, NAME_None, 0, SrcNodes(i) );
			NewNode->SetArchetype( SrcNodes(i)->GetClass()->GetDefaultObject() );
			DestNodes.AddItem(NewNode);
			SrcToDestNodeMap.Set( SrcNodes(i), NewNode );
		}
	}

	// Then fix up pointers.
	{
		POSTANIMNODEINSTANCE_CUSTOM(NAME_CopyAnimTree_CopyAnimNodes_FixUpPointers)
		for(INT i=0; i<DestNodes.Num(); i++)
		{
			// Only UAnimNodeBlendBase classes have references to other AnimNodes.
			UAnimNodeBlendBase* NewBlend = Cast<UAnimNodeBlendBase>( DestNodes(i) );
			if( NewBlend )
			{
				for(INT j=0; j<NewBlend->Children.Num(); j++)
				{
					if( NewBlend->Children(j).Anim )
					{
						UAnimNode** NewNode = SrcToDestNodeMap.Find(NewBlend->Children(j).Anim);
						if( NewNode )
						{
							check(*NewNode);
							NewBlend->Children(j).Anim = *NewNode;
						}

						checkSlow( NewBlend->Children(j).Anim->GetOuter() == NewOuter );
					}
				}
			}
		}
	}

	GUglyHackFlags = OldHackFlags;
}

void UAnimTree::CopySkelControls(const TArray<USkelControlBase*>& SrcControls, UObject* NewOuter, TArray<USkelControlBase*>& DestControls, TMap<USkelControlBase*,USkelControlBase*>& SrcToDestControlMap)
{
	DWORD OldHackFlags = GUglyHackFlags;
	GUglyHackFlags |= HACK_DisableSubobjectInstancing;
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	GUglyHackFlags |= HACK_FastPathUniqueNameGeneration;
#endif

	for(INT i=0; i<SrcControls.Num(); i++)
	{
		USkelControlBase* NewControl = ConstructObject<USkelControlBase>( SrcControls(i)->GetClass(), NewOuter, NAME_None, 0, SrcControls(i) );
		NewControl->SetArchetype( SrcControls(i)->GetClass()->GetDefaultObject() );
		DestControls.AddItem(NewControl);
		SrcToDestControlMap.Set( SrcControls(i), NewControl );
	}

	// Then we fix up 'NextControl' pointers.
	for(INT i=0; i<DestControls.Num(); i++)
	{
		if(DestControls(i)->NextControl)
		{
			USkelControlBase** NewControl = SrcToDestControlMap.Find(DestControls(i)->NextControl);
			if(NewControl)
			{
				check(*NewControl);
				DestControls(i)->NextControl = *NewControl;
			}
		}
	}

	GUglyHackFlags = OldHackFlags;
}

void UAnimTree::CopyMorphNodes(const TArray<class UMorphNodeBase*>& SrcNodes, UObject* NewOuter, TArray<class UMorphNodeBase*>& DestNodes, TMap<class UMorphNodeBase*,class UMorphNodeBase*>& SrcToDestNodeMap)
{
	DWORD OldHackFlags = GUglyHackFlags;
	GUglyHackFlags |= HACK_DisableSubobjectInstancing;
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	GUglyHackFlags |= HACK_FastPathUniqueNameGeneration;
#endif

	for(INT i=0; i<SrcNodes.Num(); i++)
	{
		UMorphNodeBase* NewNode = ConstructObject<UMorphNodeBase>( SrcNodes(i)->GetClass(), NewOuter, NAME_None, 0, SrcNodes(i) );
		NewNode->SetArchetype( SrcNodes(i)->GetClass()->GetDefaultObject() );
		DestNodes.AddItem(NewNode);
		SrcToDestNodeMap.Set( SrcNodes(i), NewNode );
	}

	// Then we fix up links in the NodeConns array.
	for(INT i=0; i<DestNodes.Num(); i++)
	{
		UMorphNodeWeightBase* WeightNode = Cast<UMorphNodeWeightBase>( DestNodes(i) );
		if(WeightNode)
		{
			// Iterate over each connector
			for(INT j=0; j<WeightNode->NodeConns.Num(); j++)
			{
				FMorphNodeConn& Conn = WeightNode->NodeConns(j);

				// Iterate over each link from this connector.
				for(INT k=0; k<Conn.ChildNodes.Num(); k++)
				{
					// If this is a pointer to another node, look it up in the SrcToDestNodeMap and replace the reference.
					if( Conn.ChildNodes(k) )
					{
						UMorphNodeBase** NewNode = SrcToDestNodeMap.Find( Conn.ChildNodes(k) );
						if(NewNode)
						{
							check(*NewNode);
							Conn.ChildNodes(k) = *NewNode;
						}
					}
				}
			}
		}
	}

	GUglyHackFlags = OldHackFlags;
}
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
UAnimTree* UAnimTree::CopyAnimTree(UObject* NewTreeOuter,UBOOL bAcceptPooled)
{
	const DWORD OldHackFlags = GUglyHackFlags;
	GUglyHackFlags |= HACK_DisableSubobjectInstancing;
	UAnimTree* const NewTree = ConstructObject<UAnimTree>(StaticClass(),NewTreeOuter,NAME_None,0,this);
	GUglyHackFlags = OldHackFlags;

	TArray<UAnimNode*> SourceNodes;
	GetNodes(SourceNodes,TRUE);
	SourceNodes.RemoveItem(this);
	TArray<UAnimNode*> NewNodes;
	TMap<UAnimNode*,UAnimNode*> NodeMap;
	CopyAnimNodes(SourceNodes,NewTree,NewNodes,NodeMap);

	TArray<USkelControlBase*> SourceControls;
	GetSkelControls(SourceControls);
	TArray<USkelControlBase*> NewControls;
	TMap<USkelControlBase*,USkelControlBase*> ControlMap;
	CopySkelControls(SourceControls,NewTree,NewControls,ControlMap);

	TArray<UMorphNodeBase*> SourceMorphs;
	GetMorphNodes(SourceMorphs);
	TArray<UMorphNodeBase*> NewMorphs;
	TMap<UMorphNodeBase*,UMorphNodeBase*> MorphMap;
	CopyMorphNodes(SourceMorphs,NewTree,NewMorphs,MorphMap);

	if (Children(0).Anim)
	{
		NewTree->Children(0).Anim = NodeMap.FindRef(Children(0).Anim);
	}

	for (INT Index = 0; Index < NewTree->SkelControlLists.Num(); ++Index)
	{
		if (NewTree->SkelControlLists(Index).ControlHead)
		{
			NewTree->SkelControlLists(Index).ControlHead = ControlMap.FindRef(SkelControlLists(Index).ControlHead);
		}
	}

	for (INT Index = 0; Index < NewTree->RootMorphNodes.Num(); ++Index)
	{
		if (NewTree->RootMorphNodes(Index))
		{
			NewTree->RootMorphNodes(Index) = MorphMap.FindRef(RootMorphNodes(Index));
		}
	}

	return NewTree;
}
#else
UAnimTree* UAnimTree::CopyAnimTree(UObject* NewTreeOuter, UBOOL bAcceptPooled)
{
#if PERF_SHOW_COPYANIMTREE_TIMES
	static FName NAME_CopyAnimTree_GetNodes = FName(TEXT("CopyAnimTree_GetNodes"));
	static FName NAME_CopyAnimTree_GetSkelControls = FName(TEXT("CopyAnimTree_GetSkelControls"));
	static FName NAME_CopyAnimTree_CopySkelControls = FName(TEXT("CopyAnimTree_CopySkelControls"));
	static FName NAME_CopyAnimTree_GetMorphNodes = FName(TEXT("CopyAnimTree_GetMorphNodes"));
	static FName NAME_CopyAnimTree_CopyMorphNodes = FName(TEXT("CopyAnimTree_CopyMorphNodes"));
	static FName NAME_CopyAnimTree_FixUpAnimTree = FName(TEXT("CopyAnimTree_FixUpAnimTree"));

	PostAnimNodeInstanceStats.Empty();
	PostAnimNodeInstanceStatsTMap.Empty();

	DOUBLE Start = appSeconds();	
#endif
#define CAPTURE_COPYANIMTREE_PERF 0
#if CAPTURE_COPYANIMTREE_PERF
	FString AnimTreeName = *GetPathName();
	FString CheckName = FString::Printf(TEXT("AT_MarcusLayered"));
	debugf(TEXT("CAPTURE_COPYANIMTREE_PERF AnimTreeName: %s, CheckName: %s"), *AnimTreeName, *CheckName);
	UBOOL bDoIt = AnimTreeName.InStr(CheckName) != INDEX_NONE;
	if( bDoIt == TRUE )
	{
		GCurrentTraceName = NAME_Game;
	}
	else
	{
		GCurrentTraceName = NAME_None;
	}

	appStartCPUTrace( NAME_Game, FALSE, TRUE, 40, NULL );
#endif

	UAnimTree* NewTree = NULL;

	if (GWorld && bAcceptPooled)
	{
		// Let's see if we can find one in the pool
		
		for(INT i=0; i<GWorld->AnimTreePool.Num(); i++)
		{				
			if (GWorld->AnimTreePool(i)->AnimTreeTemplate == this)
			{
				NewTree = GWorld->AnimTreePool(i);
				GWorld->AnimTreePool.Remove(i);

				// Do some fixup on the pooled nodes
				TArray<UAnimNode*> DestNodes;
				NewTree->GetNodes(DestNodes, TRUE);

				TArray<UAnimNode*> SrcNodes;
				GetNodes(SrcNodes, TRUE);								

				TArray<USkelControlBase*> DestControls;
				NewTree->GetSkelControls(DestControls);

				TArray<USkelControlBase*> SrcControls;				
				GetSkelControls(SrcControls);

				TArray<UMorphNodeBase*> DestMorphNodes;
				NewTree->GetMorphNodes(DestMorphNodes);

				TArray<UMorphNodeBase*> SrcMorphNodes;
				GetMorphNodes(SrcMorphNodes);

				if (SrcNodes.Num() != DestNodes.Num() || SrcControls.Num() != DestControls.Num() || SrcMorphNodes.Num() != DestMorphNodes.Num())
				{
					// This can happen if runtime data is modified to not match source data. We should not be pooling such trees
					warnf(TEXT("AnimTree pooling failed for AnimTreeName: %s, needs to be resaved or is modified at runtime"), *GetPathName());
					NewTree = NULL;
					break;
				}
			
				for(INT i=0; i<DestNodes.Num(); i++)
				{
					UAnimNode* DestNode = DestNodes(i);
					UAnimNode* SrcNode = SrcNodes(i);

					DestNode->ResetAnimNodeToSource(SrcNode);
				}

				break;
			}
		}		
	}

	if (!NewTree)
	{	
		// Construct the new AnimTree object.
		DWORD OldHackFlags = GUglyHackFlags;
		GUglyHackFlags |= HACK_DisableSubobjectInstancing; // Disable sub-object instancing. Will not be needed when we can remove 'editinline export' from AnimTree pointers.
		NewTree = ConstructObject<UAnimTree>( GetClass(), NewTreeOuter, NAME_None, 0, this, INVALID_OBJECT );
		GUglyHackFlags = OldHackFlags;

		if (AnimTreeTemplate)
		{
			NewTree->AnimTreeTemplate = AnimTreeTemplate;
		}
		else
		{
			NewTree->AnimTreeTemplate = this;
		}

		// Then get all the nodes in the source tree, excluding the tree itself (ie this object).
		TArray<UAnimNode*> SrcNodes;
		{
			POSTANIMNODEINSTANCE_CUSTOM(NAME_CopyAnimTree_GetNodes)
			GetNodes(SrcNodes, TRUE);
			verify(SrcNodes.RemoveItem(this) > 0);
		}

		// Duplicate all the AnimNodes	
		TArray<UAnimNode*> DestNodes; // Array of newly created nodes.
		DestNodes.Empty(SrcNodes.Num());
		TMap<UAnimNode*,UAnimNode*> SrcToDestNodeMap; // Mapping table from src node to newly created node.
		SrcToDestNodeMap.Empty(SrcNodes.Num());
		{
			CopyAnimNodes(SrcNodes, NewTree, DestNodes, SrcToDestNodeMap);
		}


		// Finally we fix up references in the new AnimTree itself (root AnimNode, head of each SkelControl chain, and root MorphNodes).
	
		POSTANIMNODEINSTANCE_CUSTOM(NAME_CopyAnimTree_FixUpAnimTree)
		check(NewTree->Children.Num() == 1);
		if(NewTree->Children(0).Anim)
		{
			UAnimNode** NewNode = SrcToDestNodeMap.Find(NewTree->Children(0).Anim);
			check(NewNode && *NewNode); // When we copy the entire tree, we should always find the node we want.
			NewTree->Children(0).Anim = *NewNode;
		}
		
		// Add AnimTree to SrcToDestNodeMap to nodes can do proper fix up.
		SrcToDestNodeMap.Set(this, NewTree);

		// more node pointer fix up
		for(INT i=0; i<DestNodes.Num(); i++)
		{
			UAnimNode* DestNode = DestNodes(i);
			UAnimNode* SrcNode = SrcNodes(i);

			INT const NumParentNodes = SrcNode->ParentNodes.Num();
			DestNode->ParentNodes.Empty(NumParentNodes);
			DestNode->ParentNodes.Add(NumParentNodes);

			// Fix up ParentNode array
			for(INT ParentNodeIndex=0; ParentNodeIndex<NumParentNodes; ParentNodeIndex++)
			{
				checkSlow( SrcNode->ParentNodes(ParentNodeIndex) );
				UAnimNode** NewNode = SrcToDestNodeMap.Find( SrcNode->ParentNodes(ParentNodeIndex) );
				checkSlow( NewNode );
				DestNode->ParentNodes(ParentNodeIndex) = CastChecked<UAnimNodeBlendBase>(*NewNode);
			}

			// Allow node to do custom work post-instance
			{
				EXCLUDE_POSTANIMNODEINSTANCE_PARENT_TIME
				DestNodes(i)->PostAnimNodeInstance( SrcNodes(i), SrcToDestNodeMap );
			}
		}

		// call PostAnimNodeInstance on animtree node as well - allows subclasses of AnimTree to do things after instantiation
		NewTree->PostAnimNodeInstance(this, SrcToDestNodeMap);

		// need to copy variable so that new tree can use this
		NewTree->bRebuildAnimTickArray = bRebuildAnimTickArray;
	}

	// Copy over the morph targets and skelcontrols in either case

	// Now we get all the SkelControls in this tree
	TArray<USkelControlBase*> SrcControls;
	{
		POSTANIMNODEINSTANCE_CUSTOM(NAME_CopyAnimTree_GetSkelControls)
		GetSkelControls(SrcControls);
	}

	// Duplicate all the SkelControls
	TArray<USkelControlBase*> DestControls; // Array of new skel controls.
	DestControls.Empty(SrcControls.Num());
	TMap<USkelControlBase*, USkelControlBase*> SrcToDestControlMap; // Map from src control to newly created one.
	SrcToDestControlMap.Empty(SrcControls.Num());
	{
		POSTANIMNODEINSTANCE_CUSTOM(NAME_CopyAnimTree_CopySkelControls)
		CopySkelControls(SrcControls, NewTree, DestControls, SrcToDestControlMap);
	}

	// Now we get all the MorphNodes in this tree
	TArray<UMorphNodeBase*> SrcMorphNodes;
	{
		POSTANIMNODEINSTANCE_CUSTOM(NAME_CopyAnimTree_GetMorphNodes)
		GetMorphNodes(SrcMorphNodes);
	}

	// Duplicate all the MorphNodes
	TArray<UMorphNodeBase*> DestMorphNodes; // Array of new morph nodes.
	DestMorphNodes.Empty(SrcMorphNodes.Num());
	TMap<UMorphNodeBase*, UMorphNodeBase*> SrcToDestMorphNodeMap; // Map from src node to newly created one.
	SrcToDestMorphNodeMap.Empty(DestMorphNodes.Num());
	{
		POSTANIMNODEINSTANCE_CUSTOM(NAME_CopyAnimTree_CopyMorphNodes)
		CopyMorphNodes(SrcMorphNodes, NewTree, DestMorphNodes, SrcToDestMorphNodeMap);
	}

	for(INT i=0; i<NewTree->SkelControlLists.Num(); i++)
	{
		if(NewTree->SkelControlLists(i).ControlHead)
		{
			USkelControlBase** NewControl = SrcToDestControlMap.Find(SkelControlLists(i).ControlHead);
			check(NewControl && *NewControl);
			NewTree->SkelControlLists(i).ControlHead = *NewControl;
		}
	}

	for(INT i=0; i<NewTree->RootMorphNodes.Num(); i++)
	{
		if( NewTree->RootMorphNodes(i) )
		{
			UMorphNodeBase** NewNode = SrcToDestMorphNodeMap.Find(RootMorphNodes(i) );
			check(*NewNode);
			NewTree->RootMorphNodes(i) = *NewNode;
		}
	}

	
#if CAPTURE_COPYANIMTREE_PERF
	appStopCPUTrace( NAME_Game );
#endif

#if PERF_SHOW_COPYANIMTREE_TIMES
	debugf(TEXT("CopyAnimTree: %f ms"), (appSeconds() - Start) * 1000.f);

	// Sort results (slowest first)
	Sort<USE_COMPARE_CONSTREF(FAnimNodeTimeStat,UnAnimTree)>( &PostAnimNodeInstanceStats(0), PostAnimNodeInstanceStats.Num() );

	debugf(TEXT(" ======= PostAnimNodeInstance - TIMING - %s %s"), *GetPathName(), SkelComponent && SkelComponent->SkeletalMesh?*SkelComponent->SkeletalMesh->GetName():TEXT("NONE"));
	FLOAT TotalBlendTime = 0.f;
	for(INT i=0; i<PostAnimNodeInstanceStats.Num(); i++)
	{
		debugf(TEXT("%fms\t%s"), PostAnimNodeInstanceStats(i).NodeExclusiveTime * 1000.f, *PostAnimNodeInstanceStats(i).NodeName.ToString());
		TotalBlendTime += PostAnimNodeInstanceStats(i).NodeExclusiveTime;
	}
	debugf(TEXT(" ======= Total Exclusive Time: %fms"), TotalBlendTime * 1000.f);
#endif

	return NewTree;
}
#endif


UAnimNodeSequence* UAnimTree::GetGroupSynchMaster(FName GroupName)
{
	INT const GroupIndex = GetGroupIndex(GroupName);
	if( GroupIndex != INDEX_NONE )
	{
		return AnimGroups(GroupIndex).SynchMaster;
	}

	return NULL;
}

UAnimNodeSequence* UAnimTree::GetGroupNotifyMaster(FName GroupName)
{
	INT const GroupIndex = GetGroupIndex(GroupName);
	if( GroupIndex != INDEX_NONE )
	{
		return AnimGroups(GroupIndex).NotifyMaster;
	}

	return NULL;
}

void UAnimTree::SetGroupRateScale(FName GroupName, FLOAT NewRateScale)
{
	INT const GroupIndex = GetGroupIndex(GroupName);
	if( GroupIndex != INDEX_NONE )
	{
		AnimGroups(GroupIndex).RateScale = NewRateScale;
	}
}

INT UAnimTree::GetGroupIndex(FName GroupName)
{
	if( GroupName != NAME_None )
	{
		for(INT GroupIdx=0; GroupIdx<AnimGroups.Num(); GroupIdx++ )
		{
			if( AnimGroups(GroupIdx).GroupName == GroupName )
			{
				return GroupIdx;
			}
		}
	}

	return INDEX_NONE;
}
