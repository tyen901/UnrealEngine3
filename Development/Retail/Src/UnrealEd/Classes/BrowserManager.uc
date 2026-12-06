class BrowserManager extends Object
	native
	config(Editor);

struct native BrowserPaneInfo
{
	var int PaneID;
	var string WxWindowClassName;
	var string FriendlyName;
	var const int CloneOfPaneID;
	var const int CloneNumber;
	var const transient Pointer WxBrowserPtr;

	structdefaultproperties
	{
		PaneID=0
		WxWindowClassName=""
		FriendlyName=""
		CloneOfPaneID=0
		CloneNumber=0
		WxBrowserPtr=()
	}
};

var config array<config BrowserPaneInfo> BrowserPanes;
var bool bHasCreatedPanes;
var config int LastSelectedPaneID;
var const transient Pointer DockingContainerPtr;
var const transient Pointer FloatingWindowsArrayPtr;
var const transient Pointer BrowserMenuPtr;
var const transient UISceneManager UISceneManager;
