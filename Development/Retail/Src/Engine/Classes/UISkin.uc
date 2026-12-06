class UISkin extends UIDataStore
	native(UserInterface)
	nontransient;

struct UISoundCue
{
	var name SoundName;
	var SoundCue SoundToPlay;
};

var const export editinline array<UIStyle> Styles;
var const array<string> StyleGroups;
var const array<UISoundCue> SoundCues;
var const native transient map{FGuid,UUIStyle*} StyleLookupTable;
var const native transient map{FName,UUIStyle*} StyleNameMap;
var const native transient LookupMap_Mirror StyleGroupMap;
var const native duplicatetransient map{FName,FUIMouseCursor} CursorMap;
var const native transient map{FName,USoundCue*} SoundCueMap;

native final function GetAvailableStyles(out array<UIStyle> out_Styles, optional bool bIncludeInheritedStyles=true);
native final function UITexture GetCursorResource(name CursorName);
native final function bool AddUISoundCue(name SoundCueName, SoundCue SoundToPlay);
native final function bool RemoveUISoundCue(name SoundCueName);
native final function bool GetUISoundCue(name SoundCueName, out SoundCue out_UISoundCue);
native final function GetSkinSoundCues(out array<UISoundCue> out_SoundCues);
native final function bool IsInheritedGroupName(string StyleGroupName);
native final function bool AddStyleGroupName(string StyleGroupName);
native final function bool RemoveStyleGroupName(string StyleGroupName);
native final function bool RenameStyleGroup(string OldStyleGroupName, string NewStyleGroupName);
native final function string GetStyleGroupAtIndex(int Index);
native final function int FindStyleGroupIndex(string StyleGroupName);
native final function GetStyleGroups(out array<string> StyleGroupArray, optional bool bIncludeInheritedGroups=true);

defaultproperties
{
	Tag=Styles
}
