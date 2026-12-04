class SceneCaptureActor extends Actor
	native
	abstract
	hidecategories(Navigation);

var() const export editinline SceneCaptureComponent SceneCapture;

defaultproperties
{
	Begin Object Class=SpriteComponent Name=Sprite
		HiddenGame=true
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
	End Object
	Components(0)=Sprite
	bNoDelete=true
	RemoteRole=ROLE_SimulatedProxy
}
