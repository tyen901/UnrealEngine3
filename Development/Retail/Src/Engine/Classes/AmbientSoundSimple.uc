class AmbientSoundSimple extends AmbientSound
	native(Sound)
	hidecategories(Audio);

var() editconst editinline SoundNodeAmbient AmbientProperties;
var const export editinline SoundCue SoundCueInstance;
var const export editinline SoundNodeAmbient SoundNodeInstance;

defaultproperties
{
	Begin Object Name=Sprite
	End Object

	Begin Object Class=DrawSoundRadiusComponent Name=DrawSoundRadius0
	End Object

	Begin Object Class=SoundCue Name=SoundCue0
		SoundGroup=Ambient
	End Object

	Begin Object Class=SoundNodeAmbient Name=SoundNodeAmbient0
	End Object

	Begin Object Name=AudioComponent0
		PreviewSoundRadius=DrawSoundRadius0
	End Object

	SoundCueInstance=SoundCue0
	SoundNodeInstance=SoundNodeAmbient0
	AudioComponent=AudioComponent0
	Components(0)=Sprite
	Components(1)=AudioComponent0
	Components(2)=DrawSoundRadius0
}
