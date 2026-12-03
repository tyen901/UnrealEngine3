#pragma once

#include "InterpGroup.h"
#include "UnName.h"

namespace UE3::Engine
{
class SeqActInterp;

struct InterpEventKey
{
    float Time;
    Core::FName EventName{};
};

struct InterpTrackInstEvent : InterpTrackInst
{
    void RestoreActorState(const InterpTrack&) override {}
    void InitTrackInst(const SeqActInterp& Action) noexcept;

    float LastUpdatePosition = 0.0f;
};

struct InterpTrackEvent : InterpTrack
{
    void UpdateTrack(float NewPosition, InterpTrackInst& Instance, SeqActInterp& Action, bool Jump) const override;
    void PreviewUpdateTrack(float, InterpTrackInst&, SeqActInterp&) const override {}

    std::vector<InterpEventKey> EventTrack;
    bool FireEventsWhenForwards = true;
    bool FireEventsWhenBackwards = true;
    bool FireEventsWhenJumpingForwards = false;
};
}
