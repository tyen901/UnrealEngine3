class SpotLightToggleable extends SpotLight
	native
	placeable
	hidecategories(Navigation);

defaultproperties
{
	begin object name="SpotLightComponent0"
		PreviewInnerCone=DrawLightConeComponent'Engine.Default__SpotLightToggleable.DrawInnerCone0'
		PreviewOuterCone=DrawLightConeComponent'Engine.Default__SpotLightToggleable.DrawOuterCone0'
		PreviewLightRadius=DrawLightRadiusComponent'Engine.Default__SpotLightToggleable.DrawLightRadius0'
		UseDirectLightMap=false
	end object
	LightComponent=SpotLightComponent0
	bStatic=false
	bHardAttach=true
	begin object name="Sprite"
		Sprite=Texture2D'EngineResources.LightIcons.Light_Spot_Toggleable_Statics'
	end object
	Components(0)=Sprite
	begin object name="DrawLightRadius0"
	end object
	Components(1)=DrawLightRadius0
	begin object name="DrawInnerCone0"
	end object
	Components(2)=DrawInnerCone0
	begin object name="DrawOuterCone0"
	end object
	Components(3)=DrawOuterCone0
	Components(4)=SpotLightComponent0
	begin object name="ArrowComponent0"
	end object
	Components(5)=ArrowComponent0
	TickGroup=TG_DuringAsyncWork
}
