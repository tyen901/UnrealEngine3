#pragma once

#include "SequenceEvent.h"

namespace UE3::Engine
{
class SeqEventLevelLoaded : public SequenceEvent
{
public:
    static inline constexpr SequenceClass Class{&SequenceEvent::Class};

    explicit SeqEventLevelLoaded(SequenceEventWorld& World, const SequenceClass& InClass = Class)
        : SequenceEvent(World, InClass)
    {
        PlayerOnly = false;
    }
};

class SeqEventPlayerSpawned : public SequenceEvent
{
public:
    static inline constexpr SequenceClass Class{&SequenceEvent::Class};

    explicit SeqEventPlayerSpawned(SequenceEventWorld& World, const SequenceClass& InClass = Class)
        : SequenceEvent(World, InClass)
    {}

    Core::UObject* SpawnPoint = nullptr;
};
}
