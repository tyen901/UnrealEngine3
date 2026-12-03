#include "Editor.h"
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
