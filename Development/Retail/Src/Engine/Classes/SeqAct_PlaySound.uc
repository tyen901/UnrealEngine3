class SeqAct_PlaySound extends SeqAct_Latent
	native(Sequence)
	hidecategories(Object);

var() SoundCue PlaySound;
var() float ExtraDelay;
var transient float SoundDuration;
var() float FadeInTime;
var() float FadeOutTime;
var() float VolumeMultiplier;
var() float PitchMultiplier;
var() bool bSuppressSubtitles;
var transient bool bStopped;

cpptext
{
	virtual void Activated();
	virtual UBOOL UpdateOp(FLOAT DeltaTime);
	virtual void DeActivated();
	void Stop();

protected:
	static void BuildSoundTargets(const TArray<UObject**>& LinkedObjects, TArray<UObject*>& SoundTargets);
	void StopSoundOnTargets(const TArray<UObject*>& SoundTargets, UBOOL bHasTargets);
	void BeginSoundDuration();
	void PlaySoundOnTargets(const TArray<UObject*>& SoundTargets, UBOOL bHasTargets);
}

defaultproperties
{
	VolumeMultiplier=1
	PitchMultiplier=1
	InputLinks(0)=(LinkDesc="Play")
	InputLinks(1)=(LinkDesc="Stop")
	OutputLinks(0)=(LinkDesc="Out")
	OutputLinks(1)=(LinkDesc="Finished")
	OutputLinks(2)=(LinkDesc="Stopped")
	ObjClassVersion=2
	ObjName="Play Sound"
	ObjCategory="Sound"
}
