class PointLightMovable extends PointLight
	native
	placeable
	hidecategories(Navigation);

defaultproperties
{
	begin object name="PointLightComponent0"
		PreviewLightRadius=DrawLightRadiusComponent'Engine.Default__PointLightMovable.DrawLightRadius0'
		CastDynamicShadows=true
		UseDirectLightMap=false
		LightingChannels=(Dynamic=true)
		LightAffectsClassification=LAC_DYNAMIC_AND_STATIC_AFFECTING
	end object
	LightComponent=PointLightComponent0
	bStatic=false
	bHardAttach=true
	bMovable=true
	begin object name="Sprite"
		Sprite=Texture2D'EngineResources.LightIcons.Light_Point_Moveable_DynamicsAndStatics'
	end object
	Components(0)=Sprite
	begin object name="DrawLightRadius0"
	end object
	Components(1)=DrawLightRadius0
	Components(2)=PointLightComponent0
	TickGroup=TG_DuringAsyncWork
}
