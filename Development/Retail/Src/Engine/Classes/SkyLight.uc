class SkyLight extends Light
	native
	placeable
	hidecategories(Navigation);

defaultproperties
{
	begin object name="SkyLightComponent0" class=Engine.SkyLightComponent
		UseDirectLightMap=true
		bCanAffectDynamicPrimitivesOutsideDynamicChannel=true
	end object
	LightComponent=SkyLightComponent0
	begin object name="Sprite"
		Sprite=Texture2D'EngineResources.S_SkyLight'
	end object
	Components(0)=Sprite
	Components(1)=SkyLightComponent0
}
