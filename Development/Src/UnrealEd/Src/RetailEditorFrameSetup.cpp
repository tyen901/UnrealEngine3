#include "RetailEditorFrame.h"
#include "RetailEditorFrameMenus.h"
#include "RetailModeBar.h"
#include "ButtonBar.h"
#include "RetailEditorResourceIds.h"
#include "RetailUnrealEdEngine.h"
#include "RetailEditorModes.h"
#include "ResourceIDs.h"
#include "LevelViewportToolBar.h"
#include "ViewportsContainer.h"
#include "MainToolBar.h"
#include "MRUList.h"
#include "GenericDlgOptions.h"

FMRUList* WxEditorFrame::GetMRUFiles()
{
	return MainMenuBar->MRUFiles;
}

WxBitmap& WxEditorFrame::GetDownArrowB()
{
	return DownArrowB;
}

WxDragGridMenu* WxEditorFrame::GetDragGridMenu()
{
	return DragGridMenu;
}

WxRotationGridMenu* WxEditorFrame::GetRotationGridMenu()
{
	return RotationGridMenu;
}

WxScaleGridMenu* WxEditorFrame::GetScaleGridMenu()
{
	return ScaleGridMenu;
}

WxAutoSaveOptionsMenu* WxEditorFrame::GetAutoSaveOptionsMenu()
{
	return AutoSaveOptionsMenu;
}

void WxEditorFrame::UpdateUI()
{
	if (ButtonBar)
	{
		ButtonBar->UpdateUI();
	}

	if (ViewportConfigData)
	{
		for (INT Index = 0; Index < ViewportConfigData->GetViewportCount(); ++Index)
		{
			FVCD_Viewport& Viewport = ViewportConfigData->AccessViewport(Index);
			if (Viewport.bEnabled)
			{
				Viewport.ViewportWindow->ToolBar->UpdateUI();
			}
		}
	}

	if (StatusBars[SB_Standard])
	{
		StatusBars[SB_Standard]->UpdateUI();
	}

	if (MainToolBar)
	{
		MainToolBar->SetCurrentCoordSystem(UE3::RetailUnrealEd::GEditorModeTools().CoordSystem);
	}
}

void WxEditorFrame::OptionProxyInit()
{
	if (!OptionProxies)
	{
		OptionProxies = new TMap<INT, UOptionsProxy*>;
	}
	else
	{
		OptionProxies->Empty();
	}

	const struct
	{
		EGenericDialogOption Id;
		UClass* Class;
	} Proxies[] =
	{
		{OPTIONS_2DSHAPERSHEET, UOptions2DShaperSheet::StaticClass()},
		{OPTIONS_2DSHAPEREXTRUDE, UOptions2DShaperExtrude::StaticClass()},
		{OPTIONS_2DSHAPEREXTRUDETOPOINT, UOptions2DShaperExtrudeToPoint::StaticClass()},
		{OPTIONS_2DSHAPEREXTRUDETOBEVEL, UOptions2DShaperExtrudeToBevel::StaticClass()},
		{OPTIONS_2DSHAPERREVOLVE, UOptions2DShaperRevolve::StaticClass()},
		{OPTIONS_2DSHAPERBEZIERDETAIL, UOptions2DShaperBezierDetail::StaticClass()},
		{OPTIONS_DUPOBJECT, UOptionsDupObject::StaticClass()},
		{OPTIONS_NEWCLASSFROMSEL, UOptionsNewClassFromSel::StaticClass()}
	};
	for (const auto& Entry : Proxies)
	{
		UOptionsProxy* Proxy = ConstructObject<UOptionsProxy>(Entry.Class, UObject::GetTransientPackage(),
			NAME_None, RF_Public | RF_Standalone);
		check(Proxy);
		OptionProxies->Set(Entry.Id, Proxy);
	}
}

void WxEditorFrame::SetUp()
{
	ViewportContainer = new WxViewportsContainer(this, UE3::RetailUnrealEd::IDW_VIEWPORT_CONTAINER);
	ViewportContainer->SetLabel(TEXT("ViewportContainer"));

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

void WxEditorFrame::OnSize(wxSizeEvent& Event)
{
	if (!MainToolBar)
	{
		return;
	}

	const wxRect Client = GetClientRect();
	constexpr INT DefaultModeBarWidth = 1000;
	constexpr INT DefaultModeBarHeight = 32;
	constexpr INT ButtonBarWidth = 2 * WxButtonGroup::BUTTON_SZ;
	wxRect ModeRect(0, 0, Client.GetWidth(), ModeBar ? ModeBar->GetRect().GetHeight() : DefaultModeBarHeight);
	if (ModeRect.GetWidth() == 0)
	{
		ModeRect.width = DefaultModeBarWidth;
	}
	if (ModeRect.GetHeight() == 0)
	{
		ModeRect.height = DefaultModeBarHeight;
	}

	INT ModeHeight = 0;
	if (ModeBar)
	{
		ModeBar->SetSize(ModeRect);
		ModeHeight = ModeRect.GetHeight();
		if (!ModeHeight && ModeBar->SavedHeight != INDEX_NONE)
		{
			ModeHeight = ModeBar->SavedHeight;
			ModeBar->SetSize(Client.GetWidth(), ModeHeight);
		}
	}

	ButtonBar->SetSize(0, ModeHeight, ButtonBarWidth, Client.GetHeight() - ModeHeight);

	const wxSize OldSize = ViewportContainer->GetSize();
	const wxSize NewSize(Client.GetWidth() - ButtonBarWidth, Client.GetHeight() - ModeHeight);
	if (bFrameMaximized != UBOOL(IsMaximized()) && ViewportConfigData)
	{
		ViewportConfigData->ResizeProportionally(
			FLOAT(NewSize.x) / FLOAT(OldSize.x), FLOAT(NewSize.y) / FLOAT(OldSize.y), FALSE);
	}
	ViewportContainer->SetSize(ButtonBarWidth, ModeHeight, NewSize.x, NewSize.y);
	ViewportContainer->SetVirtualSize(NewSize.x, NewSize.y);
	ViewportContainer->Layout();
	ViewportContainer->SetVirtualSize(-1, -1);

	if (ViewportConfigData)
	{
		ViewportConfigData->Layout();
	}

	if (!IsIconized() && !IsMaximized())
	{
		const wxSize Size = Event.GetSize();
		if (Size.x != 0 && Size.y != 0)
		{
			FrameSize = Size;
		}
	}
	if (!IsIconized())
	{
		bFrameMaximized = IsMaximized() ? TRUE : FALSE;
	}
}
