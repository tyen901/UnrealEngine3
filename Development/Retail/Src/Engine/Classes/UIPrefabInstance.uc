class UIPrefabInstance extends UIObject
	native
	hidecategories(Object, UIRoot);

var archetype const UIPrefab SourcePrefab;
var const int PrefabInstanceVersion;
var native const map{VOID,VOID} ArchetypeToInstanceMap;
var editoronly const int PI_PackageVersion;
var editoronly const int PI_LicenseePackageVersion;
var editoronly const int PI_DataOffset;
var editoronly const array<byte> PI_Bytes;
var editoronly const array<Object> PI_CompleteObjects;
var editoronly const array<Object> PI_ReferencedObjects;
var editoronly const array<string> PI_SavedNames;
var native const map{VOID,VOID} PI_ObjectMap;

native final function DetachFromSourcePrefab();

defaultproperties
{
	Begin Object Name=WidgetEventComponent
	End Object
	PI_PackageVersion=-1
	PI_LicenseePackageVersion=-1
	EventProvider=WidgetEventComponent
}
