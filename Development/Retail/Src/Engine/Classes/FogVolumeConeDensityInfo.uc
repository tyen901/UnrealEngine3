class FogVolumeConeDensityInfo extends FogVolumeDensityInfo
	abstract
	native
	notplaceable
	hidecategories(Navigation, Collision);

defaultproperties
{
	begin object name="FogVolumeComponent0" class=Engine.FogVolumeConeDensityComponent
		PreviewCone=DrawLightConeComponent'Engine.Default__FogVolumeConeDensityInfo.DrawCone0'
	end object
	DensityComponent=FogVolumeComponent0
	begin object name="Sprite"
	end object
	Components(0)=Sprite
	begin object name="DrawCone0" class=Engine.DrawLightConeComponent
		ConeColor=(R=200,G=255,B=255,A=255)
	end object
	Components(1)=DrawCone0
	Components(2)=FogVolumeComponent0
}
