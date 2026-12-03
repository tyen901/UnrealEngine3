#include "XWindow.h"
#include "Editor.h"
#include "Docking.h"
#include "RetailBrowserManager.h"
#include "RetailEditorResourceIds.h"

using namespace UE3::RetailUnrealEd;

static_assert(sizeof(FBrowserPaneInfo) == 0x28);
static_assert(offsetof(FBrowserPaneInfo, FriendlyName) == 0x10);
static_assert(offsetof(FBrowserPaneInfo, CloneOfPaneID) == 0x1c);
static_assert(offsetof(FBrowserPaneInfo, WxBrowserPtr) == 0x24);
static_assert(sizeof(UBrowserManager) == 0x60);
static_assert(offsetof(UBrowserManager, BrowserPanes) == 0x3c);
static_assert(offsetof(UBrowserManager, LastSelectedPaneID) == 0x4c);
static_assert(offsetof(UBrowserManager, DockingContainerPtr) == 0x50);
static_assert(offsetof(UBrowserManager, UISceneManager) == 0x5c);

UBOOL UBrowserManager::IsCanonicalBrowser(INT PaneID) const
{
	for (INT Index = 0; Index < BrowserPanes.Num(); ++Index)
	{
		const FBrowserPaneInfo& Pane = BrowserPanes(Index);
		if (Pane.PaneID == PaneID)
		{
			return Pane.CloneOfPaneID < 0;
		}
	}
	return FALSE;
}

WxBrowser* UBrowserManager::GetBrowserPane(const TCHAR* FriendlyName, UBOOL bCanonicalOnly)
{
	for (INT Index = 0; Index < BrowserPanes.Num(); ++Index)
	{
		const FBrowserPaneInfo& Pane = BrowserPanes(Index);
		if (!appStricmp(*Pane.FriendlyName, FriendlyName) &&
			(!bCanonicalOnly || Pane.CloneOfPaneID < 0) && Pane.WxBrowserPtr)
		{
			return Pane.WxBrowserPtr;
		}
	}
	return NULL;
}

WxDockingContainer* UBrowserManager::GetDockingContainer()
{
	if (!DockingContainerPtr)
	{
		extern wxWindow* GetEditorFrame();
		DockingContainerPtr = new WxDockingContainer(GetEditorFrame(), wxID_ANY);
	}
	return DockingContainerPtr;
}

TArray<WxFloatingFrame*>& UBrowserManager::GetFloatingWindows()
{
	if (!FloatingWindowsArrayPtr)
	{
		FloatingWindowsArrayPtr = new TArray<WxFloatingFrame*>;
	}
	return *FloatingWindowsArrayPtr;
}

void UBrowserManager::CreateBrowserPanes(wxWindow* Parent, TArray<WxBrowser*>& CreatedPanes)
{
	for (INT Index = 0; Index < BrowserPanes.Num(); ++Index)
	{
		FBrowserPaneInfo& PaneInfo = BrowserPanes(Index);
		if (PaneInfo.PaneID != Index)
		{
			const INT OldPaneID = PaneInfo.PaneID;
			PaneInfo.PaneID = Index;
			for (INT CloneIndex = 0; CloneIndex < BrowserPanes.Num(); ++CloneIndex)
			{
				if (BrowserPanes(CloneIndex).CloneOfPaneID == OldPaneID)
				{
					BrowserPanes(CloneIndex).CloneOfPaneID = Index;
				}
			}
		}

		wxObject* Object = wxCreateDynamicObject(*PaneInfo.WxWindowClassName);
		const FBrowserPaneInfo& CreatedPaneInfo = BrowserPanes(Index);
		if (!Object)
		{
			debugf(TEXT("Failed to create browser pane (%d) with class %s and name %s"),
				CreatedPaneInfo.PaneID, *CreatedPaneInfo.WxWindowClassName, *CreatedPaneInfo.FriendlyName);
			continue;
		}

		WxBrowser* Browser = wxDynamicCast(Object, WxBrowser);
		if (!Browser)
		{
			debugf(TEXT("Class %s is not derived from WxBrowser"), *CreatedPaneInfo.WxWindowClassName);
			delete Object;
			continue;
		}

		Browser->Create(CreatedPaneInfo.PaneID, *CreatedPaneInfo.FriendlyName, Parent);
		Browser->LoadWindowState();
		const FBrowserPaneInfo& LoadedPaneInfo = BrowserPanes(Index);
		if (LoadedPaneInfo.CloneOfPaneID >= 0)
		{
			Browser->SetLocalizedCaption(*FString::Printf(TEXT("%s-%d"),
				Browser->GetLocalizedCaption(), LoadedPaneInfo.CloneNumber));
		}

		BrowserPanes(Index).WxBrowserPtr = Browser;
		CreatedPanes.AddItem(Browser);
	}
}

