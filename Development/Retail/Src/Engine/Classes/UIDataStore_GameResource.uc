class UIDataStore_GameResource extends UIDataStore
	native(UIPrivate)
	config(Game)
	implements(UIListElementProvider);

struct native GameResourceDataProvider
{
	var config name ProviderTag;
	var config string ProviderClassName;
	var transient class<UIResourceDataProvider> ProviderClass;
};

var config array<GameResourceDataProvider> ElementProviderTypes;
var const private native transient MultiMap_Mirror ListElementProviders{TMultiMap<FName,class UUIResourceDataProvider*>};

defaultproperties
{
	Tag=GameResources
	ElementProviderTypes(0)=(ProviderTag=GameTypes,ProviderClassName="Engine.UIGameInfoSummary")
	ElementProviderTypes(1)=(ProviderTag=KeyBindings,ProviderClassName="TdGame.UIDataProvider_TdKeyBinding")
}
