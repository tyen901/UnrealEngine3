#pragma once

#include "DockingParent.h"
#include "PreviewScene.h"

class UAnimNodeSequence;
class UAnimSequence;
class UAnimSet;
class UAnimTree;
class UASVSkelComponent;
class UMorphTargetSet;
class USkeletalMesh;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class WxAnimSetViewer;
class WxPropertyWindow;

class FASVViewportClient : public FEditorLevelViewportClient
{
public:
	explicit FASVViewportClient(WxAnimSetViewer& Viewer);
	FSceneInterface* GetScene() override { return PreviewScene.GetScene(); }
	FLinearColor GetBackgroundColor() override;
	void Draw(FViewport* Viewport, FCanvas* Canvas) override;
	void Draw(const FSceneView* View, FPrimitiveDrawInterface* PDI) override;
	void Tick(FLOAT DeltaSeconds) override;
	UBOOL InputKey(FViewport* Viewport, INT ControllerId, FName Key, EInputEvent Event,
		FLOAT AmountDepressed = 1.f, UBOOL bGamepad = FALSE) override;

	FPreviewScene PreviewScene;
	FEditorCommonDrawHelper DrawHelper;
	UBOOL bShowBoneNames;

private:
	WxAnimSetViewer& Viewer;
};

class WxASVPreview : public wxWindow
{
public:
	WxASVPreview(wxWindow* Parent, WxAnimSetViewer& Viewer);
	~WxASVPreview() override;
	void CloseViewport();

	FASVViewportClient Client;

private:
	void OnSize(wxSizeEvent& Event);
	DECLARE_EVENT_TABLE()
};

class WxASVMenuBar : public wxMenuBar
{
public:
	WxASVMenuBar();
	wxMenu* NotifyMenu;
};

class WxAnimSetViewer : public WxTrackableFrame, public FNotifyHook,
	public FSerializableObject, public FDockingParent, public FCallbackEventDevice
{
public:
	WxAnimSetViewer(wxWindow* Parent, wxWindowID Id, USkeletalMesh* Mesh,
		UAnimSet* AnimSet, UMorphTargetSet* MorphSet);
	~WxAnimSetViewer() override;

	void Serialize(FArchive& Ar) override;
	void NotifyPostChange(void* Src, UProperty* Property) override;
	void NotifyDestroy(void* Src) override;
	void Send(ECallbackEventType InType, UObject* InObject) override;
	const TCHAR* GetDockingParentName() const override;
	const INT GetDockingParentVersion() const override;

	WxASVMenuBar* MenuBar;
	UAnimSequence* SelectedAnimSeq;

protected:
	void RefreshSequenceProperties();

private:
	friend class FASVViewportClient;

	void CreateBrowser();
	void BindMenuCommands();
	void CreateProperties();
	void PopulateMeshes();
	void PopulateAnimSets();
	void PopulateMorphSets();
	void UpdateSequenceList();
	void UpdateSkeletonTree();
	void UpdateMorphTargetList();
	void SetSelectedMesh(USkeletalMesh* Mesh);
	void SetSelectedAnimSet(UAnimSet* AnimSet);
	void SetSelectedSequence(UAnimSequence* Sequence);
	void SetSelectedMorphSet(UMorphTargetSet* MorphSet);
	void SetOverlayMesh(INT Slot, USkeletalMesh* Mesh);
	void TickViewer(FLOAT DeltaSeconds);
	void SetPreviewPosition(FLOAT Position);
	void SetPlaying(UBOOL bPlaying);
	void RefreshPlayback();
	void OnMeshSelected(wxCommandEvent& Event);
	void OnAnimSetSelected(wxCommandEvent& Event);
	void OnSequenceSelected(wxCommandEvent& Event);
	void OnMorphSetSelected(wxCommandEvent& Event);
	void OnOverlaySelected(wxCommandEvent& Event);
	void OnUseBrowserSelection(wxCommandEvent& Event);
	void OnMorphTargetSelected(wxCommandEvent& Event);
	void OnMorphWeightChanged(wxScrollEvent& Event);
	void OnTimeScrub(wxScrollEvent& Event);
	void OnViewerCommand(wxCommandEvent& Event);
	void OnClose(wxCloseEvent& Event);
	void OnNewAnimSet();
	void OnImportPSA();
	void OnRenameSequence();
	void OnDeleteSequence();
	void OnEmptyAnimSet();
	void OnCopySequenceName();
	void OnCopyMeshBoneNames();
	void OnNewNotify();
	void OnSortNotifies();
	void OnShiftNotifies();
	void OnRemoveNotifies();
	void OnSequenceCrop(UBOOL bFromStart);
	void OnSequenceApplyRotation();
	void OnSequenceReZero();
	void UpdateViewport();

	WxASVPreview* PreviewWindow;
	wxPanel* BrowserPanel;
	wxNotebook* PropNotebook;
	WxTreeCtrl* SkeletonTree;
	WxPropertyWindow* MeshProps;
	WxPropertyWindow* AnimSetProps;
	WxPropertyWindow* AnimSeqProps;
	wxComboBox* MeshCombo;
	wxComboBox* OverlayCombos[3];
	wxComboBox* AnimSetCombo;
	wxComboBox* MorphSetCombo;
	wxListBox* AnimSeqList;
	wxListBox* MorphTargetList;
	wxSlider* MorphWeightSlider;
	wxSlider* TimeSlider;
	wxBitmapButton* PlayButton;
	wxBitmapButton* LoopButton;
	WxBitmap PlayBitmap, StopBitmap, LoopBitmap, NoLoopBitmap, UseBitmap;
	USkeletalMesh* SelectedSkelMesh;
	UAnimSet* SelectedAnimSet;
	UMorphTargetSet* SelectedMorphSet;
	UASVSkelComponent* PreviewSkelComp;
	UASVSkelComponent* PreviewSkelCompRaw;
	USkeletalMeshComponent* PreviewOverlay[3];
	UAnimTree* PreviewAnimTree;
	UAnimTree* PreviewAnimTreeRaw;
	UAnimNodeSequence* PreviewAnimNode;
	UAnimNodeSequence* PreviewAnimNodeRaw;
	UStaticMeshComponent* EditorFloorComp;
	TArray<FLOAT> MorphWeights;
	UBOOL bLoopAnim, bPlayAnim;
	FLOAT PlaybackSpeed;
	DECLARE_EVENT_TABLE()
};
