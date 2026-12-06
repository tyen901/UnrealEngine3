class PointLight extends Light
	native
	placeable
	hidecategories(Navigation);

defaultproperties
{
	begin object name="PointLightComponent0" class=Engine.PointLightComponent
		PreviewLightRadius=DrawLightRadiusComponent'Engine.Default__PointLight.DrawLightRadius0'
		CastDynamicShadows=false
		UseDirectLightMap=true
		LightingChannels=(Dynamic=false)
		LightAffectsClassification=LAC_STATIC_AFFECTING
	end object
	LightComponent=PointLightComponent0
	begin object name="Sprite"
	end object
	Components(0)=Sprite
	begin object name="DrawLightRadius0" class=Engine.DrawLightRadiusComponent
	end object
	Components(1)=DrawLightRadius0
	Components(2)=PointLightComponent0
}
