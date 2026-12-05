#pragma once

class UInterpData;
class UInterpGroup;
class USeqAct_Interp;

namespace UE3::RetailUnrealEd
{
struct FMatineeTrackSelection
{
	USeqAct_Interp& Action;
	UInterpData& Data;
	UInterpGroup* Group;
};

// The active interpolation editor supplies its own data and group selection.
FMatineeTrackSelection GetMatineeTrackSelection();
}
