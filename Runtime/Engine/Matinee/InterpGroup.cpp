#include "InterpGroup.h"

#include "MatineeAnimation.h"

#include <algorithm>

namespace UE3::Engine
{
void InterpGroupInst::UpdateGroup(SeqActInterp& Action, float Position, bool Preview, bool Jump)
{
    bool HasFaceFx = false;
    for (const bool FaceFxPass : {false, true})
    {
        for (std::size_t Index = 0; Index < Tracks.size(); ++Index)
        {
            const auto [Track, Instance] = Tracks[Index];
            const bool IsFaceFx = Track->IsFaceFx();
            HasFaceFx |= IsFaceFx;
            if (IsFaceFx != FaceFxPass)
                continue;
            if (Track->Disabled)
                Instance->RestoreActorState(*Track);
            else if (Preview)
                Track->PreviewUpdateTrack(Position, *Instance, Action);
            else
                Track->UpdateTrack(Position, *Instance, Action, Jump);
        }
        if (!HasFaceFx)
            break;
    }
    UpdateAnimWeights(Action, Position, Preview, Jump);
    if (Preview && std::ranges::any_of(Tracks, [](const TrackBinding& Entry) { return Entry.Track->NeedsAnimControl; }))
        UpdateAttachedActors();
}

void InterpGroupInst::BeginDirectAnimation(SkeletalMeshActorAnimation& Actor, const MatineeAnimSets& Sets)
{
    DirectAnimation = &Actor;
    Actor.BeginAnimControl(Sets);
}

void InterpGroupInst::FinishDirectAnimation()
{
    if (DirectAnimation && !DirectAnimation->Deleted)
        DirectAnimation->FinishAnimControl();
    DirectAnimation = nullptr;
}

}
