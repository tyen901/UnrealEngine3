#include "RetailEditorFrame.h"
#include "Docking.h"
#include "RetailEditorResourceIds.h"
#include "RetailUnrealEdEngine.h"

using namespace UE3::RetailUnrealEd;

namespace
{
constexpr LONG FloatingFrameStyle = wxMAXIMIZE_BOX | wxRESIZE_BORDER | wxSYSTEM_MENU | wxCAPTION |
	wxCLOSE_BOX | wxCLIP_CHILDREN | wxFRAME_FLOAT_ON_PARENT | wxFRAME_NO_TASKBAR;
constexpr INT DefaultDockWidth = 800;
constexpr INT DefaultDockHeight = 600;
constexpr INT MaxBrowserMenuEntries = 30;
constexpr INT LastEditorMenuId = wxID_HIGHEST + 65535;

static_assert(FloatingFrameStyle == 0x20401a4a);

void UpdateNavigationHotkeys(wxWindow& Window, bool bActive)
{
	if (bActive)
	{
		Window.RegisterHotKey(ID_HOTKEY_CTRLTAB, wxMOD_CONTROL, WXK_TAB);
		Window.RegisterHotKey(ID_HOTKEY_CTRLSHIFTTAB, wxMOD_CONTROL | wxMOD_SHIFT, WXK_TAB);
	}
	else
	{
		Window.UnregisterHotKey(ID_HOTKEY_CTRLTAB);
		Window.UnregisterHotKey(ID_HOTKEY_CTRLSHIFTTAB);
	}
}

void NavigateEditorWindows(const wxKeyEvent& Event)
{
	WxTrackableWindowBase::HandleCtrlTab(GApp->EditorFrame, Event.ShiftDown());
}
}

BEGIN_EVENT_TABLE(WxFloatingFrame, wxFrame)
	EVT_ACTIVATE(WxFloatingFrame::OnActivate)
	EVT_HOTKEY(ID_HOTKEY_CTRLTAB, WxFloatingFrame::OnHotkey)
	EVT_HOTKEY(ID_HOTKEY_CTRLSHIFTTAB, WxFloatingFrame::OnHotkey)
	EVT_SIZE(WxFloatingFrame::OnSize)
	EVT_MENU_RANGE(wxID_HIGHEST, LastEditorMenuId, WxFloatingFrame::OnCommand)
	EVT_CLOSE(WxFloatingFrame::OnClose)
	EVT_UPDATE_UI(IDM_DockWindow, WxFloatingFrame::UI_DockWindow)
	EVT_UPDATE_UI(IDM_FloatWindow, WxFloatingFrame::UI_FloatWindow)
END_EVENT_TABLE()

BEGIN_EVENT_TABLE(WxDockingContainer, WxFloatingFrame)
	EVT_SIZE(WxDockingContainer::OnSize)
	EVT_NOTEBOOK_PAGE_CHANGED(ID_NOTEBOOK_DOCK, WxDockingContainer::OnPageChanged)
	EVT_MENU_RANGE(wxID_HIGHEST, LastEditorMenuId, WxDockingContainer::OnCommand)
	EVT_CLOSE(WxDockingContainer::OnClose)
	EVT_UPDATE_UI(IDM_DockWindow, WxDockingContainer::UI_DockWindow)
	EVT_UPDATE_UI(IDM_FloatWindow, WxDockingContainer::UI_FloatWindow)
	EVT_UPDATE_UI(IDM_RemoveBrowser, WxDockingContainer::UI_RemoveWindow)
	EVT_UPDATE_UI(IDM_CloneBrowser, WxDockingContainer::UI_CloneWindow)
END_EVENT_TABLE()

void WxEditorFrame::OnActivate(wxActivateEvent& Event)
{
	UpdateNavigationHotkeys(*this, Event.GetActive());
}

void WxEditorFrame::OnHotkey(wxKeyEvent& Event)
{
	NavigateEditorWindows(Event);
}

void WxEditorFrame::OnDockingChange(WxDockEvent& Event)
{
	const INT PaneID = Event.GetDockID();
	switch (Event.GetDockingChangeType())
	{
	case DCT_Docking:
		GUnrealEd->GetBrowserManager()->DockBrowserWindow(PaneID);
		break;
	case DCT_Floating:
		GUnrealEd->GetBrowserManager()->UndockBrowserWindow(PaneID);
		break;
	case DCT_Clone:
		GUnrealEd->GetBrowserManager()->CloneBrowser(PaneID);
		break;
	case DCT_Remove:
		GUnrealEd->GetBrowserManager()->RemoveBrowser(PaneID);
		break;
	}
}

