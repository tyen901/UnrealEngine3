class SpotLightMovable extends SpotLight
	native
	placeable
	hidecategories(Navigation);

defaultproperties
{
	begin object name="DrawLightRadius0"
	end object
	begin object name="DrawInnerCone0"
	end object
	begin object name="DrawOuterCone0"
	end object
	begin object name="SpotLightComponent0"
		PreviewInnerCone=DrawInnerCone0
		PreviewOuterCone=DrawOuterCone0
		PreviewLightRadius=DrawLightRadius0
		CastDynamicShadows=true
		UseDirectLightMap=false
		LightingChannels=(Dynamic=true)
		LightAffectsClassification=LAC_DYNAMIC_AND_STATIC_AFFECTING
	end object
	LightComponent=SpotLightComponent0
	bStatic=false
	bHardAttach=true
	bMovable=true
	begin object name="Sprite"
		Sprite=Texture2D'EngineResources.LightIcons.Light_Spot_Moveable_DynamicsAndStatics'
	end object
	Components(0)=Sprite
	Components(1)=DrawLightRadius0
	Components(2)=DrawInnerCone0
	Components(3)=DrawOuterCone0
	Components(4)=SpotLightComponent0
	begin object name="ArrowComponent0"
	end object
	Components(5)=ArrowComponent0
	TickGroup=TG_DuringAsyncWork
}
