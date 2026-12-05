/*=============================================================================
	AnimSetViewerMain.cpp: AnimSet viewer main
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "RetailEditorFrame.h"
#include "AnimSetViewer.h"
#include "EngineAnimClasses.h"
#include "UnSelection.h"
#include "EngineMeshClasses.h"
#include "Properties.h"
#include "ResourceIDs.h"
#include "RetailAssetEditorLaunch.h"
#include "../Inc/ASVSkelComponent.h"

namespace
{
	const INT ASV_ScrubRange = 10000;
	const INT ASV_ControlBorder = 4;
	const INT ASV_MorphWeightRange = 100;
	const FColor ASV_OverlayColors[] = { FColor(255,215,215), FColor(215,255,215), FColor(215,215,255) };

	enum EASVPanelCommand
	{
		ASV_MeshUse = wxID_HIGHEST + 551,
		ASV_AnimSetUse,
		ASV_MorphSetUse,
		ASV_Overlay1Use,
		ASV_Overlay2Use,
		ASV_Overlay3Use,
		ASV_MorphTargetList,
		ASV_MorphWeight
	};

	wxComboBox* AddAssetRow(wxPanel* Panel, wxBoxSizer* Rows, const TCHAR* Label, INT Id,
		INT UseId, const wxBitmap& UseBitmap)
	{
		Rows->Add(new wxStaticText(Panel, wxID_ANY, Label), 0, wxLEFT | wxTOP, ASV_ControlBorder);
		wxBoxSizer* Row = new wxBoxSizer(wxHORIZONTAL);
		wxComboBox* Combo = new WxComboBox(Panel, Id, wxEmptyString, wxDefaultPosition,
			wxDefaultSize, 0, NULL, wxCB_READONLY | wxCB_SORT);
		Row->Add(Combo, 1, wxEXPAND);
		Row->Add(new wxBitmapButton(Panel, UseId, UseBitmap), 0, wxLEFT, ASV_ControlBorder);
		Rows->Add(Row, 0, wxEXPAND | wxALL, ASV_ControlBorder);
		return Combo;
	}

	WxPropertyWindow* AddPropertyPage(wxNotebook* Notebook, FNotifyHook* Hook, const TCHAR* Title)
	{
		WxPropertyWindow* Props = new WxPropertyWindow;
		Props->Create(Notebook, Hook);
		Notebook->AddPage(Props, Title);
		return Props;
	}
}

BEGIN_EVENT_TABLE(WxASVPreview, wxWindow)
	EVT_SIZE(WxASVPreview::OnSize)
END_EVENT_TABLE()

WxASVPreview::WxASVPreview(wxWindow* Parent, WxAnimSetViewer& Viewer)
	: wxWindow(Parent, wxID_ANY), Client(Viewer)
{
	Client.Viewport = GEngine->Client->CreateWindowChildViewport(&Client, (HWND)GetHandle());
	Client.Viewport->CaptureJoystickInput(FALSE);
}

WxASVPreview::~WxASVPreview()
{
	CloseViewport();
}

void WxASVPreview::CloseViewport()
{
	if (Client.Viewport)
	{
		GEngine->Client->CloseViewport(Client.Viewport);
		Client.Viewport = NULL;
	}
}

void WxASVPreview::OnSize(wxSizeEvent& Event)
{
	if (Client.Viewport)
	{
		const wxSize Size = GetClientSize();
		::MoveWindow((HWND)Client.Viewport->GetWindow(), 0, 0, Size.x, Size.y, TRUE);
	}
	Event.Skip();
}

FASVViewportClient::FASVViewportClient(WxAnimSetViewer& InViewer)
	: PreviewScene(FRotator(-8192,8192,0), 0.25f, 1.0f, TRUE)
	, bShowBoneNames(FALSE)
	, Viewer(InViewer)
{
	DrawHelper.bDrawPivot = FALSE;
	DrawHelper.bDrawWorldBox = FALSE;
	ShowFlags = (SHOW_DefaultEditor & ~SHOW_ViewMode_Mask) | SHOW_ViewMode_Lit;
	SetRealtime(TRUE);
}

FLinearColor FASVViewportClient::GetBackgroundColor()
{
	return FLinearColor(FColor(64,64,64));
}

void FASVViewportClient::Draw(const FSceneView* View, FPrimitiveDrawInterface* PDI)
{
	DrawHelper.Draw(View, PDI);
}

void FASVViewportClient::Draw(FViewport* InViewport, FCanvas* Canvas)
{
	FEditorLevelViewportClient::Draw(InViewport, Canvas);

	if (bShowBoneNames && Viewer.SelectedSkelMesh)
	{
		FSceneViewFamilyContext Family(InViewport, GetScene(), ShowFlags,
			GWorld->GetTimeSeconds(), GWorld->GetDeltaSeconds(), GWorld->GetRealTimeSeconds());
		const FSceneView* View = CalcSceneView(&Family);
		const USkeletalMeshComponent* Mesh = Viewer.PreviewSkelComp;
		const INT BoneCount = Min(Mesh->SpaceBases.Num(), Viewer.SelectedSkelMesh->RefSkeleton.Num());
		for (INT Bone = 0; Bone < BoneCount; ++Bone)
		{
			FVector2D Pixel;
			if (View->WorldToPixel(Mesh->LocalToWorld.TransformFVector(Mesh->SpaceBases(Bone).GetOrigin()), Pixel))
			{
				DrawString(Canvas, appRound(Pixel.X), appRound(Pixel.Y),
					*Viewer.SelectedSkelMesh->RefSkeleton(Bone).Name.ToString(), GEngine->SmallFont, FColor(255,255,255));
			}
		}
	}

	const UAnimSequence* Sequence = Viewer.SelectedAnimSeq;
	if (!Sequence || Sequence->SequenceLength <= 0.f)
	{
		return;
	}
	const FLOAT Left = 10.f;
	const FLOAT Right = InViewport->GetSizeX() - Left;
	const FLOAT TrackY = InViewport->GetSizeY() - 15.f;
	const FLOAT Scale = (Right - Left) / Sequence->SequenceLength;
	const FColor White(255,255,255);
	const FColor Pink(255,200,200);
	DrawLine2D(Canvas, FVector2D(Left, TrackY), FVector2D(Right, TrackY), White);
	DrawLine2D(Canvas, FVector2D(Left, TrackY - 5.f), FVector2D(Left, TrackY + 5.f), White);
	DrawLine2D(Canvas, FVector2D(Right, TrackY - 5.f), FVector2D(Right, TrackY + 5.f), White);
	for (INT Index = 0; Index < Sequence->Notifies.Num(); ++Index)
	{
		const FAnimNotifyEvent& Notify = Sequence->Notifies(Index);
		const FLOAT X = Left + Notify.Time * Scale;
		DrawLine2D(Canvas, FVector2D(X, TrackY - 5.f), FVector2D(X, TrackY), Pink);
		if (Notify.Comment != NAME_None)
		{
			DrawString(Canvas, appRound(X - 2.f), appRound(TrackY + 2.f),
				*Notify.Comment.ToString(), GEngine->SmallFont, Pink);
		}
	}
	const FLOAT CursorX = Left + Viewer.PreviewAnimNode->CurrentTime * Scale;
	DrawLine2D(Canvas, FVector2D(CursorX, TrackY - 9.f), FVector2D(CursorX, TrackY + 5.f), White);
}

void FASVViewportClient::Tick(FLOAT DeltaSeconds)
{
	FEditorLevelViewportClient::Tick(DeltaSeconds);
	Viewer.TickViewer(DeltaSeconds);
}

UBOOL FASVViewportClient::InputKey(FViewport* InViewport, INT ControllerId, FName Key,
	EInputEvent Event, FLOAT AmountDepressed, UBOOL bGamepad)
{
	if (Key == KEY_SpaceBar && Event == IE_Pressed)
	{
		Viewer.SetPlaying(!Viewer.bPlayAnim);
		return TRUE;
	}
	return FEditorLevelViewportClient::InputKey(InViewport, ControllerId, Key, Event, AmountDepressed, bGamepad);
}

BEGIN_EVENT_TABLE(WxAnimSetViewer, WxTrackableFrame)
	EVT_CLOSE(WxAnimSetViewer::OnClose)
	EVT_COMBOBOX(IDM_ANIMSET_SKELMESHCOMBO, WxAnimSetViewer::OnMeshSelected)
	EVT_COMBOBOX(IDM_ANIMSET_ANIMSETCOMBO, WxAnimSetViewer::OnAnimSetSelected)
	EVT_COMBOBOX(IDM_ANIMSET_MORPHSETCOMBO, WxAnimSetViewer::OnMorphSetSelected)
	EVT_COMBOBOX(IDM_ANIMSET_SKELMESHAUX1COMBO, WxAnimSetViewer::OnOverlaySelected)
	EVT_COMBOBOX(IDM_ANIMSET_SKELMESHAUX2COMBO, WxAnimSetViewer::OnOverlaySelected)
	EVT_COMBOBOX(IDM_ANIMSET_SKELMESHAUX3COMBO, WxAnimSetViewer::OnOverlaySelected)
	EVT_LISTBOX(IDM_ANIMSET_ANIMSEQLIST, WxAnimSetViewer::OnSequenceSelected)
	EVT_LISTBOX(ASV_MorphTargetList, WxAnimSetViewer::OnMorphTargetSelected)
	EVT_BUTTON(ASV_MeshUse, WxAnimSetViewer::OnUseBrowserSelection)
	EVT_BUTTON(ASV_AnimSetUse, WxAnimSetViewer::OnUseBrowserSelection)
	EVT_BUTTON(ASV_MorphSetUse, WxAnimSetViewer::OnUseBrowserSelection)
	EVT_BUTTON(ASV_Overlay1Use, WxAnimSetViewer::OnUseBrowserSelection)
	EVT_BUTTON(ASV_Overlay2Use, WxAnimSetViewer::OnUseBrowserSelection)
	EVT_BUTTON(ASV_Overlay3Use, WxAnimSetViewer::OnUseBrowserSelection)
	EVT_COMMAND_SCROLL(ASV_MorphWeight, WxAnimSetViewer::OnMorphWeightChanged)
	EVT_COMMAND_SCROLL(IDM_ANIMSET_TIMESCRUB, WxAnimSetViewer::OnTimeScrub)
	EVT_BUTTON(IDM_ANIMSET_PLAYBUTTON, WxAnimSetViewer::OnViewerCommand)
	EVT_BUTTON(IDM_ANIMSET_LOOPBUTTON, WxAnimSetViewer::OnViewerCommand)
END_EVENT_TABLE()

WxAnimSetViewer::WxAnimSetViewer(wxWindow* Parent, wxWindowID Id, USkeletalMesh* Mesh,
	UAnimSet* AnimSet, UMorphTargetSet* MorphSet)
	: WxTrackableFrame(Parent, Id, *LocalizeUnrealEd("AnimSetViewer"), wxDefaultPosition,
		wxSize(960, 720), wxDEFAULT_FRAME_STYLE | wxFRAME_FLOAT_ON_PARENT | wxFRAME_NO_TASKBAR)
	, FDockingParent(this)
	, MenuBar(new WxASVMenuBar)
	, SelectedAnimSeq(NULL), PreviewWindow(NULL), MeshProps(NULL), AnimSetProps(NULL), AnimSeqProps(NULL), SelectedSkelMesh(NULL), SelectedAnimSet(NULL), SelectedMorphSet(NULL)
	, EditorFloorComp(NULL), bLoopAnim(TRUE), bPlayAnim(FALSE), PlaybackSpeed(1.f)
{
	PlayBitmap.Load(TEXT("ASV_Play"));
	StopBitmap.Load(TEXT("ASV_Stop"));
	LoopBitmap.Load(TEXT("ASV_Loop"));
	NoLoopBitmap.Load(TEXT("ASV_NoLoop"));
	UseBitmap.Load(TEXT("Prop_Use"));
	SetMenuBar(MenuBar);
	BindMenuCommands();
	CreateStatusBar();

	CreateBrowser();
	CreateProperties();
	SkeletonTree = new WxTreeCtrl(this, wxID_ANY, NULL, wxTR_DEFAULT_STYLE | wxTR_HIDE_ROOT);
	PreviewWindow = new WxASVPreview(this, *this);
	AddDockingWindow(PreviewWindow, DH_None, NULL);
	AddDockingWindow(BrowserPanel, DH_Left, *LocalizeUnrealEd("Browser"), TEXT("Browser"));
	AddDockingWindow(PropNotebook, DH_Right, *LocalizeUnrealEd("Properties"), TEXT("Properties"));
	AddDockingWindow(SkeletonTree, DH_Right, *LocalizeUnrealEd("SkeletonTree"), TEXT("SkeletonTree"));
	AppendWindowMenu(MenuBar);
	LoadDockingLayout();

	PreviewAnimNode = ConstructObject<UAnimNodeSequence>(UAnimNodeSequence::StaticClass());
	PreviewAnimNodeRaw = ConstructObject<UAnimNodeSequence>(UAnimNodeSequence::StaticClass());
	PreviewAnimNodeRaw->bNoNotifies = TRUE;
	PreviewAnimTree = ConstructObject<UAnimTree>(UAnimTree::StaticClass());
	PreviewAnimTreeRaw = ConstructObject<UAnimTree>(UAnimTree::StaticClass());
	PreviewAnimTree->Children(0).Anim = PreviewAnimNode;
	PreviewAnimTreeRaw->Children(0).Anim = PreviewAnimNodeRaw;

	FPreviewScene& Scene = PreviewWindow->Client.PreviewScene;
	PreviewSkelComp = ConstructObject<UASVSkelComponent>(UASVSkelComponent::StaticClass());
	PreviewSkelComp->AnimSetViewerPtr = this;
	PreviewSkelComp->Animations = PreviewAnimTree;
	PreviewSkelComp->bDrawMesh = TRUE;
	PreviewSkelComp->bUpdateSkelWhenNotRendered = TRUE;
	Scene.AddComponent(PreviewSkelComp, FMatrix::Identity);

	PreviewSkelCompRaw = ConstructObject<UASVSkelComponent>(UASVSkelComponent::StaticClass());
	PreviewSkelCompRaw->AnimSetViewerPtr = this;
	PreviewSkelCompRaw->Animations = PreviewAnimTreeRaw;
	PreviewSkelCompRaw->bUseRawData = TRUE;
	PreviewSkelCompRaw->bRenderRawSkeleton = TRUE;
	PreviewSkelCompRaw->bDrawMesh = FALSE;
	PreviewSkelCompRaw->BoneColor = FColor(255,128,0);
	PreviewSkelCompRaw->bUpdateSkelWhenNotRendered = TRUE;
	Scene.AddComponent(PreviewSkelCompRaw, FMatrix::Identity);

	for (INT Slot = 0; Slot < ARRAY_COUNT(PreviewOverlay); ++Slot)
	{
		USkeletalMeshComponent* Overlay =
			ConstructObject<USkeletalMeshComponent>(USkeletalMeshComponent::StaticClass());
		Overlay->ParentAnimComponent = PreviewSkelComp;
		Overlay->WireframeColor = ASV_OverlayColors[Slot];
		Scene.AddComponent(Overlay, FMatrix::Identity);
		PreviewOverlay[Slot] = Overlay;
	}

	if (UStaticMesh* Floor = LoadObject<UStaticMesh>(NULL, TEXT("EditorMeshes.PhAT_FloorBox"), NULL, LOAD_NoWarn, NULL))
	{
		EditorFloorComp = ConstructObject<UStaticMeshComponent>(UStaticMeshComponent::StaticClass());
		EditorFloorComp->StaticMesh = Floor;
		EditorFloorComp->Scale = 4.f;
		Scene.AddComponent(EditorFloorComp, FMatrix::Identity);
		EditorFloorComp->SetHiddenEditor(TRUE);
	}
	PopulateMeshes();
	PopulateAnimSets();
	PopulateMorphSets();
	if (!Mesh && MorphSet)
	{
		Mesh = MorphSet->BaseSkelMesh;
	}
	if (!Mesh && AnimSet && AnimSet->PreviewSkelMeshName != NAME_None)
	{
		Mesh = LoadObject<USkeletalMesh>(NULL, *AnimSet->PreviewSkelMeshName.ToString(), NULL, LOAD_NoWarn, NULL);
	}
	if (!Mesh)
	{
		for (unsigned int Index = 0; Index < MeshCombo->GetCount(); ++Index)
		{
			USkeletalMesh* Candidate = static_cast<USkeletalMesh*>(MeshCombo->GetClientData(Index));
			if (Candidate && (!AnimSet || AnimSet->CanPlayOnSkeletalMesh(Candidate)))
			{
				Mesh = Candidate;
				break;
			}
		}
	}
	SetSelectedMesh(Mesh);
	SetSelectedAnimSet(AnimSet);
	SetSelectedMorphSet(MorphSet ? MorphSet : (Mesh && Mesh->PreviewMorphSets.Num() ? Mesh->PreviewMorphSets(0) : NULL));
	GCallbackEvent->Register(CALLBACK_ObjectPropertyChanged, this);
}

WxAnimSetViewer::~WxAnimSetViewer()
{
	GCallbackEvent->UnregisterAll(this);
	if (PreviewWindow)
	{
		PreviewWindow->CloseViewport();
	}
}

void WxAnimSetViewer::CreateBrowser()
{
	BrowserPanel = new wxPanel(this, wxID_ANY);
	wxBoxSizer* Sizer = new wxBoxSizer(wxVERTICAL);
	BrowserPanel->SetSizer(Sizer);
	wxNotebook* Notebook = new wxNotebook(BrowserPanel, wxID_ANY);
	Sizer->Add(Notebook, 1, wxEXPAND);

	wxPanel* MeshPage = new wxPanel(Notebook, wxID_ANY);
	wxBoxSizer* MeshRows = new wxBoxSizer(wxVERTICAL);
	MeshPage->SetSizer(MeshRows);
	Notebook->AddPage(MeshPage, *LocalizeUnrealEd("SkelMesh"));
	MeshCombo = AddAssetRow(MeshPage, MeshRows, *LocalizeUnrealEd("SkeletalMesh"),
		IDM_ANIMSET_SKELMESHCOMBO, ASV_MeshUse, UseBitmap);
	OverlayCombos[0] = AddAssetRow(MeshPage, MeshRows, *LocalizeUnrealEd("ExtraMesh1"),
		IDM_ANIMSET_SKELMESHAUX1COMBO, ASV_Overlay1Use, UseBitmap);
	OverlayCombos[1] = AddAssetRow(MeshPage, MeshRows, *LocalizeUnrealEd("ExtraMesh2"),
		IDM_ANIMSET_SKELMESHAUX2COMBO, ASV_Overlay2Use, UseBitmap);
	OverlayCombos[2] = AddAssetRow(MeshPage, MeshRows, *LocalizeUnrealEd("ExtraMesh3"),
		IDM_ANIMSET_SKELMESHAUX3COMBO, ASV_Overlay3Use, UseBitmap);

	wxPanel* AnimPage = new wxPanel(Notebook, wxID_ANY);
	wxBoxSizer* AnimRows = new wxBoxSizer(wxVERTICAL);
	AnimPage->SetSizer(AnimRows);
	Notebook->AddPage(AnimPage, *LocalizeUnrealEd("Anim"));
	AnimSetCombo = AddAssetRow(AnimPage, AnimRows, *LocalizeUnrealEd("AnimSet"),
		IDM_ANIMSET_ANIMSETCOMBO, ASV_AnimSetUse, UseBitmap);
	AnimRows->Add(new wxStaticText(AnimPage, wxID_ANY, *LocalizeUnrealEd("AnimationSequences")),
		0, wxLEFT | wxTOP, ASV_ControlBorder);
	AnimSeqList = new wxListBox(AnimPage, IDM_ANIMSET_ANIMSEQLIST, wxDefaultPosition,
		wxDefaultSize, 0, NULL, wxLB_SORT);
	AnimRows->Add(AnimSeqList, 1, wxEXPAND | wxALL, ASV_ControlBorder);

	wxPanel* MorphPage = new wxPanel(Notebook, wxID_ANY);
	wxBoxSizer* MorphRows = new wxBoxSizer(wxVERTICAL);
	MorphPage->SetSizer(MorphRows);
	Notebook->AddPage(MorphPage, *LocalizeUnrealEd("Morph"));
	MorphSetCombo = AddAssetRow(MorphPage, MorphRows, *LocalizeUnrealEd("MorphTargetSet"),
		IDM_ANIMSET_MORPHSETCOMBO, ASV_MorphSetUse, UseBitmap);
	MorphRows->Add(new wxStaticText(MorphPage, wxID_ANY, *LocalizeUnrealEd("MorphTargets")),
		0, wxLEFT | wxTOP, ASV_ControlBorder);
	MorphTargetList = new wxListBox(MorphPage, ASV_MorphTargetList);
	MorphRows->Add(MorphTargetList, 1, wxEXPAND | wxALL, ASV_ControlBorder);
	MorphWeightSlider = new wxSlider(MorphPage, ASV_MorphWeight, 0, 0, ASV_MorphWeightRange);
	MorphRows->Add(MorphWeightSlider, 0, wxEXPAND | wxALL, ASV_ControlBorder);

	wxBoxSizer* Playback = new wxBoxSizer(wxHORIZONTAL);
	PlayButton = new wxBitmapButton(BrowserPanel, IDM_ANIMSET_PLAYBUTTON, PlayBitmap);
	LoopButton = new wxBitmapButton(BrowserPanel, IDM_ANIMSET_LOOPBUTTON, LoopBitmap);
	TimeSlider = new wxSlider(BrowserPanel, IDM_ANIMSET_TIMESCRUB, 0, 0, ASV_ScrubRange);
	Playback->Add(PlayButton, 0);
	Playback->Add(LoopButton, 0);
	Playback->Add(TimeSlider, 1, wxALIGN_CENTER_VERTICAL);
	Sizer->Add(Playback, 0, wxEXPAND | wxALL, ASV_ControlBorder);
}

void WxAnimSetViewer::CreateProperties()
{
	PropNotebook = new wxNotebook(this, wxID_ANY);
	MeshProps = AddPropertyPage(PropNotebook, this, *LocalizeUnrealEd("Mesh"));
	AnimSetProps = AddPropertyPage(PropNotebook, this, *LocalizeUnrealEd("AnimSet"));
	AnimSeqProps = AddPropertyPage(PropNotebook, this, *LocalizeUnrealEd("AnimSequence"));
}

void WxAnimSetViewer::Serialize(FArchive& Ar)
{
	Ar << SelectedSkelMesh << SelectedAnimSet << SelectedAnimSeq << SelectedMorphSet;
	if (PreviewWindow)
	{
		Ar << PreviewWindow->Client.PreviewScene;
	}
}

void WxAnimSetViewer::NotifyPostChange(void*, UProperty*)
{
	UpdateViewport();
}

void WxAnimSetViewer::NotifyDestroy(void* Src)
{
	if (Src == MeshProps) MeshProps = NULL;
	if (Src == AnimSetProps) AnimSetProps = NULL;
	if (Src == AnimSeqProps) AnimSeqProps = NULL;
}

void WxAnimSetViewer::Send(ECallbackEventType Type, UObject* Object)
{
	if (Type == CALLBACK_ObjectPropertyChanged && Object == SelectedAnimSeq)
	{
		RefreshSequenceProperties();
		UpdateViewport();
	}
}

const TCHAR* WxAnimSetViewer::GetDockingParentName() const
{
	return TEXT("AnimSetViewer");
}

const INT WxAnimSetViewer::GetDockingParentVersion() const
{
	return 0;
}

void WxAnimSetViewer::OnClose(wxCloseEvent& Event)
{
	SaveDockingLayout();
	if (MeshProps) MeshProps->FinalizeValues();
	if (AnimSetProps) AnimSetProps->FinalizeValues();
	if (AnimSeqProps) AnimSeqProps->FinalizeValues();
	Event.Skip();
}

void WxAnimSetViewer::OnUseBrowserSelection(wxCommandEvent& Event)
{
	USelection* Selection = GEditor->GetSelectedObjects();
	switch (Event.GetId())
	{
	case ASV_MeshUse:
		SetSelectedMesh(Selection->GetTop<USkeletalMesh>());
		break;
	case ASV_AnimSetUse:
		SetSelectedAnimSet(Selection->GetTop<UAnimSet>());
		break;
	case ASV_MorphSetUse:
		SetSelectedMorphSet(Selection->GetTop<UMorphTargetSet>());
		break;
	case ASV_Overlay1Use:
	case ASV_Overlay2Use:
	case ASV_Overlay3Use:
		SetOverlayMesh(Event.GetId() - ASV_Overlay1Use, Selection->GetTop<USkeletalMesh>());
		break;
	}
}

void UE3::RetailUnrealEd::OpenMorphTargetEditor(wxWindow* Parent, UMorphTargetSet* MorphSet)
{
	(new WxAnimSetViewer(Parent, wxID_ANY, NULL, NULL, MorphSet))->Show(TRUE);
}
