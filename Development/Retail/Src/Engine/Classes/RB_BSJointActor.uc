class RB_BSJointActor extends RB_ConstraintActor
	placeable
	hidecategories(Navigation);

defaultproperties
{
	begin object name="MyBSJointSetup" class=Engine.RB_BSJointSetup
	end object
	ConstraintSetup=MyBSJointSetup
	begin object name="MyConstraintInstance"
	end object
	ConstraintInstance=MyConstraintInstance
	begin object name="Sprite"
		Sprite=Texture2D'EngineResources.S_KBSJoint'
	end object
	Components(0)=Sprite
	begin object name="MyConDrawComponent"
	end object
	Components(1)=MyConDrawComponent
}
