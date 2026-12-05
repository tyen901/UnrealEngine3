#include "RetailEditorFrame.h"
#include "RetailEditorModes.h"
#include "RetailMatineeTrackSelection.h"
#include "RetailUnrealEdEngine.h"
#include "EngineSequenceClassesProfile.h"
#include "EngineInterpolationClasses.h"
#include "EngineCameraClasses.h"
#include "UnSelection.h"
#include <wx/timer.h>
#include "ScopedTransaction.h"
#include "Properties.h"
#include "UnCanvas.h"
#include "UnKeys.h"

#if SUPPORTS_PRAGMA_PACK
#pragma pack(push, 4)
#endif
#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO
#include "UnrealEdInterpTrackClasses.inl"
#if SUPPORTS_PRAGMA_PACK
#pragma pack(pop)
#endif

namespace UE3::RetailUnrealEd
{
namespace
{
constexpr INT LabelWidth = 140;
constexpr INT GroupHeadHeight = 24;
constexpr INT TrackHeight = 32;
constexpr INT TimelineHeight = 40;
constexpr INT NavigatorHeight = 24;
constexpr INT TimelineBarHeight = TimelineHeight + NavigatorHeight;

class WxInterpEd final : public wxFrame, private FViewportClient, private FNotifyHook
{
public:
	WxInterpEd(wxWindow* Parent, USeqAct_Interp& Action, UInterpGroup* CameraGroup,
		const FMatineeCameraEdit& InCameraEdit)
		: wxFrame(Parent, wxID_ANY, TEXT("Matinee"), wxDefaultPosition, wxSize(800, 800),
			wxDEFAULT_FRAME_STYLE | wxFRAME_FLOAT_ON_PARENT | wxFRAME_NO_TASKBAR)
		, Interp(&Action)
		, CameraEdit(InCameraEdit)
		, PlaybackTimer(this)
	{
		Interp->InitInterp();
		IData = Interp->InterpData;
		check(IData);
		Interp->SetFlags(RF_Transactional);
		IData->SetFlags(RF_Transactional);
		for (INT GroupIndex = 0; GroupIndex < IData->InterpGroups.Num(); ++GroupIndex)
		{
			UInterpGroup* Group = IData->InterpGroups(GroupIndex);
			Group->SetFlags(RF_Transactional);
			for (INT TrackIndex = 0; TrackIndex < Group->InterpTracks.Num(); ++TrackIndex)
				Group->InterpTracks(TrackIndex)->SetFlags(RF_Transactional);
		}
		for (INT Index = 0; Index < Interp->GroupInst.Num(); ++Index)
			Interp->GroupInst(Index)->SaveGroupActorState();
		CamViewGroup = CameraGroup ? CameraGroup : IData->FindDirectorGroup();
		Interp->UpdateInterp(0.f, TRUE, TRUE);
		UpdateCameraToGroup();

		wxSplitterWindow* Splitter = new wxSplitterWindow(this, wxID_ANY);
		ViewportHolder = new WxViewportHolder(Splitter, wxID_ANY, 0);
		PropertyWindow = new WxPropertyWindow;
		PropertyWindow->Create(Splitter, this);
		Splitter->SplitHorizontally(ViewportHolder, PropertyWindow, 600);
		wxBoxSizer* Sizer = new wxBoxSizer(wxVERTICAL);
		Sizer->Add(Splitter, 1, wxEXPAND);
		SetSizer(Sizer);
		Viewport = GEngine->Client->CreateWindowChildViewport(this, ViewportHolder->GetHandle());
		check(Viewport);
		ViewportHolder->SetViewport(Viewport);
		Viewport->CaptureJoystickInput(FALSE);
		ActorSelectionChange();
	}

	FMatineeTrackSelection GetSelection() const
	{
		return { *Interp, *IData, ActiveGroup };
	}

	void Serialize(FArchive& Ar)
	{
		Ar << Interp << IData << ActiveGroup << CamViewGroup << CameraEdit.Asset << CameraEdit.Camera;
	}

