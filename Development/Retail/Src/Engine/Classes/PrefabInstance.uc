class PrefabInstance extends Actor
	native
	notplaceable
	hidecategories(Navigation);

var const Prefab TemplatePrefab;
var const int TemplateVersion;
var native const map{VOID,VOID} ArchetypeToInstanceMap;
var const Sequence SequenceInstance;
var const int PI_PackageVersion;
var const int PI_LicenseePackageVersion;
var const array<byte> PI_Bytes;
var const array<Object> PI_CompleteObjects;
var const array<Object> PI_ReferencedObjects;
var const array<string> PI_SavedNames;
var native const map{VOID,VOID} PI_ObjectMap;

defaultproperties
{
	PI_PackageVersion=-1
	PI_LicenseePackageVersion=-1
	begin object name="Sprite" class=Engine.SpriteComponent
		Sprite=Texture2D'EngineResources.PrefabSprite'
		HiddenGame=true
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
	end object
	Components(0)=Sprite
	TickGroup=TG_DuringAsyncWork
}
