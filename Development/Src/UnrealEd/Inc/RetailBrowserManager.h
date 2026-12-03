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

	WxBrowser* GetBrowserPane(const TCHAR* FriendlyName, UBOOL bCanonicalOnly = TRUE);
	virtual void Initialize();
	void SaveState();
	void DestroyBrowsers();

private:
	WxDockingContainer* GetDockingContainer();
	TArray<WxFloatingFrame*>& GetFloatingWindows();
	void DestroyBrowserPanes();
};

#pragma pack(pop)
