#include "RetailEditorFrame.h"
#include "MainToolBar.h"
#include "DlgTransform.h"
#include "RetailEditorModes.h"
#include "RetailEditorResourceIds.h"
#include "UnConsoleSupportContainer.h"

using namespace UE3::RetailUnrealEd;

BEGIN_EVENT_TABLE(WxMainToolBar, wxToolBar)
	EVT_TOOL_RCLICKED(IDM_WIDGET_TRANSLATE, WxMainToolBar::OnTransformButtonRightClick)
	EVT_TOOL_RCLICKED(IDM_WIDGET_ROTATE, WxMainToolBar::OnTransformButtonRightClick)
	EVT_TOOL_RCLICKED(IDM_WIDGET_SCALE, WxMainToolBar::OnTransformButtonRightClick)
	EVT_TOOL_RCLICKED(IDM_WIDGET_SCALE_NON_UNIFORM, WxMainToolBar::OnTransformButtonRightClick)
END_EVENT_TABLE()

namespace
{
template<typename BitmapType>
struct FToolBitmap
{
	BitmapType& Bitmap;
	const TCHAR* Name;
};

struct FToolbarButton
{
	EResourceId Id;
	const wxBitmap& Bitmap;
	const ANSICHAR* Tooltip;
	UBOOL bCheck = FALSE;
};
}

