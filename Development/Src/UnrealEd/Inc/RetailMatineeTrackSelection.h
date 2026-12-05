#pragma once

class ACameraActor;
class UCameraAnim;
class UInterpData;
class UInterpGroup;
class USeqAct_Interp;
class wxWindow;

namespace UE3::RetailUnrealEd
{
struct FMatineeTrackSelection
{
	USeqAct_Interp& Action;
	UInterpData& Data;
	UInterpGroup* Group;
};

struct FMatineeCameraEdit
{
	UCameraAnim* Asset = NULL;
	ACameraActor* Camera = NULL;
	void (*Finish)(UCameraAnim&, USeqAct_Interp&, ACameraActor&) = NULL;
};

FMatineeTrackSelection GetMatineeTrackSelection();
void OpenMatinee(wxWindow& Parent, USeqAct_Interp& Action, UInterpGroup* CameraGroup = NULL,
	const FMatineeCameraEdit& CameraEdit = {});
}
