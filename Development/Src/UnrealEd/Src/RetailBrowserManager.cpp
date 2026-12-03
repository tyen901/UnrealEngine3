#include "XWindow.h"
#include "Editor.h"
#include "Docking.h"
#include "RetailBrowserManager.h"

static_assert(sizeof(FBrowserPaneInfo) == 0x28);
static_assert(offsetof(FBrowserPaneInfo, FriendlyName) == 0x10);
static_assert(offsetof(FBrowserPaneInfo, CloneOfPaneID) == 0x1c);
static_assert(offsetof(FBrowserPaneInfo, WxBrowserPtr) == 0x24);
static_assert(sizeof(UBrowserManager) == 0x60);
static_assert(offsetof(UBrowserManager, BrowserPanes) == 0x3c);
static_assert(offsetof(UBrowserManager, LastSelectedPaneID) == 0x4c);
static_assert(offsetof(UBrowserManager, DockingContainerPtr) == 0x50);
static_assert(offsetof(UBrowserManager, UISceneManager) == 0x5c);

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
