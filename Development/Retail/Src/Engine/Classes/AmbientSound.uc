class AmbientSound extends Keypoint
	native(Sound)
	placeable
	hidecategories(Navigation);

var() bool bAutoPlay;
var bool bIsPlaying;
var(Audio) const export editconst editinline AudioComponent AudioComponent;

defaultproperties
{
	Begin Object Name=Sprite
		Sprite=Texture2D'EngineResources.S_Ambient'
	End Object

	Begin Object Class=AudioComponent Name=AudioComponent0
		bStopWhenOwnerDestroyed=True
		bShouldRemainActiveIfDropped=True
	End Object

	bAutoPlay=True
	AudioComponent=AudioComponent0
	Components(0)=Sprite
	Components(1)=AudioComponent0
}
