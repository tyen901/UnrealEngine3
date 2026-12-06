class DirectionalLightToggleable extends DirectionalLight
	native
	placeable
	hidecategories(Navigation);

defaultproperties
{
	begin object name="DirectionalLightComponent0"
		UseDirectLightMap=false
		LightAffectsClassification=LAC_DYNAMIC_AND_STATIC_AFFECTING
	end object
	LightComponent=DirectionalLightComponent0
	bStatic=false
	bHardAttach=true
	begin object name="Sprite"
		Sprite=Texture2D'EngineResources.LightIcons.Light_Directional_Toggleable_DynamicsAndStatics'
	end object
	Components(0)=Sprite
	Components(1)=DirectionalLightComponent0
	begin object name="ArrowComponent0"
	end object
	Components(2)=ArrowComponent0
	TickGroup=TG_DuringAsyncWork
}
