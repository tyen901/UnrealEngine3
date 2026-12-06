class PointLightToggleable extends PointLight
	native
	placeable
	hidecategories(Navigation);

defaultproperties
{
	begin object name="PointLightComponent0"
		PreviewLightRadius=DrawLightRadiusComponent'Engine.Default__PointLightToggleable.DrawLightRadius0'
		UseDirectLightMap=false
	end object
	LightComponent=PointLightComponent0
	bStatic=false
	bHardAttach=true
	begin object name="Sprite"
		Sprite=Texture2D'EngineResources.LightIcons.Light_Point_Toggleable_Statics'
	end object
	Components(0)=Sprite
	begin object name="DrawLightRadius0"
	end object
	Components(1)=DrawLightRadius0
	Components(2)=PointLightComponent0
	TickGroup=TG_DuringAsyncWork
}
