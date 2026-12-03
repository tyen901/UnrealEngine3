#pragma once

#pragma pack(push, 4)

struct FBrowserPaneInfo
{
	INT PaneID;
	FStringNoInit WxWindowClassName;
	FStringNoInit FriendlyName;
	INT CloneOfPaneID;
	INT CloneNumber;
	class WxBrowser* WxBrowserPtr;
};

class wxWindow;

class UBrowserManager : public UObject
{
	DECLARE_BASE_CLASS(UBrowserManager, UObject, CLASS_Config, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UBrowserManager)
	DECLARE_INTRINSIC_CONSTRUCTOR(UBrowserManager)
	enum { IsIntrinsic = 0 };

	TArrayNoInit<FBrowserPaneInfo> BrowserPanes;
	BITFIELD bHasCreatedPanes:1;
	INT LastSelectedPaneID;
	class WxDockingContainer* DockingContainerPtr;
	TArray<class WxFloatingFrame*>* FloatingWindowsArrayPtr;
	class wxMenu* BrowserMenuPtr;
	class UUISceneManager* UISceneManager;

	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }

	UBOOL IsCanonicalBrowser(INT PaneID) const;
	INT GetBrowserCount() const { return BrowserPanes.Num(); }

	WxBrowser* GetBrowserPane(const TCHAR* FriendlyName, UBOOL bCanonicalOnly = TRUE);
	virtual void Initialize();
	void InitializeBrowserMenu(wxMenu* Menu);
	void DockBrowserWindow(INT PaneID);
	void UndockBrowserWindow(INT PaneID);
	void CloneBrowser(INT PaneID);
	UBOOL RemoveBrowser(INT PaneID);
	void ShowWindowByMenuID(INT MenuID);
	void SaveState();
	void DestroyBrowsers();

private:
	WxDockingContainer* GetDockingContainer();
	TArray<WxFloatingFrame*>& GetFloatingWindows();
	void CreateBrowserPanes(wxWindow* Parent, TArray<WxBrowser*>& CreatedPanes);
	void AttachDocked(WxBrowser* Browser);
	void AttachFrame(WxBrowser* Browser);
	INT FindFloatingFrame(INT PaneID);
	INT FindDockedPage(INT PaneID);
	WxBrowser* FindBrowser(INT PaneID);
	INT GetNextPaneID() const;
	INT GetCloneCount(INT PaneID) const;
	WxBrowser* CloneBrowserPane(wxWindow* Parent, INT PaneID);
	void AddToBrowserMenu(WxBrowser* Browser);
	void ShowWindow(INT PaneID, UBOOL bShow);
	void DestroyBrowserPanes();
};

#pragma pack(pop)