	void ActorSelectionChange()
	{
		if (bSelectingBoundActor)
			return;

		AActor* SingleActor = NULL;
		for (FSelectionIterator It(*GEditor->GetSelectedActors()); It; ++It)
		{
			if (SingleActor)
			{
				SetActiveTrack(NULL, INDEX_NONE);
				return;
			}
			SingleActor = static_cast<AActor*>(*It);
		}
		UInterpGroupInst* GroupInst = SingleActor ? Interp->FindGroupInst(SingleActor) : NULL;
		SetActiveTrack(GroupInst ? GroupInst->Group : NULL, INDEX_NONE);
	}

private:
	void SetActiveTrack(UInterpGroup* Group, INT TrackIndex)
	{
		if (Group == ActiveGroup && TrackIndex == ActiveTrackIndex)
			return;

		check(Group ? TrackIndex == INDEX_NONE || Group->InterpTracks.IsValidIndex(TrackIndex)
			: TrackIndex == INDEX_NONE);
		ActiveGroup = Group;
		ActiveTrackIndex = TrackIndex;
		SelectedKeyIndex = INDEX_NONE;

		UInterpGroupInst* GroupInst = Group ? Interp->FindFirstGroupInst(Group) : NULL;
		AActor* BoundActor = GroupInst ? GroupInst->GetGroupActor() : NULL;
		if (!Group || (BoundActor && !GEditor->GetSelectedActors()->IsSelected(BoundActor)))
		{
			TGuardValue<UBOOL> Selecting(bSelectingBoundActor, TRUE);
			GUnrealEd->SelectNone(FALSE, TRUE);
			if (BoundActor)
				GUnrealEd->SelectActor(BoundActor, TRUE, NULL, TRUE);
			else
				GUnrealEd->NoteSelectionChange();
		}
		UObject* Selected = GetActiveTrack();
		if (!Selected)
			Selected = ActiveGroup;
		PropertyWindow->SetObject(Selected, TRUE, TRUE, TRUE, FALSE);
		Viewport->Invalidate();
	}

	void UpdateCameraToGroup()
	{
		if (!CamViewGroup)
			return;

		AActor* Viewed = NULL;
		FLOAT FadeAmount = 0.f;
		if (UInterpGroupDirector* Director = Cast<UInterpGroupDirector>(CamViewGroup))
		{
			Viewed = Interp->FindViewedActor();
			if (UInterpTrackFade* FadeTrack = Director->GetFadeTrack())
				FadeAmount = FadeTrack->GetFadeAmountAtTime(Interp->Position);
			if (UInterpTrackSlomo* SlomoTrack = Director->GetSlomoTrack())
				GWorld->GetWorldInfo()->TimeDilation = SlomoTrack->GetSlomoFactorAtTime(Interp->Position);
		}
		else if (UInterpGroupInst* GroupInst = Interp->FindFirstGroupInst(CamViewGroup))
			Viewed = GroupInst->GetGroupActor();

		ACameraActor* Camera = Cast<ACameraActor>(Viewed);
		for (INT Index = 0; Index < GEditor->ViewportClients.Num(); ++Index)
		{
			FEditorLevelViewportClient* Client = GEditor->ViewportClients(Index);
			if (!Client || !Client->IsPerspective())
				continue;
			if (Viewed)
			{
				Client->ViewLocation = Viewed->Location;
				Client->ViewRotation = Viewed->Rotation;
			}
			Client->bConstrainAspectRatio = Camera && Camera->bConstrainAspectRatio;
			if (Camera)
				Client->AspectRatio = Camera->AspectRatio;
			Client->ViewFOV = Camera ? Camera->FOVAngle : GEditor->FOVAngle;
			Client->FadeAmount = FadeAmount;
			Client->bEnableFading = TRUE;
		}
	}

	void SetInterpPosition(FLOAT NewPosition)
	{
		Interp->UpdateInterp(Clamp(NewPosition, 0.f, IData->InterpLength), TRUE, TRUE);
		UpdateCameraToGroup();
		Viewport->Invalidate();
		GEditor->RedrawLevelEditingViewports();
	}

	UInterpTrack* GetActiveTrack() const
	{
		return ActiveGroup && ActiveGroup->InterpTracks.IsValidIndex(ActiveTrackIndex)
			? ActiveGroup->InterpTracks(ActiveTrackIndex) : NULL;
	}

