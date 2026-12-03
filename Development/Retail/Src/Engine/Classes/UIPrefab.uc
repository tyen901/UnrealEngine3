class UIPrefab extends UIObject
	native(UIPrivate)
	notplaceable;

struct native ArchetypeInstancePair
{
	var transient UIObject WidgetArchetype;
	var transient UIObject WidgetInstance;
	var transient float ArchetypeBounds[4];
	var transient float InstanceBounds[4];
};

var const int PrefabVersion, InternalPrefabVersion;
var const editoronly Texture2D PrefabPreview;
var const transient int ModificationCounter;

defaultproperties
{
	Begin Object Class=UIComp_Event Name=WidgetEventComponent
	End Object
	EventProvider=WidgetEventComponent
}
