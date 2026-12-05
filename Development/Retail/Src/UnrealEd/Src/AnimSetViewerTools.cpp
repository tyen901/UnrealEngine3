/*=============================================================================
	AnimSetViewerTools.cpp: AnimSet viewer preview and asset selection
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "RetailEditorFrame.h"
#include "AnimSetViewer.h"
#include "EngineAnimClasses.h"
#include "EngineMeshClasses.h"
#include "Properties.h"
#include "ResourceIDs.h"
#include "../Inc/ASVSkelComponent.h"

namespace
{
	template<class T>
	void FillAssets(wxComboBox& Combo, T* Selected)
	{
		Combo.Clear();
		Combo.Append(*LocalizeUnrealEd("-None-"), static_cast<void*>(NULL));
		for (TObjectIterator<T> It; It; ++It)
		{
			T* Object = *It;
			if (!Object->HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject | RF_Transient))
			{
				Combo.Append(*Object->GetPathName(), Object);
			}
		}
		int Selection = wxNOT_FOUND;
		for (unsigned int Index = 0; Index < Combo.GetCount(); ++Index)
		{
			if (Combo.GetClientData(Index) == Selected)
			{
				Selection = Index;
				break;
			}
		}
		Combo.SetSelection(Selection);
	}

	template<class T>
	T* GetAsset(wxControlWithItems* List)
	{
		const int Selection = List->GetSelection();
		return Selection != wxNOT_FOUND ? static_cast<T*>(List->GetClientData(Selection)) : NULL;
	}
}

void WxAnimSetViewer::PopulateMeshes()
{
	FillAssets(*MeshCombo, SelectedSkelMesh);
	for (INT Slot = 0; Slot < ARRAY_COUNT(OverlayCombos); ++Slot)
	{
		FillAssets(*OverlayCombos[Slot], PreviewOverlay[Slot]->SkeletalMesh);
	}
}

void WxAnimSetViewer::PopulateAnimSets()
{
	FillAssets(*AnimSetCombo, SelectedAnimSet);
}

void WxAnimSetViewer::PopulateMorphSets()
{
	FillAssets(*MorphSetCombo, SelectedMorphSet);
}

void WxAnimSetViewer::SetSelectedMesh(USkeletalMesh* Mesh)
{
	SelectedSkelMesh = Mesh;
	PreviewSkelComp->SetSkeletalMesh(Mesh);
	PreviewSkelCompRaw->SetSkeletalMesh(Mesh);
	MeshProps->SetObject(Mesh, TRUE, TRUE, TRUE, FALSE);
	PopulateMeshes();
	UpdateSkeletonTree();
	if (Mesh)
	{
		FASVViewportClient& Client = PreviewWindow->Client;
		const FBoxSphereBounds& Bounds = Mesh->Bounds;
		Client.ViewLocation = Bounds.Origin - Client.ViewRotation.Vector() * (Bounds.SphereRadius * 2.f);
		if (EditorFloorComp)
		{
			EditorFloorComp->Translation = FVector(0.f,0.f,Bounds.Origin.Z - Bounds.BoxExtent.Z);
			EditorFloorComp->ConditionalUpdateTransform(FMatrix::Identity);
		}
	}
	SetSelectedMorphSet(SelectedMorphSet);
	SetSelectedSequence(SelectedAnimSeq);
}

void WxAnimSetViewer::SetOverlayMesh(INT Slot, USkeletalMesh* Mesh)
{
	USkeletalMeshComponent* Overlay = PreviewOverlay[Slot];
	Overlay->SetSkeletalMesh(Mesh);
	Overlay->SetParentAnimComponent(PreviewSkelComp);
	PopulateMeshes();
	UpdateViewport();
}

void WxAnimSetViewer::SetSelectedAnimSet(UAnimSet* AnimSet)
{
	SelectedAnimSet = AnimSet;
	PreviewSkelComp->AnimSets.Empty();
	PreviewSkelCompRaw->AnimSets.Empty();
	if (AnimSet)
	{
		PreviewSkelComp->AnimSets.AddItem(AnimSet);
		PreviewSkelCompRaw->AnimSets.AddItem(AnimSet);
	}
	PreviewSkelComp->InitAnimTree();
	PreviewSkelCompRaw->InitAnimTree();
	AnimSetProps->SetObject(AnimSet, TRUE, TRUE, TRUE, FALSE);
	PopulateAnimSets();
	SetSelectedSequence(AnimSet && AnimSet->Sequences.Num() ? AnimSet->Sequences(0) : NULL);
	UpdateSequenceList();
}

void WxAnimSetViewer::SetSelectedSequence(UAnimSequence* Sequence)
{
	SelectedAnimSeq = Sequence;
	PreviewAnimNode->SetAnim(Sequence ? Sequence->SequenceName : NAME_None);
	PreviewAnimNodeRaw->SetAnim(Sequence ? Sequence->SequenceName : NAME_None);
	SetPreviewPosition(0.f);
	SetPlaying(FALSE);
	RefreshSequenceProperties();
}

void WxAnimSetViewer::SetSelectedMorphSet(UMorphTargetSet* MorphSet)
{
	SelectedMorphSet = MorphSet;
	PreviewSkelComp->MorphSets.Empty();
	PreviewSkelCompRaw->MorphSets.Empty();
	PreviewAnimTree->RootMorphNodes.Empty();
	PreviewAnimTreeRaw->RootMorphNodes.Empty();
	if (MorphSet)
	{
		PreviewSkelComp->MorphSets.AddItem(MorphSet);
		PreviewSkelCompRaw->MorphSets.AddItem(MorphSet);
		for (INT Index = 0; Index < MorphSet->Targets.Num(); ++Index)
		{
			if (UMorphTarget* Target = MorphSet->Targets(Index))
			{
				UAnimTree* Trees[] = { PreviewAnimTree, PreviewAnimTreeRaw };
				for (INT Tree = 0; Tree < ARRAY_COUNT(Trees); ++Tree)
				{
					UMorphNodePose* Pose = ConstructObject<UMorphNodePose>(UMorphNodePose::StaticClass(), Trees[Tree]);
					Pose->MorphName = Target->GetFName();
					Pose->Weight = 0.f;
					Trees[Tree]->RootMorphNodes.AddItem(Pose);
				}
			}
		}
	}
	PreviewSkelComp->InitMorphTargets();
	PreviewSkelCompRaw->InitMorphTargets();
	PreviewAnimTree->InitTreeMorphNodes(PreviewSkelComp);
	PreviewAnimTreeRaw->InitTreeMorphNodes(PreviewSkelCompRaw);
	PopulateMorphSets();
	UpdateMorphTargetList();
	UpdateViewport();
}

void WxAnimSetViewer::UpdateSequenceList()
{
	AnimSeqList->Clear();
	if (!SelectedAnimSet)
	{
		return;
	}
	for (INT Index = 0; Index < SelectedAnimSet->Sequences.Num(); ++Index)
	{
		UAnimSequence* Sequence = SelectedAnimSet->Sequences(Index);
		if (Sequence)
		{
			AnimSeqList->Append(*Sequence->SequenceName.ToString(), Sequence);
		}
	}
	for (unsigned int Index = 0; Index < AnimSeqList->GetCount(); ++Index)
	{
		if (AnimSeqList->GetClientData(Index) == SelectedAnimSeq)
		{
			AnimSeqList->SetSelection(Index);
			break;
		}
	}
}

void WxAnimSetViewer::UpdateMorphTargetList()
{
	MorphTargetList->Clear();
	MorphWeights.Empty();
	MorphWeightSlider->SetValue(0);
	if (!SelectedMorphSet)
	{
		return;
	}
	MorphWeights.AddZeroed(SelectedMorphSet->Targets.Num());
	for (INT Index = 0; Index < SelectedMorphSet->Targets.Num(); ++Index)
	{
		if (UMorphTarget* Target = SelectedMorphSet->Targets(Index))
		{
			const INT Row = MorphTargetList->Append(*Target->GetName());
			MorphTargetList->SetClientData(Row, Target);
		}
	}
}

void WxAnimSetViewer::UpdateSkeletonTree()
{
	SkeletonTree->DeleteAllItems();
	const wxTreeItemId Root = SkeletonTree->AddRoot(wxEmptyString);
	if (!SelectedSkelMesh)
	{
		return;
	}
	TArray<wxTreeItemId> Items;
	for (INT Index = 0; Index < SelectedSkelMesh->RefSkeleton.Num(); ++Index)
	{
		const FMeshBone& Bone = SelectedSkelMesh->RefSkeleton(Index);
		const wxTreeItemId Parent = Items.IsValidIndex(Bone.ParentIndex) ? Items(Bone.ParentIndex) : Root;
		Items.AddItem(SkeletonTree->AppendItem(Parent, *Bone.Name.ToString()));
	}
	if (Items.Num())
	{
		SkeletonTree->Expand(Items(0));
	}
}

void WxAnimSetViewer::RefreshSequenceProperties()
{
	if (AnimSeqProps)
	{
		AnimSeqProps->SetObject(SelectedAnimSeq, TRUE, TRUE, TRUE, FALSE);
	}
}

void WxAnimSetViewer::TickViewer(FLOAT DeltaSeconds)
{
	if (!SelectedSkelMesh)
	{
		return;
	}
	PreviewSkelComp->TickAnimNodes(DeltaSeconds);
	PreviewSkelComp->UpdateLODStatus();
	PreviewSkelComp->UpdateSkelPose();
	PreviewSkelComp->ConditionalUpdateTransform(FMatrix::Identity);
	PreviewSkelCompRaw->TickAnimNodes(DeltaSeconds);
	PreviewSkelCompRaw->UpdateLODStatus();
	PreviewSkelCompRaw->UpdateSkelPose();
	PreviewSkelCompRaw->ConditionalUpdateTransform(FMatrix::Identity);
	for (INT Slot = 0; Slot < ARRAY_COUNT(PreviewOverlay); ++Slot)
	{
		PreviewOverlay[Slot]->ConditionalUpdateTransform(FMatrix::Identity);
	}
	bPlayAnim = PreviewAnimNode->bPlaying;
	RefreshPlayback();
}

void WxAnimSetViewer::SetPreviewPosition(FLOAT Position)
{
	if (SelectedAnimSeq)
	{
		Position = Clamp(Position, 0.f, SelectedAnimSeq->SequenceLength);
		PreviewAnimNode->SetPosition(Position, FALSE);
		PreviewAnimNodeRaw->SetPosition(Position, FALSE);
	}
	RefreshPlayback();
	UpdateViewport();
}

void WxAnimSetViewer::SetPlaying(UBOOL bPlaying)
{
	if (bPlaying && SelectedAnimSeq)
	{
		FLOAT Start = PreviewAnimNode->CurrentTime;
		if (Start >= SelectedAnimSeq->SequenceLength)
		{
			Start = 0.f;
		}
		PreviewAnimNode->PlayAnim(bLoopAnim, PlaybackSpeed, Start);
		PreviewAnimNodeRaw->PlayAnim(bLoopAnim, PlaybackSpeed, Start);
	}
	else
	{
		PreviewAnimNode->StopAnim();
		PreviewAnimNodeRaw->StopAnim();
	}
	bPlayAnim = PreviewAnimNode->bPlaying;
	RefreshPlayback();
}

void WxAnimSetViewer::RefreshPlayback()
{
	const WxBitmap& PlayState = bPlayAnim ? StopBitmap : PlayBitmap;
	if (PlayButton->GetBitmapLabel().GetHandle() != PlayState.GetHandle())
	{
		PlayButton->SetBitmapLabel(PlayState);
	}
	const WxBitmap& LoopState = bLoopAnim ? LoopBitmap : NoLoopBitmap;
	if (LoopButton->GetBitmapLabel().GetHandle() != LoopState.GetHandle())
	{
		LoopButton->SetBitmapLabel(LoopState);
	}
	const FLOAT Length = SelectedAnimSeq ? SelectedAnimSeq->SequenceLength : 0.f;
	const INT Position = Length > 0.f
		? appRound(Clamp(PreviewAnimNode->CurrentTime / Length, 0.f, 1.f) * TimeSlider->GetMax()) : 0;
	if (TimeSlider->GetValue() != Position)
	{
		TimeSlider->SetValue(Position);
	}
}

void WxAnimSetViewer::OnMeshSelected(wxCommandEvent&)
{
	SetSelectedMesh(GetAsset<USkeletalMesh>(MeshCombo));
}

void WxAnimSetViewer::OnAnimSetSelected(wxCommandEvent&)
{
	SetSelectedAnimSet(GetAsset<UAnimSet>(AnimSetCombo));
}

void WxAnimSetViewer::OnSequenceSelected(wxCommandEvent&)
{
	SetSelectedSequence(GetAsset<UAnimSequence>(AnimSeqList));
}

void WxAnimSetViewer::OnMorphSetSelected(wxCommandEvent&)
{
	SetSelectedMorphSet(GetAsset<UMorphTargetSet>(MorphSetCombo));
}

void WxAnimSetViewer::OnOverlaySelected(wxCommandEvent& Event)
{
	for (INT Slot = 0; Slot < ARRAY_COUNT(OverlayCombos); ++Slot)
	{
		if (Event.GetId() == OverlayCombos[Slot]->GetId())
		{
			SetOverlayMesh(Slot, GetAsset<USkeletalMesh>(OverlayCombos[Slot]));
			break;
		}
	}
}

void WxAnimSetViewer::OnMorphTargetSelected(wxCommandEvent&)
{
	if (UMorphTarget* Target = GetAsset<UMorphTarget>(MorphTargetList))
	{
		const INT Index = SelectedMorphSet->Targets.FindItemIndex(Target);
		MorphWeightSlider->SetValue(appRound(MorphWeights(Index) * MorphWeightSlider->GetMax()));
	}
}

void WxAnimSetViewer::OnMorphWeightChanged(wxScrollEvent&)
{
	if (UMorphTarget* Target = GetAsset<UMorphTarget>(MorphTargetList))
	{
		const INT Index = SelectedMorphSet->Targets.FindItemIndex(Target);
		const FLOAT Weight = FLOAT(MorphWeightSlider->GetValue()) / MorphWeightSlider->GetMax();
		MorphWeights(Index) = Weight;
		UAnimTree* Trees[] = { PreviewAnimTree, PreviewAnimTreeRaw };
		for (INT Tree = 0; Tree < ARRAY_COUNT(Trees); ++Tree)
		{
			for (INT PoseIndex = 0; PoseIndex < Trees[Tree]->RootMorphNodes.Num(); ++PoseIndex)
			{
				UMorphNodePose* Pose = CastChecked<UMorphNodePose>(Trees[Tree]->RootMorphNodes(PoseIndex));
				if (Pose->MorphName == Target->GetFName())
				{
					Pose->Weight = Weight;
				}
			}
		}
		UpdateViewport();
	}
}

void WxAnimSetViewer::OnTimeScrub(wxScrollEvent&)
{
	if (SelectedAnimSeq)
	{
		SetPlaying(FALSE);
		SetPreviewPosition(SelectedAnimSeq->SequenceLength * TimeSlider->GetValue() / TimeSlider->GetMax());
	}
}

void WxAnimSetViewer::UpdateViewport()
{
	if (PreviewWindow && PreviewWindow->Client.Viewport)
	{
		PreviewWindow->Client.Viewport->Invalidate();
	}
}