	void AddKey()
	{
		UInterpTrack* Track = GetActiveTrack();
		if (!Track)
			return;
		UInterpGroupInst* GroupInst = Interp->FindFirstGroupInst(ActiveGroup);
		check(GroupInst && GroupInst->TrackInst.IsValidIndex(ActiveTrackIndex));
		UInterpTrackInst* TrackInst = GroupInst->TrackInst(ActiveTrackIndex);
		check(TrackInst);

		UClass* HelperClass = LoadClass<UInterpTrackHelper>(NULL, *Track->GetEdHelperClassName(),
			NULL, LOAD_None, NULL);
		UInterpTrackHelper* Helper = HelperClass ? HelperClass->GetDefaultObject<UInterpTrackHelper>() : NULL;
		if (Helper && !Helper->PreCreateKeyframe(Track, Interp->Position))
			return;

		const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("AddKey")));
		Track->Modify();
		const INT KeyIndex = Track->AddKeyframe(Interp->Position, TrackInst, CIM_CurveAuto);
		if (KeyIndex != INDEX_NONE)
		{
			if (Helper)
				Helper->PostCreateKeyframe(Track, KeyIndex);
			SelectedKeyIndex = KeyIndex;
			SetInterpPosition(Track->GetKeyframeTime(KeyIndex));
			Track->MarkPackageDirty();
		}
	}

	template<class Visitor>
	void VisitRows(Visitor Visit) const
	{
		INT Y = 0;
		for (INT GroupIndex = 0; GroupIndex < IData->InterpGroups.Num(); ++GroupIndex)
		{
			UInterpGroup* Group = IData->InterpGroups(GroupIndex);
			Visit(*Group, INDEX_NONE, Y, GroupHeadHeight);
			Y += GroupHeadHeight;
			if (!Group->bCollapsed)
			{
				for (INT TrackIndex = 0; TrackIndex < Group->InterpTracks.Num(); ++TrackIndex)
				{
					Visit(*Group, TrackIndex, Y, TrackHeight);
					Y += TrackHeight;
				}
			}
		}
	}

	FLOAT PixelsPerSecond(const FViewport& View) const
	{
		return FLOAT(Max(1, INT(View.GetSizeX()) - LabelWidth)) / Max(KINDA_SMALL_NUMBER, IData->InterpLength);
	}

	void Draw(FViewport* View, FCanvas* Canvas) override
	{
		const INT Width = View->GetSizeX();
		const INT Height = View->GetSizeY();
		const INT Bottom = Max(0, Height - TimelineBarHeight);
		const FLOAT Scale = PixelsPerSecond(*View);
		Clear(Canvas, FLinearColor(FColor(60, 60, 60)));
		DrawTile(Canvas, LabelWidth, Bottom, Max(0, Width - LabelWidth), TimelineHeight,
			0, 0, 1, 1, FLinearColor(FColor(100, 100, 100)));
		VisitRows([&](const UInterpGroup& Group, INT TrackIndex, INT Y, INT RowHeight)
		{
			if (Y + RowHeight > Bottom)
				return;
			const UBOOL bGroup = TrackIndex == INDEX_NONE;
			const UInterpTrack* Track = bGroup ? NULL : Group.InterpTracks(TrackIndex);
			const UBOOL bActive = &Group == ActiveGroup && (bGroup || TrackIndex == ActiveTrackIndex);
			const FColor LabelColor = bActive ? FColor(255, 100, 0) :
				(bGroup ? FColor(160, 160, 160) : FColor(220, 220, 220));
			DrawTile(Canvas, 0, Y, LabelWidth, RowHeight - 1, 0, 0, 1, 1, FLinearColor(LabelColor));
			DrawString(Canvas, bGroup ? 4 : 15, Y + 4,
				bGroup ? *Group.GroupName.ToString() : *Track->TrackTitle, GEngine->SmallFont, FLinearColor::Black);
			if (!Track)
				return;
			for (INT Index = 0; Index < Track->GetNumKeyframes(); ++Index)
			{
				const FLOAT X = LabelWidth + Track->GetKeyframeTime(Index) * Scale;
				const FLinearColor KeyColor(bActive && Index == SelectedKeyIndex ? FColor(255, 100, 0) : Group.GroupColor);
				DrawTile(Canvas, X - 2, Y + 4, 4, RowHeight - 9, 0, 0, 1, 1, KeyColor);
			}
		});
		const FLOAT X = LabelWidth + Interp->Position * Scale;
		DrawLine2D(Canvas, FVector2D(X, 0), FVector2D(X, Bottom + TimelineHeight),
			FLinearColor(FColor(255, 222, 206)));
	}

