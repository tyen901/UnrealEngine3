class FogVolumeSphericalDensityInfo extends FogVolumeDensityInfo
	native
	placeable
	hidecategories(Navigation, Collision);

defaultproperties
{
	begin object name="FogVolumeComponent0" class=Engine.FogVolumeSphericalDensityComponent
		PreviewSphereRadius=DrawLightRadiusComponent'Engine.Default__FogVolumeSphericalDensityInfo.DrawSphereRadius0'
	end object
	DensityComponent=FogVolumeComponent0
	begin object name="Sprite"
	end object
	Components(0)=Sprite
	begin object name="DrawSphereRadius0" class=Engine.DrawLightRadiusComponent
	end object
	Components(1)=DrawSphereRadius0
	Components(2)=FogVolumeComponent0
}