WxMainToolBar::WxMainToolBar(wxWindow* Parent, wxWindowID Id)
	: wxToolBar(Parent, Id, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE | wxTB_HORIZONTAL | wxTB_3DBUTTONS)
	, CoordSystemCombo(NULL)
	, ViewPushStartStopButton(NULL)
{
	PasteSpecialMenu.Append(IDM_EDIT_PASTE_ORIGINAL_LOCATION, *LocalizeUnrealEd("OriginalLocation"));
	PasteSpecialMenu.Append(IDM_EDIT_PASTE_WORLD_ORIGIN, *LocalizeUnrealEd("WorldOrigin"));

	const FToolBitmap<WxMaskedBitmap> MaskedBitmaps[] =
	{
		{ NewB, TEXT("New") }, { OpenB, TEXT("Open") }, { SaveB, TEXT("Save") }, { SaveAllB, TEXT("SaveAll") },
		{ UndoB, TEXT("Undo") }, { RedoB, TEXT("Redo") }, { CutB, TEXT("Cut") }, { CopyB, TEXT("Copy") },
		{ PasteB, TEXT("Paste") }, { SearchB, TEXT("Search") }, { FullScreenB, TEXT("FullScreen") },
		{ GenericB, TEXT("ThumbnailView") }, { KismetB, TEXT("Kismet") }, { MouseLockB, TEXT("MouseLock") },
		{ ShowWidgetB, TEXT("ShowWidget") }, { TranslateB, TEXT("Translate") }, { RotateB, TEXT("Rotate") },
		{ ScaleB, TEXT("Scale") }, { ScaleNonUniformB, TEXT("ScaleNonUniform") }, { BrushPolysB, TEXT("BrushPolys") },
		{ PrefabLockB, TEXT("LVT_Perspective") }, { DistributionToggleB, TEXT("DistributionToggle") },
		{ ViewPushStartB, TEXT("PushView_Start") }, { ViewPushStopB, TEXT("PushView_Stop") },
		{ PublishCookB, TEXT("PublishCook") }
	};
	for (const FToolBitmap<WxMaskedBitmap>& Entry : MaskedBitmaps)
	{
		Entry.Bitmap.Load(Entry.Name);
	}
	const FToolBitmap<WxBitmap> BuildBitmaps[] =
	{
		{ BuildGeometryB, TEXT("BuildGeometry.png") }, { BuildLightingB, TEXT("BuildLighting.png") },
		{ BuildPathsB, TEXT("BuildPaths.png") }, { BuildCoverB, TEXT("BuildCoverNodes.png") }, { BuildAllB, TEXT("BuildAll.png") }
	};
	for (const FToolBitmap<WxBitmap>& Entry : BuildBitmaps)
	{
		Entry.Bitmap.Load(Entry.Name);
	}
	SocketsB.Load(TEXT("ASV_SocketMgr"));
	PlayB.Load(TEXT("Play.png"));

	enum EToolbarControlSize
	{
		ControlWidth = 80,
		RecentButtonHeight = 21,
		PropagationComboWidth = 120,
		FarPlaneSliderMaximum = 80
	};
	WxEditorFrame& Frame = *GApp->EditorFrame;
	MRUButton.Create(this, IDPB_MRU_DROPDOWN, &Frame.GetDownArrowB(), Frame.GetMRUMenu(),
		wxPoint(0, 0), wxSize(-1, RecentButtonHeight));

	wxSlider* FarPlaneSlider = new wxSlider(this, ID_TOOLBAR_FAR_PLANE, FarPlaneSliderMaximum,
		0, FarPlaneSliderMaximum, wxDefaultPosition, wxSize(ControlWidth, -1), wxSL_HORIZONTAL);
	FarPlaneSlider->SetToolTip(*LocalizeUnrealEd("ToolTip_FarPlaneSlider"));

	CoordSystemCombo = new WxComboBox(this, ID_TOOLBAR_COORD_SYSTEM, wxEmptyString, wxDefaultPosition,
		wxSize(ControlWidth, -1), 0, NULL, wxCB_READONLY);
	CoordSystemCombo->Append(*LocalizeUnrealEd("World"));
	CoordSystemCombo->Append(*LocalizeUnrealEd("Local"));
	SetCurrentCoordSystem(UE3::RetailUnrealEd::GEditorModeTools().CoordSystem);
	CoordSystemCombo->SetToolTip(*LocalizeUnrealEd("ToolTip_22"));

	const auto AddButton = [this](const FToolbarButton& Button)
	{
		const FString Tooltip = LocalizeUnrealEd(Button.Tooltip);
		return Button.bCheck
			? AddCheckTool(Button.Id, wxEmptyString, Button.Bitmap, Button.Bitmap, *Tooltip)
			: AddTool(Button.Id, wxEmptyString, Button.Bitmap, *Tooltip);
	};

	AddSeparator();
	AddButton({ IDM_FILE_NEW, NewB, "ToolTip_23" });
	AddButton({ IDM_FILE_OPEN, OpenB, "ToolTip_24" });
	AddControl(&MRUButton);
	AddButton({ IDM_FILE_SAVE, SaveB, "SaveCurrentLevel" });
	AddButton({ IDM_FILE_SAVE_ALL_LEVELS, SaveAllB, "ToolTip_SaveAllLevels" });
	AddSeparator();
	AddButton({ IDM_EDIT_UNDO, UndoB, "ToolTip_26" });
	AddButton({ IDM_EDIT_REDO, RedoB, "ToolTip_27" });
	AddSeparator();
	AddControl(FarPlaneSlider);
	AddSeparator();

	const FToolbarButton TransformTools[] =
	{
		{ IDM_WIDGET_MOUSE_LOCK, MouseLockB, "ToolTip_MouseLock", TRUE },
		{ IDM_WIDGET_SHOW, ShowWidgetB, "ToolTip_31", TRUE },
		{ IDM_WIDGET_TRANSLATE, TranslateB, "ToolTip_32", TRUE },
		{ IDM_WIDGET_ROTATE, RotateB, "ToolTip_33", TRUE },
		{ IDM_WIDGET_SCALE, ScaleB, "ToolTip_34", TRUE },
		{ IDM_WIDGET_SCALE_NON_UNIFORM, ScaleNonUniformB, "ToolTip_35", TRUE }
	};
	for (const FToolbarButton& Button : TransformTools)
	{
		AddButton(Button);
	}
	AddSeparator();
	AddControl(CoordSystemCombo);
	AddSeparator();

	AddButton({ IDM_EDIT_SEARCH, SearchB, "ToolTip_36" });
	AddSeparator();
	AddButton({ IDM_VIEW_FULLSCREEN, FullScreenB, "ToolTip_37", TRUE });
	AddSeparator();
	AddButton({ IDM_EDIT_CUT, CutB, "ToolTip_38" });
	AddButton({ IDM_EDIT_COPY, CopyB, "ToolTip_39" });
	AddButton({ IDM_EDIT_PASTE, PasteB, "ToolTip_40" });
	AddSeparator();
	AddButton({ IDM_BROWSER_START, GenericB, "ToolTip_41" });
	AddSeparator();
	AddButton({ IDM_WINDOW_KISMET, KismetB, "ToolTip_42" });
	AddSeparator();
	AddButton({ IDM_VIEW_BRUSH_MARKERS, BrushPolysB, "ToolTip_43", TRUE });
	AddSeparator();
	AddButton({ IDM_VIEW_LOCK_PREFABS, PrefabLockB, "TogglePrefabLock", TRUE });
	AddSeparator();
	AddButton({ IDM_VIEW_DISTRIBUTION, DistributionToggleB, "ToolTip_DistributionToggle", TRUE });
	AddButton({ IDM_VIEW_SOCKET_SNAPPING, SocketsB, "ToolTip_ToggleSocketSnapping", TRUE });
	AddSeparator();

	const FToolbarButton BuildTools[] =
	{
		{ IDM_BUILD_GEOMETRY_ALL, BuildGeometryB, "ToolTip_44" },
		{ IDM_BUILD_LIGHTS, BuildLightingB, "ToolTip_45" },
		{ IDM_BUILD_PATHS, BuildPathsB, "ToolTip_46" },
		{ IDM_BUILD_COVER, BuildCoverB, "ToolTip_47" },
		{ IDM_BUILD_EVERYTHING, BuildAllB, "ToolTip_48" }
	};
	for (const FToolbarButton& Button : BuildTools)
	{
		AddButton(Button);
	}
	AddSeparator();

	// These DICE commands have localized names in the shipped editor but no shipped toolbar icons.
	LightingToolsMenu.Append(IDM_WINDOW_LIGHT_MANAGER, *LocalizeUnrealEd("LightManager_Tooltip"));
	LightingToolsMenu.AppendCheckItem(IDM_VIEW_KEEP_LIGHTING, *LocalizeUnrealEd("ToggleKeepLighting"));
	LightingToolsMenu.Append(IDM_LIGHTING_TOGGLE_DUMMY, *LocalizeUnrealEd("ToolTip_ToggleLightingDummy"));
	LightingToolsMenu.AppendSeparator();
	LightingToolsMenu.Append(IDM_LIGHTING_CHECK_BAKING_ERRORS, *LocalizeUnrealEd("ToolTip_CheckBakingErrors"));
	LightingToolsMenu.Append(IDM_LIGHTING_EXPORT_FBX, *LocalizeUnrealEd("ToolTip_ExportFBX"));
	LightingToolsMenu.Append(IDM_LIGHTING_EXTERNAL_BAKER, *LocalizeUnrealEd("ToolTip_ExternalBaker"));
	LightingToolsMenu.Append(IDM_LIGHTING_EXTERNAL_BAKER_PREVIEW, *LocalizeUnrealEd("ToolTip_ExternalBakerPreview"));
	LightingToolsMenu.Append(IDM_LIGHTING_IMPORT_BEAST_MAPS, *LocalizeUnrealEd("ToolTip_ImportBeastMaps"));
	LightingToolsMenu.AppendSeparator();
	LightingToolsMenu.Append(IDM_COLLISION_SELECT_NON_UNIFORM, *LocalizeUnrealEd("ToolTip_CheckSmaCollisionSelectNonuniform"));
	LightingToolsMenu.Append(IDM_COLLISION_SELECT_NON_SHAPED, *LocalizeUnrealEd("ToolTip_CheckSmaCollisionSelectNonshaped"));
	LightingToolsMenu.Append(IDM_COLLISION_SELECT_NO_GEOMETRY, *LocalizeUnrealEd("ToolTip_CheckSmaCollisionSelectNoGeom"));
	wxButton* LightingTools = new wxButton(this, wxID_ANY,
		*FString::Printf(TEXT("%s / %s"), *LocalizeUnrealEd("Lighting"), *LocalizeUnrealEd("Collision")),
		wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
	LightingTools->Connect(wxEVT_COMMAND_BUTTON_CLICKED,
		wxCommandEventHandler(WxMainToolBar::OnLightingTools), NULL, this);
	AddControl(LightingTools);
	AddSeparator();

	wxComboBox* PropagationCombo = new WxComboBox(this, ID_TOOLBAR_PROPAGATION_DESTINATION, wxEmptyString,
		wxDefaultPosition, wxSize(PropagationComboWidth, -1), 0, NULL, wxCB_READONLY);
	PropagationCombo->Append(*LocalizeUnrealEd("NoPropagation"));
	PropagationCombo->Append(*LocalizeUnrealEd("LocalStandalone"));
	for (FConsoleSupportIterator It; It; ++It)
	{
		PropagationCombo->Append(It->GetPlatformName());
	}
	PropagationCombo->SetToolTip(*LocalizeUnrealEd("ToolTip_49"));
	AddControl(PropagationCombo);
	PropagationCombo->SetSelection(OPD_None);
	GEditor->SetObjectPropagationDestination(OPD_None);

	ViewPushStartStopButton = AddButton({ IDM_VIEW_PUSH_START_STOP, ViewPushStartB, "ToolTip_PushViewStart", TRUE });
	AddSeparator();
	AddButton({ IDM_BUILD_PLAY_LEVEL, PlayB, "ToolTip_50" });
	AddSeparator();
	AddButton({ IDM_BUILD_PUBLISH_COOK, PublishCookB, "ToolTip_160" });

	Realize();
	EnablePushView(FALSE);
}

void WxMainToolBar::OnLightingTools(wxCommandEvent& Event)
{
	wxWindow* Button = static_cast<wxWindow*>(Event.GetEventObject());
	Button->PopupMenu(&LightingToolsMenu, 0, Button->GetSize().GetHeight());
}

void WxMainToolBar::OnTransformButtonRightClick(wxCommandEvent& Event)
{
	WxDlgTransform::ETransformMode Mode;
	switch (Event.GetId())
	{
	case IDM_WIDGET_TRANSLATE:
		Mode = WxDlgTransform::TM_Translate;
		break;
	case IDM_WIDGET_ROTATE:
		Mode = WxDlgTransform::TM_Rotate;
		break;
	default:
		return;
	}

	WxDlgTransform* Dialog = GApp->GetDlgTransform();
	if (Dialog->IsShown() && Dialog->GetTransformMode() == Mode)
	{
		Dialog->Show(false);
	}
	else
	{
		Dialog->SetTransformMode(Mode);
		Dialog->Show(true);
	}
}

void WxMainToolBar::SetCurrentCoordSystem(ECoordSystem CoordSystem)
{
	CoordSystemCombo->SetSelection(CoordSystem);
}

void WxMainToolBar::SetPushViewState(UBOOL bIsPushingView)
{
	if (ViewPushStartStopButton)
	{
		const wxBitmap& Bitmap = bIsPushingView ? ViewPushStopB : ViewPushStartB;
		ViewPushStartStopButton->SetNormalBitmap(Bitmap);
		ViewPushStartStopButton->SetDisabledBitmap(Bitmap);
		ViewPushStartStopButton->SetShortHelp(*LocalizeUnrealEd(
			bIsPushingView ? "ToolTip_PushViewStop" : "ToolTip_PushViewStart"));
	}
}

void WxMainToolBar::EnablePushView(UBOOL bEnabled)
{
	if (ViewPushStartStopButton)
	{
		EnableTool(IDM_VIEW_PUSH_START_STOP, bEnabled != FALSE);
	}
}
