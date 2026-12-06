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

defaultproperties
{
	UIWidgetToolbarMaps(0)=(WidgetClassName="Engine.UIButton",IconName="UI_MODE_BUTTON",ToolTip="UIEditor_Widget_Button",HelpText="UIEditor_HelpText_Button")
	UIWidgetToolbarMaps(1)=(WidgetClassName="Engine.UIEditBox",IconName="UI_MODE_EDITBOX",ToolTip="UIEditor_Widget_Editbox",HelpText="UIEditor_HelpText_Editbox")
	UIWidgetToolbarMaps(2)=(WidgetClassName="Engine.UIImage",IconName="UI_MODE_IMAGE",ToolTip="UIEditor_Widget_Image",HelpText="UIEditor_HelpText_Image")
	UIWidgetToolbarMaps(3)=(WidgetClassName="Engine.UILabel",IconName="UI_MODE_LABEL",ToolTip="UIEditor_Widget_Label",HelpText="UIEditor_HelpText_Label")
	UIWidgetToolbarMaps(4)=(WidgetClassName="Engine.UILabelButton",IconName="UI_MODE_LABELBUTTON",ToolTip="UIEditor_Widget_LabelButton",HelpText="UIEditor_HelpText_LabelButton")
	UIWidgetToolbarMaps(5)=(WidgetClassName="Engine.UIToggleButton",IconName="UI_MODE_TOGGLEBUTTON",ToolTip="UIEditor_Widget_ToggleButton",HelpText="UIEditor_HelpText_ToggleButton")
	UIWidgetToolbarMaps(6)=(WidgetClassName="Engine.UICheckbox",IconName="UI_MODE_CHECKBOX",ToolTip="UIEditor_Widget_CheckBox",HelpText="UIEditor_HelpText_CheckBox")
	UIWidgetToolbarMaps(7)=(WidgetClassName="Engine.UIList",IconName="UI_MODE_LIST",ToolTip="UIEditor_Widget_List",HelpText="UIEditor_HelpText_List")
	UIWidgetToolbarMaps(8)=(WidgetClassName="Engine.UIPanel",IconName="UI_MODE_PANEL",ToolTip="UIEditor_Widget_Panel",HelpText="UIEditor_HelpText_Panel")
	UIWidgetToolbarMaps(9)=(WidgetClassName="Engine.UISlider",IconName="UI_MODE_SLIDER",ToolTip="UIEditor_Widget_Slider",HelpText="UIEditor_HelpText_Slider")
	TitleRegions=(RecommendedPercentage=0.8500000,MaxPercentage=0.9000000)
}
