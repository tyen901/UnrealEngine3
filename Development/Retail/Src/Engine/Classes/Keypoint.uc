class Keypoint extends Actor
	abstract
	placeable
	native;

defaultproperties
{
	Begin Object Class=SpriteComponent Name=Sprite
		Sprite=Texture2D'EngineResources.S_Keypoint'
		HiddenGame=True
		AlwaysLoadOnClient=False
		AlwaysLoadOnServer=False
	End Object
	Components(0)=Sprite
	bStatic=True
	bHidden=True
	TickGroup=TG_DuringAsyncWork
}