	UBOOL InputKey(FViewport* View, INT, FName Key, EInputEvent Event, FLOAT, UBOOL) override
	{
		if (Event != IE_Pressed)
			return FALSE;
		if (Key == KEY_Enter)
		{
			AddKey();
			return TRUE;
		}
		if (Key == KEY_SpaceBar)
		{
			if (Interp->bIsPlaying)
			{
				Interp->Stop();
				PlaybackTimer.Stop();
			}
			else
			{
				Interp->Play();
				LastTickSeconds = appSeconds();
				PlaybackTimer.Start(1000 / 60);
			}
			return TRUE;
		}
		if (Key != KEY_LeftMouseButton)
			return FALSE;
		const INT X = View->GetMouseX();
		const INT Y = View->GetMouseY();
		const INT Bottom = INT(View->GetSizeY()) - TimelineBarHeight;
		const FLOAT Scale = PixelsPerSecond(*View);
		if (Y >= Bottom && X >= LabelWidth)
		{
			Interp->Stop();
			PlaybackTimer.Stop();
			SetInterpPosition((X - LabelWidth) / Scale);
			return TRUE;
		}

		UBOOL bFound = FALSE;
		VisitRows([&](UInterpGroup& Group, INT TrackIndex, INT RowY, INT RowHeight)
		{
			if (Y < RowY || Y >= RowY + RowHeight)
				return;
			bFound = TRUE;
			SetActiveTrack(&Group, TrackIndex);
			if (X < LabelWidth || TrackIndex == INDEX_NONE)
				return;
			UInterpTrack* Track = Group.InterpTracks(TrackIndex);
			for (INT Index = 0; Index < Track->GetNumKeyframes(); ++Index)
			{
				const FLOAT KeyTime = Track->GetKeyframeTime(Index);
				if (Abs(FLOAT(X) - LabelWidth - KeyTime * Scale) <= 2.f)
				{
					SelectedKeyIndex = Index;
					SetInterpPosition(KeyTime);
					break;
				}
			}
		});
		if (!bFound)
			SetActiveTrack(NULL, INDEX_NONE);
		return TRUE;
	}

	void OnTimer(wxTimerEvent&)
	{
		const DOUBLE Now = appSeconds();
		const FLOAT DeltaSeconds = FLOAT(Now - LastTickSeconds);
		LastTickSeconds = Now;
		Interp->StepInterp(DeltaSeconds * GWorld->GetWorldInfo()->TimeDilation, TRUE);
		UpdateCameraToGroup();
		if (!Interp->bIsPlaying)
			PlaybackTimer.Stop();
		Viewport->Invalidate();
		GEditor->RedrawLevelEditingViewports();
	}

	void OnClose(wxCloseEvent&);

	USeqAct_Interp* Interp;
	UInterpData* IData = NULL;
	UInterpGroup* ActiveGroup = NULL;
	UInterpGroup* CamViewGroup = NULL;
	INT ActiveTrackIndex = INDEX_NONE;
	INT SelectedKeyIndex = INDEX_NONE;
	FViewport* Viewport = NULL;
	WxViewportHolder* ViewportHolder = NULL;
	WxPropertyWindow* PropertyWindow = NULL;
	FMatineeCameraEdit CameraEdit;
	UBOOL bSelectingBoundActor = FALSE;
	wxTimer PlaybackTimer;
	DOUBLE LastTickSeconds = 0.0;
	DECLARE_EVENT_TABLE()
};

class FEdModeInterpEdit final : public FEdMode
{
public:
	FEdModeInterpEdit() : FEdMode(EM_InterpEdit, TEXT("InterpEdit")) {}

	void InitInterpMode(wxWindow& Parent, USeqAct_Interp& Action, UInterpGroup* CameraGroup,
		const FMatineeCameraEdit& CameraEdit)
	{
		check(!InterpEd);
		Interp = &Action;
		InterpEd = new WxInterpEd(&Parent, Action, CameraGroup, CameraEdit);
		InterpEd->Show(true);
	}

