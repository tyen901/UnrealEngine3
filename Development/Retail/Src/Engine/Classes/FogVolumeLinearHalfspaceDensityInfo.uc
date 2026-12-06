class FogVolumeLinearHalfspaceDensityInfo extends FogVolumeDensityInfo
	native
	placeable
	hidecategories(Navigation, Collision);

defaultproperties
{
	begin object name="FogVolumeComponent0" class=Engine.FogVolumeLinearHalfspaceDensityComponent
	end object
	DensityComponent=FogVolumeComponent0
	begin object name="Sprite"
	end object
	Components(0)=Sprite
	Components(1)=FogVolumeComponent0
}
