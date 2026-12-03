#include "RetailEditorFrame.h"
#include "RetailEditorFrameMenus.h"
#include "RetailEditorResourceIds.h"
#include "RetailUnrealEdEngine.h"
#include "ViewportsContainer.h"
#include "MainToolBar.h"
#include "MRUList.h"

void WxEditorFrame::SetUp()
{
	ViewportContainer = new WxViewportsContainer(this, UE3::RetailUnrealEd::IDW_VIEWPORT_CONTAINER);
	ViewportContainer->SetLabel(TEXT("ViewportContainer"));
	ButtonBar = NULL;

	DragGridMenu = new WxDragGridMenu;
	RotationGridMenu = new WxRotationGridMenu;
	AutoSaveOptionsMenu = new WxAutoSaveOptionsMenu;
	ScaleGridMenu = new WxScaleGridMenu;
	AutoSaveOptionsMenu->SelectInterval(GUnrealEd->AutosaveTimeMinutes);

	WhitePlaceholderB.Load(TEXT("WhitePlaceholder"));
	WizardB.Load(TEXT("Wizard"));
	DownArrowB.Load(TEXT("DownArrow"));
	MaterialEditorRGBA.Load(TEXT("MaterialEditor_RGBA"));
	MaterialEditorR.Load(TEXT("MaterialEditor_R"));
	MaterialEditorG.Load(TEXT("MaterialEditor_G"));
	MaterialEditorB.Load(TEXT("MaterialEditor_B"));
	MaterialEditorA.Load(TEXT("MaterialEditor_A"));
	MaterialEditorControlPanelFill.Load(TEXT("MaterialEditor_ControlPanelFill"));
	MaterialEditorControlPanelCap.Load(TEXT("MaterialEditor_ControlPanelCap"));
	MaterialEditorLeftHandle.Load(TEXT("MaterialEditor_LeftHandle"));
	MaterialEditorRightHandle.Load(TEXT("MaterialEditor_RightHandle"));
	MaterialEditorRightHandleOn.Load(TEXT("MaterialEditor_RightHandleOn"));
	ArrowUp.Load(TEXT("UpArrowLarge"));
	ArrowDown.Load(TEXT("DownArrowLarge"));
	ArrowRight.Load(TEXT("RightArrowLarge"));

	for (INT Index = 0; Index < FEditorConstraints::MAX_GRID_SIZES; ++Index)
	{
		const FString Key = FString::Printf(TEXT("GridSize%d"), Index);
		GConfig->GetFloat(TEXT("GridSizes"), *Key, GEditor->Constraints.GridSizes[Index], GEditorIni);
	}

	static constexpr EViewportConfig Viewports[] =
	{
		VC_2_2_Split,
		VC_1_2_Split,
		VC_1_1_SplitH,
		VC_1_1_SplitV
	};
	for (EViewportConfig Config : Viewports)
	{
		FViewportConfig_Template* Template = new FViewportConfig_Template;
		Template->Set(Config);
		ViewportConfigTemplates.AddItem(Template);
	}

	GUnrealEd->GetBrowserManager()->Initialize();

	MainMenuBar = new WxMainMenu;
	SetMenuBar(MainMenuBar);
	MainToolBar = new WxMainToolBar(this, wxID_ANY);
	SetToolBar(MainToolBar);
	MainMenuBar->MRUFiles->ReadFromINI();

	StatusBars[SB_Standard] = new WxStatusBarStandard;
	StatusBars[SB_Standard]->Create(this, wxID_ANY);
	StatusBars[SB_Standard]->SetUp();
	SetStatusBarType(SB_Standard);

	INT FrameWasMaximized = bFrameMaximized;
	GConfig->GetInt(TEXT("EditorFrame"), TEXT("FrameMaximized"), FrameWasMaximized, GEditorUserSettingsIni);
	bFrameMaximized = FrameWasMaximized;
	if (bFrameMaximized)
	{
		Maximize();
	}

	wxSizeEvent SizeEvent;
	OnSize(SizeEvent);
}
