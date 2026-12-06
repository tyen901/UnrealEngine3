class ClipMarker extends Keypoint
	native
	placeable
	hidecategories(Navigation);

defaultproperties
{
	bEdShouldSnap=true
	begin object name="Sprite"
		Sprite=Texture2D'EngineResources.S_ClipMarker'
	end object
	Components(0)=Sprite
}
