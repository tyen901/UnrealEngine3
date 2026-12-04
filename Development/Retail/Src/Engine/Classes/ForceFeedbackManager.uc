class ForceFeedbackManager extends Object within PlayerController
	native
	abstract
	transient;

var bool bAllowsForceFeedback;
var bool bIsPaused;
var ForceFeedbackWaveform FFWaveform;
var int CurrentSample;
var float ElapsedTime;
var float ScaleAllWaveformsBy;

simulated function PlayForceFeedbackWaveform(ForceFeedbackWaveform Waveform)
{
	// Retail preserves the current waveform when the new first sample is shorter.
	if (Waveform != None && FFWaveform != None && Waveform.Samples.Length > 0
		&& Waveform.Samples[0].Duration < FFWaveform.Samples[0].Duration)
	{
		return;
	}

	CurrentSample = 0;
	ElapsedTime = 0.0;
	bIsPaused = false;
	if (Waveform != None && Waveform.Samples.Length > 0 && bAllowsForceFeedback)
		FFWaveform = Waveform;
	else
		FFWaveform = None;
}

simulated function StopForceFeedbackWaveform(optional ForceFeedbackWaveform Waveform)
{
	if (Waveform == None || Waveform == FFWaveform)
		FFWaveform = None;
}

simulated function PauseWaveform(optional bool bPause)
{
	bIsPaused = bPause;
}

cpptext
{
protected:
	virtual void UpdateWaveformData(FLOAT DeltaTime);

public:
	virtual void ApplyForceFeedback(INT DeviceID, FLOAT DeltaTime) {}
	virtual void ForceClearWaveformData(INT DeviceID) {}
}

defaultproperties
{
	bAllowsForceFeedback=true
	ScaleAllWaveformsBy=1.0
}
