class UIDataStore_StringAliasMap extends UIDataStore
	native(UIPrivate)
	config(Game)
	transient;

struct native UIMenuInputMap
{
	var name FieldName;
	var name Set;
	var string MappedText;
};

var config array<UIMenuInputMap> MenuInputMapArray;
var const private native transient Map_Mirror MenuInputSets{TMap<FName, TMap<FName, INT> >};
var const transient int PlayerIndex;

native final function LocalPlayer GetPlayerOwner() const;
native final function int FindMappingWithFieldName(optional string FieldName, optional string SetName);
native function int GetStringWithFieldName(string FieldName, out string MappedString);

defaultproperties
{
	Tag=StringAliasMap
	PlayerIndex=INDEX_NONE
}
