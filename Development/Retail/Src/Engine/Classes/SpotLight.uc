class SpotLight extends Light
	native
	placeable
	hidecategories(Navigation);

defaultproperties
{
	begin object name="SpotLightComponent0" class=Engine.SpotLightComponent
		PreviewInnerCone=DrawLightConeComponent'Engine.Default__SpotLight.DrawInnerCone0'
		PreviewOuterCone=DrawLightConeComponent'Engine.Default__SpotLight.DrawOuterCone0'
		PreviewLightRadius=DrawLightRadiusComponent'Engine.Default__SpotLight.DrawLightRadius0'
		CastDynamicShadows=false
		UseDirectLightMap=true
		LightingChannels=(Dynamic=false)
		LightAffectsClassification=LAC_STATIC_AFFECTING
	end object
	LightComponent=SpotLightComponent0
	begin object name="Sprite"
		Sprite=Texture2D'EngineResources.LightIcons.Light_Spot_Stationary_Statics'
	end object
	Components(0)=Sprite
	begin object name="DrawLightRadius0" class=Engine.DrawLightRadiusComponent
	end object
	Components(1)=DrawLightRadius0
	begin object name="DrawInnerCone0" class=Engine.DrawLightConeComponent
	end object
	Components(2)=DrawInnerCone0
	begin object name="DrawOuterCone0" class=Engine.DrawLightConeComponent
		ConeColor=(R=200,G=255,B=255,A=255)
	end object
	Components(3)=DrawOuterCone0
	Components(4)=SpotLightComponent0
	begin object name="ArrowComponent0" class=Engine.ArrowComponent
		ArrowColor=(R=150,G=200,B=255,A=255)
	end object
	Components(5)=ArrowComponent0
	Rotation=(Pitch=-16384,Yaw=0,Roll=0)
	DesiredRotation=(Pitch=-16384,Yaw=0,Roll=0)
}
