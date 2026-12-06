class MaterialInstanceActor extends Actor
	native
	placeable
	hidecategories(Navigation, Movement, Advanced, Collision, Display, Actor, Attachment);

var() MaterialInstanceConstant MatInst;

defaultproperties
{
	bNoDelete=true
	begin object name="Sprite" class=Engine.SpriteComponent
		Sprite=Texture2D'EngineResources.MatInstActSprite'
		HiddenGame=true
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
	end object
	Components(0)=Sprite
}