	void Exit() override
	{
		Interp = NULL;
		if (WxInterpEd* Window = InterpEd)
		{
			InterpEd = NULL;
			Window->Close(true);
		}
		FEdMode::Exit();
	}

	void Serialize(FArchive& Ar) override
	{
		FEdMode::Serialize(Ar);
		Ar << Interp;
		if (InterpEd)
			InterpEd->Serialize(Ar);
	}

	void ActorSelectionChangeNotify() override
	{
		if (InterpEd)
			InterpEd->ActorSelectionChange();
	}

	USeqAct_Interp* Interp = NULL;
	WxInterpEd* InterpEd = NULL;
};

FEdModeInterpEdit* GetActiveInterpEditMode()
{
	FEdMode* Mode = GEditorModeTools().GetCurrentMode();
	return Mode && Mode->GetID() == EM_InterpEdit ? static_cast<FEdModeInterpEdit*>(Mode) : NULL;
}

void WxInterpEd::OnClose(wxCloseEvent&)
{
	PlaybackTimer.Stop();
	PropertyWindow->NotifyHook = NULL;
	PropertyWindow->SetObject(NULL, FALSE, FALSE, FALSE, FALSE);
	ViewportHolder->SetViewport(NULL);
	GEngine->Client->CloseViewport(Viewport);
	Viewport = NULL;

	Interp->Stop();
	if (CamViewGroup)
	{
		for (INT Index = 0; Index < GEditor->ViewportClients.Num(); ++Index)
		{
			FEditorLevelViewportClient* Client = GEditor->ViewportClients(Index);
			if (Client && Client->IsPerspective())
			{
				Client->ViewRotation.Roll = 0;
				Client->bEnableFading = FALSE;
				Client->bConstrainAspectRatio = FALSE;
				Client->ViewFOV = GEditor->FOVAngle;
			}
		}
	}
	for (INT Index = 0; Index < Interp->GroupInst.Num(); ++Index)
		Interp->GroupInst(Index)->RestoreGroupActorState();
	if (CameraEdit.Finish)
	{
		check(CameraEdit.Asset && CameraEdit.Camera);
		CameraEdit.Finish(*CameraEdit.Asset, *Interp, *CameraEdit.Camera);
	}
	Interp->GroupInst.Empty();
	Interp->InterpData = NULL;
	Interp->Position = 0.f;

	FEdModeInterpEdit* Mode = GetActiveInterpEditMode();
	if (Mode && Mode->InterpEd == this)
	{
		Mode->InterpEd = NULL;
		GEditorModeTools().SetCurrentMode(EM_Default);
	}
	Destroy();
}

BEGIN_EVENT_TABLE(WxInterpEd, wxFrame)
	EVT_CLOSE(WxInterpEd::OnClose)
	EVT_TIMER(wxID_ANY, WxInterpEd::OnTimer)
END_EVENT_TABLE()
}

void FEditorModeTools::AddInterpEditMode()
{
	check(!FindMode(EM_InterpEdit));
	Modes.AddItem(new FEdModeInterpEdit);
}

FMatineeTrackSelection GetMatineeTrackSelection()
{
	const FEdModeInterpEdit* Mode = GetActiveInterpEditMode();
	check(Mode && Mode->InterpEd);
	return Mode->InterpEd->GetSelection();
}

void OpenMatinee(wxWindow& Parent, USeqAct_Interp& Action, UInterpGroup* CameraGroup,
	const FMatineeCameraEdit& CameraEdit)
{
	if (!Action.FindInterpDataFromVariable())
	{
		appMsgf(AMT_OK, TEXT("Matinee action must have Matinee Data attached before being edited."));
		return;
	}

	FEditorModeTools& Modes = GEditorModeTools();
	if (Modes.GetCurrentModeID() == EM_InterpEdit)
		Modes.SetCurrentMode(EM_Default);
	Modes.SetCurrentMode(EM_InterpEdit);
	FEdModeInterpEdit* Mode = GetActiveInterpEditMode();
	check(Mode);
	Mode->InitInterpMode(Parent, Action, CameraGroup, CameraEdit);
}
}
