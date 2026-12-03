#pragma once

#include <cstdint>
#include <optional>
#include <vector>

namespace UE3::Engine
{
class Sequence;
struct SequenceContext;

struct LevelSequences
{
    Sequence* GetGameSequence() const noexcept
    {
        return GameSequences.empty() ? nullptr : GameSequences.front();
    }

    std::vector<Sequence*> GameSequences;
};

enum class LevelTick : std::uint8_t
{
    TimeOnly = 0,
    ViewportsOnly = 1,
    All = 2
};

enum class ServerConnectionState : std::uint8_t
{
    Invalid = 0,
    Closed = 1,
    Pending = 2,
    Open = 3
};

struct WorldSequenceTick
{
    float DeltaSeconds;
    LevelTick TickType;
    bool Paused;
    bool PlayersOnly;
    std::optional<ServerConnectionState> ServerConnection;
};

struct WorldSequences
{
    Sequence* GetGameSequence(const LevelSequences* OwnerLevel = nullptr) const noexcept
    {
        return (OwnerLevel ? *OwnerLevel : *CurrentLevel).GetGameSequence();
    }

    void TickGameSequences(const WorldSequenceTick& Tick, SequenceContext& Context);

    LevelSequences* CurrentLevel;
    bool IsGame;
};
}
