class UISceneManager extends Object
	transient
	native
	config(Editor);

struct native transient UIResourceInfo
{
	var init Object UIResource;
	var init string FriendlyName;

	structdefaultproperties
	{
		UIResource=none
		FriendlyName=""
	}
};

struct native transient UIObjectResourceInfo extends UIResourceInfo
{
};

struct native transient UIStyleResourceInfo extends UIResourceInfo
{
};

struct native transient UIStateResourceInfo extends UIResourceInfo
{
};

struct native UIObjectToolbarMapping
{
	var string WidgetClassName;
	var string IconName;
	var string ToolTip;
	var string HelpText;

	structdefaultproperties
	{
		WidgetClassName=""
		IconName=""
		ToolTip=""
		HelpText=""
	}
};

struct native UITitleRegions
{
	var float RecommendedPercentage;
	var float MaxPercentage;

	structdefaultproperties
	{
		RecommendedPercentage=0.0000000
		MaxPercentage=0.0000000
	}
};

var private native const noexport Pointer VfTable_FGlobalDataStoreClientManager;
var private native const noexport Pointer VfTable_FExec;
var private native const noexport Pointer VfTable_FCallbackEventDevice;
var transient UISkin ActiveSkin;
var const transient DataStoreClient DataStoreManager;
var const transient array<EditorUISceneClient> SceneClients;
var const transient array<UIObjectResourceInfo> UIWidgetResources;
var const config array<config UIObjectToolbarMapping> UIWidgetToolbarMaps;
var const transient array<UIStyleResourceInfo> UIStyleResources;
var private const transient array<UIStateResourceInfo> UIStateResources;
var const transient map{VOID,VOID} UIStateResourceInfoMap;
var const config UITitleRegions TitleRegions;
var private native const transient Pointer DlgUIDataStoreBrowser;

native final function GetSupportedUIStates(out array<UIStateResourceInfo> out_SupportedStates, optional Class<UIScreenObject> WidgetClass);
