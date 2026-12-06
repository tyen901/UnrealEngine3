class RB_ConstraintActorSpawnable extends RB_ConstraintActor
	notplaceable
	hidecategories(Navigation);

defaultproperties
{
	begin object name="MyConstraintSetup" class=Engine.RB_ConstraintSetup
	end object
	ConstraintSetup=MyConstraintSetup
	begin object name="MyConstraintInstance"
	end object
	ConstraintInstance=MyConstraintInstance
	bNoDelete=false
	begin object name="Sprite"
	end object
	Components(0)=Sprite
	begin object name="MyConDrawComponent"
	end object
	Components(1)=MyConDrawComponent
}
