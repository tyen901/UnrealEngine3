#include "WorldSequences.h"

#include "Sequence.h"

namespace UE3::Engine
{
void WorldSequences::TickGameSequences(const WorldSequenceTick& Tick, SequenceContext& Context)
{
    if (Tick.TickType == LevelTick::TimeOnly || Tick.Paused ||
        (Tick.ServerConnection && Tick.ServerConnection != ServerConnectionState::Open) ||
        Tick.PlayersOnly || !IsGame)
        return;

    for (std::size_t Index = 0; Index < CurrentLevel->GameSequences.size(); ++Index)
        if (auto* Root = CurrentLevel->GameSequences[Index])
            Root->UpdateOp(Tick.DeltaSeconds, Context);
}
}
