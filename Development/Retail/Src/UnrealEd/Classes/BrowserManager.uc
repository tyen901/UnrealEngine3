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

defaultproperties
{
	BrowserPanes(0)=(PaneID=0,WxWindowClassName="WxGenericBrowser",FriendlyName="GenericBrowser",CloneOfPaneID=-1,CloneNumber=-1,WxBrowserPtr=())
	BrowserPanes(1)=(PaneID=1,WxWindowClassName="WxActorBrowser",FriendlyName="ActorBrowser",CloneOfPaneID=-1,CloneNumber=-1,WxBrowserPtr=())
	BrowserPanes(2)=(PaneID=2,WxWindowClassName="WxGroupBrowser",FriendlyName="GroupBrowser",CloneOfPaneID=-1,CloneNumber=-1,WxBrowserPtr=())
	BrowserPanes(3)=(PaneID=3,WxWindowClassName="WxLevelBrowser",FriendlyName="LevelBrowser",CloneOfPaneID=-1,CloneNumber=-1,WxBrowserPtr=())
	BrowserPanes(4)=(PaneID=4,WxWindowClassName="WxReferencedAssetsBrowser",FriendlyName="ReferencedAssetsBrowser",CloneOfPaneID=-1,CloneNumber=-1,WxBrowserPtr=())
	BrowserPanes(5)=(PaneID=5,WxWindowClassName="WxTerrainBrowser",FriendlyName="TerrainBrowser",CloneOfPaneID=-1,CloneNumber=-1,WxBrowserPtr=())
	BrowserPanes(6)=(PaneID=6,WxWindowClassName="WxPrimitiveStatsBrowser",FriendlyName="Primitive Stats",CloneOfPaneID=-1,CloneNumber=-1,WxBrowserPtr=())
	BrowserPanes(7)=(PaneID=7,WxWindowClassName="WxDynamicShadowStatsBrowser",FriendlyName="Dynamic Shadow Stats",CloneOfPaneID=-1,CloneNumber=-1,WxBrowserPtr=())
	BrowserPanes(8)=(PaneID=8,WxWindowClassName="WxSceneManager",FriendlyName="SceneManager",CloneOfPaneID=-1,CloneNumber=-1,WxBrowserPtr=())
	BrowserPanes(9)=(PaneID=30,WxWindowClassName="WxLogBrowser",FriendlyName="LogBrowser",CloneOfPaneID=-1,CloneNumber=-1,WxBrowserPtr=())
}
