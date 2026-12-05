#pragma once

class USoundCue;
class USoundNode;
class USoundNodeWave;
class wxWindow;

namespace UE3::RetailUnrealEd
{
	void OpenSoundCueEditor(wxWindow* Parent, USoundCue* Cue);
	void OpenSoundCueNodeProperties(wxWindow* Parent, USoundCue* Cue);
	void OpenSoundWaveQualityPreview(wxWindow* Parent, USoundNodeWave* Wave);
	UBOOL PlayEditorSound(USoundCue* Cue, USoundNode* Node = NULL, UBOOL bValidateData = TRUE);
	void StopEditorSound();
}
