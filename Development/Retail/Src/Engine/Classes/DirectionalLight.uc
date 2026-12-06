class DirectionalLight extends Light
	native
	placeable
	hidecategories(Navigation);

defaultproperties
{
	begin object name="DirectionalLightComponent0" class=Engine.DirectionalLightComponent
		UseDirectLightMap=true
	end object
	LightComponent=DirectionalLightComponent0
	begin object name="Sprite"
		Sprite=Texture2D'EngineResources.LightIcons.Light_Directional_Stationary_UserSelected'
	end object
	Components(0)=Sprite
	Components(1)=DirectionalLightComponent0
	begin object name="ArrowComponent0" class=Engine.ArrowComponent
		ArrowColor=(R=150,G=200,B=255,A=255)
	end object
	Components(2)=ArrowComponent0
	Rotation=(Pitch=-16384,Yaw=0,Roll=0)
	DesiredRotation=(Pitch=-16384,Yaw=0,Roll=0)
}