void WxEditorFrame::MenuViewShowBrowser(wxCommandEvent& Event)
{
	GUnrealEd->GetBrowserManager()->ShowWindowByMenuID(Event.GetId());
}

WxFloatingFrame::WxFloatingFrame(wxWindow* Parent, wxWindowID Id, const FString& Name)
	: wxFrame(Parent, Id, TEXT("FloatingFrame"), wxDefaultPosition, wxDefaultSize, FloatingFrameStyle)
	, DockName(Name)
	, ChildWindow(NULL)
{
	FWindowUtil::LoadPosSize(*FString::Printf(TEXT("FloatingFrame_%s"), *DockName), this,
		-1, -1, DefaultDockWidth, DefaultDockHeight);
}

WxFloatingFrame::~WxFloatingFrame()
{
	FWindowUtil::SavePosSize(*FString::Printf(TEXT("FloatingFrame_%s"), *DockName), this);
}

void WxFloatingFrame::OnActivate(wxActivateEvent& Event)
{
	const bool bActive = Event.GetActive();
	if (bActive && ChildWindow)
	{
		ChildWindow->SetFocus();
	}
	UpdateNavigationHotkeys(*this, bActive);
}

void WxFloatingFrame::OnHotkey(wxKeyEvent& Event)
{
	NavigateEditorWindows(Event);
}

void WxFloatingFrame::OnSize(wxSizeEvent&)
{
	const wxRect Client = GetClientRect();
	if (ChildWindow)
	{
		ChildWindow->SetSize(Client);
	}
}

void WxFloatingFrame::OnCommand(wxCommandEvent& Event)
{
	if (ChildWindow)
	{
		ChildWindow->AddPendingEvent(Event);
	}
}

void WxFloatingFrame::OnClose(wxCloseEvent& Event)
{
	Hide();
	Event.Veto();
}

void WxFloatingFrame::UI_DockWindow(wxUpdateUIEvent& Event)
{
	Event.Check(false);
}

void WxFloatingFrame::UI_FloatWindow(wxUpdateUIEvent& Event)
{
	Event.Check(true);
}

void WxFloatingFrame::SetChildWindow(WxBrowser* Window)
{
	ChildWindow = Window;
	if (ChildWindow)
	{
		ChildWindow->Reparent(this);
	}
}

WxDockingContainer::WxDockingContainer(wxWindow* Parent, wxWindowID Id)
	: WxFloatingFrame(Parent, Id, TEXT("DockingContainer"))
	, Notebook(new wxNotebook(this, ID_NOTEBOOK_DOCK))
{
	FWindowUtil::LoadPosSize(TEXT("DockingContainer"), this, -1, -1, DefaultDockWidth, DefaultDockHeight);
}

WxDockingContainer::~WxDockingContainer()
{
	Notebook->Destroy();
	FWindowUtil::SavePosSize(TEXT("DockingContainer"), this);
}

void WxDockingContainer::OnSize(wxSizeEvent&)
{
	Notebook->SetSize(GetClientRect());
}

void WxDockingContainer::OnPageChanged(wxNotebookEvent& Event)
{
	WxBrowser* Page = static_cast<WxBrowser*>(Notebook->GetPage(Event.GetSelection()));
	Page->Activated();
	Page->SetParentCaption();
}

void WxDockingContainer::OnCommand(wxCommandEvent& Event)
{
	if (wxWindow* Page = Notebook->GetPage(Notebook->GetSelection()))
	{
		Page->AddPendingEvent(Event);
	}
}

void WxDockingContainer::OnClose(wxCloseEvent& Event)
{
	WxFloatingFrame::OnClose(Event);
}

void WxDockingContainer::UI_DockWindow(wxUpdateUIEvent& Event)
{
	Event.Check(true);
}

void WxDockingContainer::UI_FloatWindow(wxUpdateUIEvent& Event)
{
	Event.Check(false);
}

void WxDockingContainer::UI_RemoveWindow(wxUpdateUIEvent& Event)
{
	const WxBrowser* Page = static_cast<WxBrowser*>(Notebook->GetPage(Notebook->GetSelection()));
	Event.Enable(Page->IsFloating() ||
		(Page->IsDocked() && !GUnrealEd->GetBrowserManager()->IsCanonicalBrowser(Page->GetDockID())));
}

void WxDockingContainer::UI_CloneWindow(wxUpdateUIEvent& Event)
{
	WxBrowser* Page = static_cast<WxBrowser*>(Notebook->GetPage(Notebook->GetSelection()));
	Event.Enable(Page->IsClonable() && GUnrealEd->GetBrowserManager()->GetBrowserCount() < MaxBrowserMenuEntries);
}
