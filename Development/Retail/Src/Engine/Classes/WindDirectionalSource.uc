class WindDirectionalSource extends Info
	placeable
	hidecategories(Navigation, Movement, Collision);

var() const editconst export editinline WindDirectionalSourceComponent Component;

defaultproperties
{
	begin object name="WindDirectionalSourceComponent0" class=Engine.WindDirectionalSourceComponent
	end object
	Component=WindDirectionalSourceComponent0
	bStatic=true
	begin object name="Sprite"
	end object
	Components(0)=Sprite
	Components(1)=WindDirectionalSourceComponent0
	begin object name="ArrowComponent0" class=Engine.ArrowComponent
		ArrowColor=(R=150,G=200,B=255,A=255)
	end object
	Components(2)=ArrowComponent0
}
