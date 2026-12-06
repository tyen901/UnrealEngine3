class RB_HingeActor extends RB_ConstraintActor
	placeable
	hidecategories(Navigation);

defaultproperties
{
	begin object name="MyHingeSetup" class=Engine.RB_HingeSetup
	end object
	ConstraintSetup=MyHingeSetup
	begin object name="MyConstraintInstance"
	end object
	ConstraintInstance=MyConstraintInstance
	begin object name="Sprite"
		Sprite=Texture2D'EngineResources.S_KHinge'
	end object
	Components(0)=Sprite
	begin object name="MyConDrawComponent"
	end object
	Components(1)=MyConDrawComponent
	begin object name="ArrowComponent0" class=Engine.ArrowComponent
		ArrowColor=(R=255,G=64,B=64,A=255)
	end object
	Components(2)=ArrowComponent0
}