void UBrowserManager::AttachDocked(WxBrowser* Browser)
{
	Browser->SetDockStateToDocked();
	WxDockingContainer* Dock = GetDockingContainer();
	Dock->GetNotebook()->AddPage(Browser, Browser->GetLocalizedCaption(), true);
	wxSizeEvent SizeEvent;
	Dock->OnSize(SizeEvent);
	Browser->SetParentCaption();
}

void UBrowserManager::AttachFrame(WxBrowser* Browser)
{
	extern wxWindow* GetEditorFrame();
	WxFloatingFrame* Frame = new WxFloatingFrame(GetEditorFrame(), wxID_ANY, Browser->GetDockingName());
	Frame->SetChildWindow(Browser);

	wxSizeEvent SizeEvent;
	Frame->OnSize(SizeEvent);
	if (Browser->IsVisible() == TRUE)
	{
		Frame->Show();
	}
	else
	{
		Frame->Hide();
	}
	Browser->SetDockStateToFloating();
	Browser->Activated();
	Browser->SetParentCaption();
	GetFloatingWindows().AddItem(Frame);
}

void UBrowserManager::ShowWindow(INT PaneID, UBOOL bShow)
{
	WxDockingContainer* Dock = GetDockingContainer();
	wxNotebook* Notebook = Dock->GetNotebook();
	for (size_t Index = 0; Index < Notebook->GetPageCount(); ++Index)
	{
		WxBrowser* Page = static_cast<WxBrowser*>(Notebook->GetPage(Index));
		if (Page->GetDockID() == PaneID)
		{
			if (bShow == TRUE)
			{
				Dock->Show();
				Dock->Raise();
				Notebook->SetSelection(Index);
				Page->SetVisibleState(TRUE);
			}
			else
			{
				Dock->Hide();
				Page->SetVisibleState(FALSE);
			}
			break;
		}
	}

	TArray<WxFloatingFrame*>& FloatingWindows = GetFloatingWindows();
	for (INT Index = 0; Index < FloatingWindows.Num(); ++Index)
	{
		if (FloatingWindows(Index)->GetChildWindow()->GetDockID() == PaneID)
		{
			if (bShow == TRUE)
			{
				FloatingWindows(Index)->Show();
				FloatingWindows(Index)->Raise();
				FloatingWindows(Index)->GetChildWindow()->SetVisibleState(TRUE);
			}
			else
			{
				FloatingWindows(Index)->Hide();
				FloatingWindows(Index)->GetChildWindow()->SetVisibleState(FALSE);
			}
			break;
		}
	}
}

void UBrowserManager::Initialize()
{
	check(!bHasCreatedPanes);

	WxDockingContainer* Dock = GetDockingContainer();
	TArray<WxBrowser*> CreatedPanes;
	CreateBrowserPanes(Dock->GetNotebook(), CreatedPanes);
	for (INT Index = 0; Index < CreatedPanes.Num(); ++Index)
	{
		WxBrowser* Browser = CreatedPanes(Index);
		if (Browser->IsDocked())
		{
			AttachDocked(Browser);
		}
		else
		{
			AttachFrame(Browser);
		}
	}

	Dock->Show();
	Dock->Raise();
	ShowWindow(LastSelectedPaneID, TRUE);
	bHasCreatedPanes = TRUE;
}

