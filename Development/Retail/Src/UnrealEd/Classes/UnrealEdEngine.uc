class UnrealEdEngine extends EditorEngine
	transient
	native
	config(Engine)
	noexport;

struct native ClassMoveInfo
{
	var config string ClassName;
	var config string PackageName;
	var config string GroupName;
	var config bool bActive;

	structdefaultproperties
	{
		ClassName=""
		PackageName=""
		GroupName=""
		bActive=false
	}
};

var const noexport Pointer NotifyVtbl;
var const UnrealEdOptions EditorOptionsInst;
var const BrowserManager BrowserManager;
var const ThumbnailManager ThumbnailManager;
var config string BrowserManagerClassName;
var config string ThumbnailManagerClassName;
var const config int AutoSaveIndex;
var const float AutosaveCount;
var(Advanced) config bool AutoSave;
var(Advanced) config int AutosaveTimeMinutes;
var const Material MaterialCopyPasteBuffer;
var const Object MatineeCopyPasteBuffer;
var array<AnimationCompressionAlgorithm> AnimationCompressionAlgorithms;
var config array<config string> PackagesToBeFullyLoadedAtStartup;
var config array<config name> HiddenKismetClassNames;
var config array<config ClassMoveInfo> ClassRelocationInfo;

defaultproperties
{
	NotifyVtbl=()
}
