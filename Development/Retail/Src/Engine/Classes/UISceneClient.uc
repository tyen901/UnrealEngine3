class UISceneClient extends UIRoot
	native(UserInterface)
	abstract
	transient
	inherits(FExec,FCallbackEventDevice)
	hidecategories(Object,UIRoot);

const SCENEFILTER_None = 0x00;
const SCENEFILTER_IncludeTransient = 0x01;
const SCENEFILTER_InputProcessorOnly = 0x02;
const SCENEFILTER_PausersOnly = 0x04;
const SCENEFILTER_PrimitiveUsersOnly = 0x08;
const SCENEFILTER_UsesPostProcessing = 0x10;
const SCENEFILTER_Any = 0x20;

var const native transient pointer RenderViewport{FViewport};
var transient UISkin ActiveSkin;
var const transient IntPoint MousePosition;
var const transient UIObject ActiveControl;
var const transient DataStoreClient DataStoreManager;
var transient MaterialInstanceConstant OpacityParameter;
var const transient name OpacityParameterName;
var const transient Matrix CanvasToScreen, InvCanvasToScreen;
var transient PostProcessChain UIScenePostProcess;
var transient bool bEnablePostProcess;

native final function bool ChangeActiveSkin(UISkin NewActiveSkin);

native final function bool IsUIActive(optional int Flags=SCENEFILTER_Any);

native final function bool IsSceneInitialized(UIScene Scene);

native final function bool InitializeScene(
	UIScene Scene,
	optional LocalPlayer SceneOwner=None,
	optional out UIScene InitializedScene
);

native final function bool OpenScene(
	UIScene Scene,
	optional LocalPlayer SceneOwner=None,
	optional out UIScene OpenedScene
);

native function bool CloseScene(UIScene Scene);

native final function SetMousePosition(int NewMouseX, int NewMouseY);

native final function bool ChangeMouseCursor(name CursorName);

native final function UpdateCanvasToScreen();

native final function Matrix GetCanvasToScreen(optional const UIObject Widget);

native final function Matrix GetInverseCanvasToScreen(optional const UIObject Widget);

function UIScene GetActiveScene()
{
	return None;
}

defaultproperties
{
	OpacityParameterName=UI_Opacity
	bEnablePostProcess=true
}