INT UBrowserManager::FindFloatingFrame(INT PaneID)
{
	TArray<WxFloatingFrame*>& Windows = GetFloatingWindows();
	for (INT Index = 0; Index < Windows.Num(); ++Index)
	{
		if (Windows(Index)->GetChildWindow()->GetDockID() == PaneID)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

INT UBrowserManager::FindDockedPage(INT PaneID)
{
	wxNotebook* Notebook = GetDockingContainer()->GetNotebook();
	for (size_t Index = 0; Index < Notebook->GetPageCount(); ++Index)
	{
		if (static_cast<WxBrowser*>(Notebook->GetPage(Index))->GetDockID() == PaneID)
		{
			return static_cast<INT>(Index);
		}
	}
	return INDEX_NONE;
}

WxBrowser* UBrowserManager::FindBrowser(INT PaneID)
{
	for (INT Index = 0; Index < BrowserPanes.Num(); ++Index)
	{
		const FBrowserPaneInfo& Pane = BrowserPanes(Index);
		if (Pane.PaneID == PaneID && Pane.WxBrowserPtr)
		{
			return Pane.WxBrowserPtr;
		}
	}
	return NULL;
}

void UBrowserManager::DockBrowserWindow(INT PaneID)
{
	const INT Index = FindFloatingFrame(PaneID);
	if (Index != INDEX_NONE)
	{
		TArray<WxFloatingFrame*>& Windows = GetFloatingWindows();
		WxFloatingFrame* Frame = Windows(Index);
		WxBrowser* Browser = Frame->GetChildWindow();
		if (Browser->IsFloating())
		{
			Browser->DetachMenus();
			Frame->SetChildWindow(NULL);
			Browser->Reparent(GetDockingContainer()->GetNotebook());
			AttachDocked(Browser);
			Frame->Destroy();
			Windows.Remove(Index);
		}
	}
}

void UBrowserManager::UndockBrowserWindow(INT PaneID)
{
	const INT Index = FindDockedPage(PaneID);
	if (Index != INDEX_NONE)
	{
		wxNotebook* Notebook = GetDockingContainer()->GetNotebook();
		WxBrowser* Browser = static_cast<WxBrowser*>(Notebook->GetPage(Index));
		if (Browser->IsDocked())
		{
			Notebook->RemovePage(Index);
			AttachFrame(Browser);
		}
	}
}

INT UBrowserManager::GetNextPaneID() const
{
	INT LastID = 0;
	for (INT Index = 0; Index < BrowserPanes.Num(); ++Index)
	{
		LastID = Max(LastID, BrowserPanes(Index).PaneID);
	}
	return LastID + 1;
}

INT UBrowserManager::GetCloneCount(INT PaneID) const
{
	INT LastNumber = 0;
	for (INT Index = 0; Index < BrowserPanes.Num(); ++Index)
	{
		const FBrowserPaneInfo& Pane = BrowserPanes(Index);
		if (Pane.CloneOfPaneID == PaneID)
		{
			LastNumber = Max(LastNumber, Pane.CloneNumber);
		}
	}
	return LastNumber;
}

WxBrowser* UBrowserManager::CloneBrowserPane(wxWindow* Parent, INT PaneID)
{
	for (INT Index = 0; Index < BrowserPanes.Num(); ++Index)
	{
		if (BrowserPanes(Index).PaneID != PaneID)
		{
			continue;
		}

		const INT NewPaneID = GetNextPaneID();
		const INT SourceID = BrowserPanes(Index).CloneOfPaneID;
		const INT CanonicalID = SourceID >= 0 ? SourceID : PaneID;
		const INT CloneNumber = GetCloneCount(CanonicalID) + 1;

		const INT NewIndex = BrowserPanes.AddZeroed();
		FBrowserPaneInfo& NewPane = BrowserPanes(NewIndex);
		NewPane.PaneID = NewPaneID;
		NewPane.CloneOfPaneID = CanonicalID;
		NewPane.CloneNumber = CloneNumber;
		NewPane.WxWindowClassName = BrowserPanes(Index).WxWindowClassName;
		const TCHAR* DockName = *BrowserPanes(Index).FriendlyName;
		if (SourceID >= 0)
		{
			WxBrowser* Original = FindBrowser(CanonicalID);
			check(Original);
			DockName = Original->GetDockingName();
		}
		NewPane.FriendlyName = FString::Printf(TEXT("%s-%d"), DockName, CloneNumber);
		SaveConfig();

		wxObject* Object = wxCreateDynamicObject(*BrowserPanes(NewIndex).WxWindowClassName);
		if (WxBrowser* Browser = wxDynamicCast(Object, WxBrowser))
		{
			Browser->Create(NewPaneID, *BrowserPanes(NewIndex).FriendlyName, Parent);
			Browser->LoadWindowState();
			Browser->SetLocalizedCaption(*FString::Printf(TEXT("%s-%d"),
				Browser->GetLocalizedCaption(), BrowserPanes(NewIndex).CloneNumber));
			BrowserPanes(NewIndex).WxBrowserPtr = Browser;
			return Browser;
		}
	}
	return NULL;
}

void UBrowserManager::InitializeBrowserMenu(wxMenu* Menu)
{
	check(bHasCreatedPanes);
	BrowserMenuPtr = Menu;
	for (INT Index = 0; Index < BrowserPanes.Num(); ++Index)
	{
		if (WxBrowser* Browser = BrowserPanes(Index).WxBrowserPtr)
		{
			const INT MenuID = IDM_BROWSER_START + Browser->GetDockID();
			check(MenuID <= IDM_BROWSER_END);
			const FString TooltipKey = FString::Printf(TEXT("%s_ToolTip"), Browser->GetLocalizationKey());
			Menu->Append(MenuID, Browser->GetLocalizedCaption(), *LocalizeUnrealEd(*TooltipKey));
		}
	}
}

void UBrowserManager::AddToBrowserMenu(WxBrowser* Browser)
{
	check(BrowserMenuPtr);
	// The separator and Kismet item remain at the end of the menu.
	const INT Position = static_cast<INT>(BrowserMenuPtr->GetMenuItemCount()) - 2;
	check(Position >= 0);
	BrowserMenuPtr->Insert(Position, IDM_BROWSER_START + Browser->GetDockID(), Browser->GetLocalizedCaption());
}

void UBrowserManager::CloneBrowser(INT PaneID)
{
	if (WxBrowser* Browser = CloneBrowserPane(GetDockingContainer()->GetNotebook(), PaneID))
	{
		AttachDocked(Browser);
		AddToBrowserMenu(Browser);
	}
}

UBOOL UBrowserManager::RemoveBrowser(INT PaneID)
{
	for (INT Index = 0; Index < BrowserPanes.Num(); ++Index)
	{
		const FBrowserPaneInfo& Pane = BrowserPanes(Index);
		if (Pane.PaneID != PaneID)
		{
			continue;
		}
		WxBrowser* Browser = Pane.WxBrowserPtr;
		if (Pane.CloneOfPaneID < 0)
		{
			if (Browser->IsFloating())
			{
				ShowWindow(Browser->GetDockID(), FALSE);
			}
			Browser->SetVisibleState(FALSE);
			return FALSE;
		}

		if (Browser->IsDocked())
		{
			const INT Page = FindDockedPage(Browser->GetDockID());
			if (Page != INDEX_NONE)
			{
				GetDockingContainer()->GetNotebook()->RemovePage(Page);
			}
		}
		else
		{
			const INT FrameIndex = FindFloatingFrame(Browser->GetDockID());
			if (FrameIndex != INDEX_NONE)
			{
				TArray<WxFloatingFrame*>& Windows = GetFloatingWindows();
				WxFloatingFrame* Frame = Windows(FrameIndex);
				Browser->DetachMenus();
				Frame->SetChildWindow(NULL);
				Frame->Destroy();
				Windows.Remove(FrameIndex);
			}
		}

		check(BrowserMenuPtr);
		Browser->SaveWindowState();
		Browser->Destroy();
		BrowserPanes.Remove(Index);
		SaveConfig();
		BrowserMenuPtr->Remove(IDM_BROWSER_START + PaneID);
		return TRUE;
	}
	return FALSE;
}

void UBrowserManager::ShowWindowByMenuID(INT MenuID)
{
	ShowWindow(MenuID - IDM_BROWSER_START, TRUE);
}

void UBrowserManager::SaveState()
{
	wxNotebook* Notebook = GetDockingContainer()->GetNotebook();
	const INT Selection = Notebook->GetSelection();
	if (Selection >= 0)
	{
		const WxBrowser* Page = static_cast<WxBrowser*>(Notebook->GetPage(Selection));
		LastSelectedPaneID = Page->GetDockID();
	}
	SaveConfig();
}

void UBrowserManager::DestroyBrowserPanes()
{
	for (INT Index = 0; Index < BrowserPanes.Num(); ++Index)
	{
		if (WxBrowser* Pane = BrowserPanes(Index).WxBrowserPtr)
		{
			Pane->SaveWindowState();
			Pane->Destroy();
			BrowserPanes(Index).WxBrowserPtr = NULL;
		}
	}
}

void UBrowserManager::DestroyBrowsers()
{
	GetDockingContainer()->Destroy();
	TArray<WxFloatingFrame*>& FloatingWindows = GetFloatingWindows();
	for (INT Index = 0; Index < FloatingWindows.Num(); ++Index)
	{
		FloatingWindows(Index)->Destroy();
	}
	FloatingWindows.Empty();
	delete FloatingWindowsArrayPtr;
	DestroyBrowserPanes();
}


IMPLEMENT_CLASS(UBrowserManager)

namespace UE3::RetailUnrealEd
{
UClass* StaticClassBrowserManager()
{
	return UBrowserManager::StaticClass();
}
}
