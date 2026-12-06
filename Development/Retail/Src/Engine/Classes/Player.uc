class Player extends Object
	transient
	native
	config(Engine);

var private native const noexport Pointer VfTable_FExec;
var const transient PlayerController Actor;
var const int CurrentNetSpeed;
var globalconfig int ConfiguredInternetSpeed;
var globalconfig int ConfiguredLanSpeed;
var config float PP_DesaturationMultiplier;
var config float PP_HighlightsMultiplier;
var config float PP_MidTonesMultiplier;
var config float PP_ShadowsMultiplier;

native function SwitchController(PlayerController PC);
