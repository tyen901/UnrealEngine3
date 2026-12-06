class RB_PulleyJointActor extends RB_ConstraintActor
	placeable
	hidecategories(Navigation);

defaultproperties
{
	begin object name="MyPulleyJointSetup" class=Engine.RB_PulleyJointSetup
	end object
	ConstraintSetup=MyPulleyJointSetup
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
