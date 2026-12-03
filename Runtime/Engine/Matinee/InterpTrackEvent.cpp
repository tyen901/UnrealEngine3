#include "InterpTrackEvent.h"

#include "SeqActInterp.h"

namespace UE3::Engine
{
void InterpTrackInstEvent::InitTrackInst(const SeqActInterp& Action) noexcept
{
    LastUpdatePosition = Action.Position;
}

void InterpTrackEvent::UpdateTrack(float NewPosition, InterpTrackInst& InInstance,
    SeqActInterp& Action, bool Jump) const
{
    auto& Instance = static_cast<InterpTrackInstEvent&>(InInstance);
    const bool Reverse = Action.ReversePlayback;
    const bool AllowJump = !Jump || (!Reverse && FireEventsWhenJumpingForwards);
    const bool Fire = Reverse ? FireEventsWhenBackwards : FireEventsWhenForwards || (Jump && FireEventsWhenJumpingForwards);
    if (Fire && AllowJump)
    {
        constexpr float EndpointExpansion = 0.0001f;
        const float MinTime = Reverse
            ? NewPosition - (NewPosition == 0.0f ? EndpointExpansion : 0.0f)
            : Instance.LastUpdatePosition;
        const float MaxTime = Reverse
            ? Instance.LastUpdatePosition
            : NewPosition + (NewPosition == Action.Data->InterpLength ? EndpointExpansion : 0.0f);
        for (const auto& Event : EventTrack)
        {
            if (Action.ReversePlayback ? (Event.Time > MinTime && Event.Time <= MaxTime)
                : (Event.Time >= MinTime && Event.Time < MaxTime))
                Action.ActivateNamedOutput(Event.EventName);
        }
    }
    Instance.LastUpdatePosition = NewPosition;
}
}
