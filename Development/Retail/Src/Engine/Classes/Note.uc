class Note extends Actor
	native
	placeable
	hidecategories(Navigation);

var() string Text;

defaultproperties
{
	bStatic=true
	bHidden=true
	bNoDelete=true
	bMovable=false
	begin object name="Arrow" class=Engine.ArrowComponent
		ArrowColor=(R=150,G=200,B=255,A=255)
		ArrowSize=0.5000000
	end object
	Components(0)=Arrow
	begin object name="Sprite" class=Engine.SpriteComponent
		Sprite=Texture2D'EngineResources.S_Note'
		HiddenGame=true
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
	end object
	Components(1)=Sprite
	TickGroup=TG_DuringAsyncWork
}
