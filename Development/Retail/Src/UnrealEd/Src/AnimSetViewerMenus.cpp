/*=============================================================================
	AnimSetViewerMenus.cpp: AnimSet viewer menus and actions
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "RetailEditorFrame.h"
#include "../../../../Src/Editor/Inc/ActorXAnimationReader.h"
#include "AnimSetViewer.h"
#include "DlgGenericComboEntry.h"
#include "DlgGenericStringEntry.h"
#include "DlgPackageGroupName.h"
#include "EngineAnimClasses.h"
#include "EngineMeshClasses.h"
#include "ResourceIDs.h"
#include "../Inc/ASVSkelComponent.h"

namespace
{
	void AddItem(wxMenu& Menu, INT Command, const ANSICHAR* Label)
	{
		Menu.Append(Command, *LocalizeUnrealEd(Label));
	}

	void AddToggle(wxMenu& Menu, INT Command, const ANSICHAR* Label, UBOOL Checked = FALSE)
	{
		Menu.AppendCheckItem(Command, *LocalizeUnrealEd(Label))->Check(Checked != FALSE);
	}

	void InvalidateCompressedAnimation(UAnimSequence& Sequence)
	{
		Sequence.CompressedTrackOffsets.Empty();
		Sequence.CompressedByteStream.Empty();
		Sequence.CompressedOffsetPtr = NULL;
		Sequence.CompressedStreamPtr = NULL;
		Sequence.CompressedStreamSize = 0;
		Sequence.TranslationData.Empty();
		Sequence.RotationData.Empty();
		Sequence.MarkPackageDirty();
	}

	UBOOL CanEditAnimation(const UAnimSequence* Sequence)
	{
		return Sequence && Sequence->RawAnimData.Num() && !(Sequence->GetOutermost()->PackageFlags & PKG_Cooked);
	}
}

WxASVMenuBar::WxASVMenuBar()
{
	wxMenu* File = new wxMenu;
	AddItem(*File, IDM_ANIMSET_NEWANISMET, "NewAnimSet");
	AddItem(*File, IDM_ANIMSET_IMPORTPSA, "ImportPSA");
	File->AppendSeparator();
	File->Append(wxID_CLOSE, *LocalizeUnrealEd("Close"));
	Append(File, *LocalizeUnrealEd("File"));

	wxMenu* View = new wxMenu;
	AddToggle(*View, IDM_ANIMSET_VIEWBONES, "Bones");
	AddToggle(*View, IDM_ANIMSET_VIEWBONENAMES, "BoneNames");
	AddToggle(*View, IDM_ANIMSET_VIEWFLOOR, "Floor");
	AddToggle(*View, IDM_ANIMSET_VIEWREFPOSE, "RefPose");
	AddToggle(*View, IDM_ANIMSET_VIEWWIREFRAME, "Wireframe");
	AddToggle(*View, IDM_ANIMSET_VIEWGRID, "Grid", TRUE);
	AddToggle(*View, IDM_ANIMSET_VIEWBOUNDS, "Bounds");
	AddToggle(*View, IDM_ANIMSET_ShowRawAnimation, "ShowRawAnimation");
	Append(View, *LocalizeUnrealEd("View"));

	wxMenu* Mesh = new wxMenu;
	AddItem(*Mesh, IDM_ANIMSET_COPYMESHBONES, "CopyBoneNames");
	Append(Mesh, *LocalizeUnrealEd("Mesh"));

	wxMenu* Set = new wxMenu;
	AddItem(*Set, IDM_ANIMSET_EMPTYSET, "EmptySet");
	Append(Set, *LocalizeUnrealEd("AnimSet"));

	wxMenu* Sequence = new wxMenu;
	AddItem(*Sequence, IDM_ANIMSET_RENAMESEQ, "RenameSequence");
	AddItem(*Sequence, IDM_ANIMSET_DELETESEQ, "DeleteSequence");
	AddItem(*Sequence, IDM_ANIMSET_COPYSEQNAME, "CopySequenceName");
	Sequence->AppendSeparator();
	AddItem(*Sequence, IDM_ANIMSET_SEQAPPLYROT, "ApplyRotation");
	AddItem(*Sequence, IDM_ANIMSET_SEQREZERO, "ReZero");
	AddItem(*Sequence, IDM_ANIMSET_SEQDELBEFORE, "RemoveBefore");
	AddItem(*Sequence, IDM_ANIMSET_SEQDELAFTER, "RemoveAfter");
	Append(Sequence, *LocalizeUnrealEd("AnimSequence"));

	NotifyMenu = new wxMenu;
	AddItem(*NotifyMenu, IDM_ANIMSET_NOTIFYNEW, "NewNotify");
	AddItem(*NotifyMenu, IDM_ANIMSET_NOTIFYSORT, "SortNotifies");
	AddItem(*NotifyMenu, IDM_ANIMSET_NOTIFYSHIFT, "ShiftNotifies");
	AddItem(*NotifyMenu, IDM_ANIMSET_NOTIFYREMOVE, "RemoveAllNotifies");
	Append(NotifyMenu, *LocalizeUnrealEd("Notifies"));
}

void WxAnimSetViewer::BindMenuCommands()
{
	const INT Commands[] =
	{
		wxID_CLOSE,
		IDM_ANIMSET_NEWANISMET, IDM_ANIMSET_IMPORTPSA,
		IDM_ANIMSET_VIEWBONES, IDM_ANIMSET_VIEWBONENAMES, IDM_ANIMSET_VIEWFLOOR,
		IDM_ANIMSET_VIEWREFPOSE, IDM_ANIMSET_VIEWWIREFRAME, IDM_ANIMSET_VIEWGRID,
		IDM_ANIMSET_VIEWBOUNDS, IDM_ANIMSET_ShowRawAnimation,
		IDM_ANIMSET_COPYMESHBONES, IDM_ANIMSET_EMPTYSET,
		IDM_ANIMSET_RENAMESEQ, IDM_ANIMSET_DELETESEQ, IDM_ANIMSET_COPYSEQNAME,
		IDM_ANIMSET_SEQAPPLYROT, IDM_ANIMSET_SEQREZERO, IDM_ANIMSET_SEQDELBEFORE, IDM_ANIMSET_SEQDELAFTER,
		IDM_ANIMSET_NOTIFYNEW, IDM_ANIMSET_NOTIFYSORT, IDM_ANIMSET_NOTIFYSHIFT, IDM_ANIMSET_NOTIFYREMOVE
	};
	for (INT Index = 0; Index < ARRAY_COUNT(Commands); ++Index)
	{
		Connect(Commands[Index], wxEVT_COMMAND_MENU_SELECTED,
			wxCommandEventHandler(WxAnimSetViewer::OnViewerCommand));
	}
}

void WxAnimSetViewer::OnViewerCommand(wxCommandEvent& Event)
{
	FASVViewportClient& Client = PreviewWindow->Client;
	const UBOOL Checked = Event.IsChecked();
	switch (Event.GetId())
	{
	case wxID_CLOSE: Close(); return;
	case IDM_ANIMSET_NEWANISMET: OnNewAnimSet(); break;
	case IDM_ANIMSET_IMPORTPSA: OnImportPSA(); break;
	case IDM_ANIMSET_VIEWBONES:
		PreviewSkelComp->bDisplayBones = Checked;
		PreviewSkelComp->BeginDeferredReattach();
		break;
	case IDM_ANIMSET_VIEWBONENAMES: Client.bShowBoneNames = Checked; break;
	case IDM_ANIMSET_VIEWFLOOR:
		if (EditorFloorComp) EditorFloorComp->SetHiddenEditor(!Checked);
		break;
	case IDM_ANIMSET_VIEWREFPOSE:
		PreviewSkelComp->bForceRefpose = Checked;
		PreviewSkelCompRaw->bForceRefpose = Checked;
		break;
	case IDM_ANIMSET_VIEWWIREFRAME:
		Client.ShowFlags = (Client.ShowFlags & ~SHOW_ViewMode_Mask)
			| (Checked ? SHOW_ViewMode_Wireframe : SHOW_ViewMode_Lit);
		break;
	case IDM_ANIMSET_VIEWGRID: Client.DrawHelper.bDrawGrid = Checked; break;
	case IDM_ANIMSET_VIEWBOUNDS:
		if (Checked) Client.ShowFlags |= SHOW_Bounds;
		else Client.ShowFlags &= ~SHOW_Bounds;
		break;
	case IDM_ANIMSET_ShowRawAnimation:
		PreviewSkelCompRaw->bDisplayBones = Checked;
		PreviewSkelCompRaw->BeginDeferredReattach();
		break;
	case IDM_ANIMSET_PLAYBUTTON: SetPlaying(!bPlayAnim); break;
	case IDM_ANIMSET_LOOPBUTTON:
		bLoopAnim = !bLoopAnim;
		PreviewAnimNode->bLooping = bLoopAnim;
		PreviewAnimNodeRaw->bLooping = bLoopAnim;
		RefreshPlayback();
		break;
	case IDM_ANIMSET_COPYMESHBONES: OnCopyMeshBoneNames(); break;
	case IDM_ANIMSET_EMPTYSET: OnEmptyAnimSet(); break;
	case IDM_ANIMSET_RENAMESEQ: OnRenameSequence(); break;
	case IDM_ANIMSET_DELETESEQ: OnDeleteSequence(); break;
	case IDM_ANIMSET_COPYSEQNAME: OnCopySequenceName(); break;
	case IDM_ANIMSET_SEQAPPLYROT: OnSequenceApplyRotation(); break;
	case IDM_ANIMSET_SEQREZERO: OnSequenceReZero(); break;
	case IDM_ANIMSET_SEQDELBEFORE: OnSequenceCrop(TRUE); break;
	case IDM_ANIMSET_SEQDELAFTER: OnSequenceCrop(FALSE); break;
	case IDM_ANIMSET_NOTIFYNEW: OnNewNotify(); break;
	case IDM_ANIMSET_NOTIFYSORT: OnSortNotifies(); break;
	case IDM_ANIMSET_NOTIFYSHIFT: OnShiftNotifies(); break;
	case IDM_ANIMSET_NOTIFYREMOVE: OnRemoveNotifies(); break;
	}
	UpdateViewport();
}

void WxAnimSetViewer::OnNewAnimSet()
{
	WxDlgPackageGroupName Dialog;
	const FString Package = SelectedAnimSet ? SelectedAnimSet->GetOutermost()->GetName() : TEXT("Animations");
	if (Dialog.ShowModal(Package, TEXT(""), TEXT("NewAnimSet")) != wxID_OK)
	{
		return;
	}
	UPackage* Outer = UObject::CreatePackage(NULL, *Dialog.GetPackage());
	if (!Dialog.GetGroup().IsEmpty())
	{
		Outer = UObject::CreatePackage(Outer, *Dialog.GetGroup());
	}
	const FName Name(*Dialog.GetObjectName());
	if (UObject::StaticFindObject(UObject::StaticClass(), Outer, *Dialog.GetObjectName()))
	{
		appMsgf(AMT_OK, TEXT("%s already exists."), *Dialog.GetObjectName());
		return;
	}
	UClass* Type = SelectedAnimSet ? SelectedAnimSet->GetClass() : UAnimSet::StaticClass();
	UAnimSet* Created = ConstructObject<UAnimSet>(Type, Outer, Name, RF_Public | RF_Standalone | RF_Transactional);
	if (SelectedSkelMesh)
	{
		Created->PreviewSkelMeshName = FName(*SelectedSkelMesh->GetPathName());
	}
	Created->MarkPackageDirty();
	SetSelectedAnimSet(Created);
}

void WxAnimSetViewer::OnImportPSA()
{
	if (!SelectedAnimSet)
	{
		return;
	}
	wxFileDialog Dialog(this, *LocalizeUnrealEd("ImportPSA"), wxEmptyString, wxEmptyString,
		TEXT("ActorX animation (*.psa)|*.psa"), wxFD_OPEN | wxFD_FILE_MUST_EXIST);
	if (Dialog.ShowModal() == wxID_OK)
	{
		UE3::RetailEditor::ImportPSAIntoAnimSet(SelectedAnimSet, Dialog.GetPath().c_str(), SelectedSkelMesh);
		SetSelectedAnimSet(SelectedAnimSet);
	}
}

void WxAnimSetViewer::OnRenameSequence()
{
	if (!SelectedAnimSeq)
	{
		return;
	}
	WxDlgGenericStringEntry Dialog;
	if (Dialog.ShowModal(TEXT("RenameSequence"), TEXT("AnimationSequenceName"),
		*SelectedAnimSeq->SequenceName.ToString()) == wxID_OK)
	{
		const FName Name(*Dialog.GetEnteredString());
		if (Name != NAME_None && !SelectedAnimSet->FindAnimSequence(Name))
		{
			SelectedAnimSeq->Modify();
			SelectedAnimSeq->SequenceName = Name;
			SelectedAnimSeq->MarkPackageDirty();
			SetSelectedSequence(SelectedAnimSeq);
			UpdateSequenceList();
		}
	}
}

void WxAnimSetViewer::OnDeleteSequence()
{
	if (SelectedAnimSeq && appMsgf(AMT_YesNo, TEXT("Delete %s?"), *SelectedAnimSeq->SequenceName.ToString()))
	{
		SelectedAnimSet->Modify();
		SelectedAnimSet->Sequences.RemoveItem(SelectedAnimSeq);
		SelectedAnimSet->MarkPackageDirty();
		SetSelectedAnimSet(SelectedAnimSet);
	}
}

void WxAnimSetViewer::OnEmptyAnimSet()
{
	if (SelectedAnimSet && appMsgf(AMT_YesNo, TEXT("Remove every sequence from %s?"), *SelectedAnimSet->GetName()))
	{
		SelectedAnimSet->Modify();
		SelectedAnimSet->Sequences.Empty();
		SelectedAnimSet->TrackBoneNames.Empty();
		SelectedAnimSet->LinkupCache.Empty();
		SelectedAnimSet->MarkPackageDirty();
		SetSelectedAnimSet(SelectedAnimSet);
	}
}

void WxAnimSetViewer::OnCopySequenceName()
{
	if (SelectedAnimSeq)
	{
		appClipboardCopy(*SelectedAnimSeq->SequenceName.ToString());
	}
}

void WxAnimSetViewer::OnCopyMeshBoneNames()
{
	if (SelectedSkelMesh)
	{
		FString Lines;
		for (INT Index = 0; Index < SelectedSkelMesh->RefSkeleton.Num(); ++Index)
		{
			Lines += SelectedSkelMesh->RefSkeleton(Index).Name.ToString() + LINE_TERMINATOR;
		}
		appClipboardCopy(*Lines);
	}
}

void WxAnimSetViewer::OnNewNotify()
{
	if (SelectedAnimSeq)
	{
		TArray<UClass*> Classes;
		wxArrayString Choices;
		for (TObjectIterator<UClass> It; It; ++It)
		{
			UClass* Class = *It;
			if (Class->IsChildOf(UAnimNotify::StaticClass()) && !Class->HasAnyClassFlags(CLASS_Abstract))
			{
				Classes.AddItem(Class);
				Choices.Add(*Class->GetName());
			}
		}
		wxSingleChoiceDialog Dialog(this, *LocalizeUnrealEd("NewNotify"), *LocalizeUnrealEd("Notifies"), Choices);
		if (Dialog.ShowModal() != wxID_OK)
		{
			return;
		}
		UClass* Class = Classes(Dialog.GetSelection());
		SelectedAnimSeq->Modify();
		FAnimNotifyEvent Notify(EC_EventParm);
		Notify.Time = PreviewAnimNode->CurrentTime;
		Notify.Notify = ConstructObject<UAnimNotify>(Class, SelectedAnimSeq, NAME_None, RF_Transactional);
		SelectedAnimSeq->Notifies.AddItem(Notify);
		OnSortNotifies();
	}
}

void WxAnimSetViewer::OnSortNotifies()
{
	if (SelectedAnimSeq)
	{
		SelectedAnimSeq->Modify();
		SelectedAnimSeq->SortNotifies();
		SelectedAnimSeq->MarkPackageDirty();
		RefreshSequenceProperties();
	}
}

void WxAnimSetViewer::OnShiftNotifies()
{
	if (!SelectedAnimSeq)
	{
		return;
	}
	wxTextEntryDialog Dialog(this, TEXT("Shift notifiers by seconds"), *LocalizeUnrealEd("ShiftNotifies"), TEXT("0"));
	if (Dialog.ShowModal() != wxID_OK)
	{
		return;
	}
	double Time;
	if (!Dialog.GetValue().ToDouble(&Time))
	{
		return;
	}
	SelectedAnimSeq->Modify();
	for (INT Index = 0; Index < SelectedAnimSeq->Notifies.Num(); ++Index)
	{
		FAnimNotifyEvent& Notify = SelectedAnimSeq->Notifies(Index);
		Notify.Time = Clamp(Notify.Time + FLOAT(Time), 0.f, SelectedAnimSeq->SequenceLength);
	}
	OnSortNotifies();
}

void WxAnimSetViewer::OnRemoveNotifies()
{
	if (SelectedAnimSeq && appMsgf(AMT_YesNo, TEXT("Remove all notifies from %s?"), *SelectedAnimSeq->SequenceName.ToString()))
	{
		SelectedAnimSeq->Modify();
		SelectedAnimSeq->Notifies.Empty();
		SelectedAnimSeq->MarkPackageDirty();
		RefreshSequenceProperties();
	}
}

void WxAnimSetViewer::OnSequenceApplyRotation()
{
	if (!CanEditAnimation(SelectedAnimSeq))
	{
		return;
	}
	const wxString Axes[] = { TEXT("X"), TEXT("Y"), TEXT("Z") };
	wxSingleChoiceDialog AxisDialog(this, TEXT("Choose rotation axis"), *LocalizeUnrealEd("ApplyRotation"),
		ARRAY_COUNT(Axes), Axes);
	if (AxisDialog.ShowModal() != wxID_OK)
	{
		return;
	}
	wxTextEntryDialog AngleDialog(this, TEXT("Rotation in degrees"), *LocalizeUnrealEd("ApplyRotation"), TEXT("0"));
	double Degrees;
	if (AngleDialog.ShowModal() != wxID_OK || !AngleDialog.GetValue().ToDouble(&Degrees))
	{
		return;
	}
	FVector Axis(0.f);
	Axis[AxisDialog.GetSelection()] = 1.f;
	const FQuat Rotation(Axis, FLOAT(Degrees) * (PI/180.f));
	SelectedAnimSeq->Modify();
	FRawAnimSequenceTrack& Track = SelectedAnimSeq->RawAnimData(0);
	for (INT Index = 0; Index < Track.PosKeys.Num(); ++Index)
	{
		Track.PosKeys(Index) = Rotation.RotateVector(Track.PosKeys(Index));
	}
	for (INT Index = 0; Index < Track.RotKeys.Num(); ++Index)
	{
		Track.RotKeys(Index) = Rotation * Track.RotKeys(Index);
	}
	InvalidateCompressedAnimation(*SelectedAnimSeq);
	RefreshSequenceProperties();
}

void WxAnimSetViewer::OnSequenceReZero()
{
	if (!CanEditAnimation(SelectedAnimSeq) || !PreviewSkelComp->SpaceBases.Num())
	{
		return;
	}
	FVector WorldOffset = PreviewSkelComp->LocalToWorld.TransformNormal(-PreviewSkelComp->SpaceBases(0).GetOrigin());
	WorldOffset.Z = 0.f;
	const FVector Offset = PreviewSkelComp->LocalToWorld.InverseTransformNormal(WorldOffset);
	SelectedAnimSeq->Modify();
	FRawAnimSequenceTrack& Track = SelectedAnimSeq->RawAnimData(0);
	for (INT Index = 0; Index < Track.PosKeys.Num(); ++Index)
	{
		Track.PosKeys(Index) += Offset;
	}
	InvalidateCompressedAnimation(*SelectedAnimSeq);
	RefreshSequenceProperties();
}

void WxAnimSetViewer::OnSequenceCrop(UBOOL bFromStart)
{
	if (!CanEditAnimation(SelectedAnimSeq))
	{
		return;
	}
	UAnimSequence& Sequence = *SelectedAnimSeq;
	const FLOAT Time = PreviewAnimNode->CurrentTime;
	if (Time <= 0.f || Time >= Sequence.SequenceLength || Sequence.NumFrames <= 1)
	{
		return;
	}
	const FLOAT NewLength = bFromStart ? Sequence.SequenceLength - Time : Time;
	Sequence.Modify();
	INT MostKeys = 1;
	for (INT TrackIndex = 0; TrackIndex < Sequence.RawAnimData.Num(); ++TrackIndex)
	{
		FRawAnimSequenceTrack& Track = Sequence.RawAnimData(TrackIndex);
		const INT Keys = Track.KeyTimes.Num();
		if (Keys <= 1)
		{
			continue;
		}
		INT Cut = 1;
		while (Cut < Keys - 1 && Track.KeyTimes(Cut) < Time)
		{
			++Cut;
		}
		const INT Start = bFromStart ? 0 : Cut;
		const INT Count = bFromStart ? Cut : Keys - Cut;
		if (Track.PosKeys.Num() == Keys) Track.PosKeys.Remove(Start, Count);
		if (Track.RotKeys.Num() == Keys) Track.RotKeys.Remove(Start, Count);
		Track.KeyTimes.Remove(Start, Count);
		for (INT KeyIndex = 0; KeyIndex < Track.KeyTimes.Num(); ++KeyIndex)
		{
			Track.KeyTimes(KeyIndex) = NewLength * KeyIndex / Track.KeyTimes.Num();
		}
		MostKeys = Max(MostKeys, Track.KeyTimes.Num());
	}
	for (INT Index = Sequence.Notifies.Num() - 1; Index >= 0; --Index)
	{
		FAnimNotifyEvent& Notify = Sequence.Notifies(Index);
		if ((bFromStart && Notify.Time < Time) || (!bFromStart && Notify.Time > Time))
		{
			Sequence.Notifies.Remove(Index);
		}
		else if (bFromStart)
		{
			Notify.Time -= Time;
		}
	}
	Sequence.SequenceLength = NewLength;
	Sequence.NumFrames = MostKeys;
	InvalidateCompressedAnimation(Sequence);
	SetSelectedSequence(&Sequence);
	SetPreviewPosition(bFromStart ? 0.f : NewLength);
}
