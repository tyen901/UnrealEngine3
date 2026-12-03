#pragma once

#include "SequenceEvent.h"
#include "UnName.h"

namespace UE3::Engine
{
class RemoteEventWorld
{
public:
    virtual ~RemoteEventWorld() = default;
    virtual Core::UObject* GetWorldInfo() = 0;
    virtual bool IsGame() const = 0;
};

class SeqEventRemoteEvent : public SequenceEvent
{
public:
    static inline constexpr SequenceClass Class{&SequenceEvent::Class};

    explicit SeqEventRemoteEvent(SequenceEventWorld& World, Core::FName DefaultEvent,
        const SequenceClass& InClass = Class) : SequenceEvent(World, InClass), EventName(DefaultEvent)
    {
        PlayerOnly = false;
    }

    Core::FName EventName{};
};

class SeqActActivateRemoteEvent : public SequenceOp
{
public:
    static inline constexpr SequenceClass Class{&SequenceOp::Class};

    SeqActActivateRemoteEvent(RemoteEventWorld& InWorld, Core::FName DefaultEvent, const SequenceClass& InClass = Class)
        : SequenceOp(InClass), EventName(DefaultEvent), World(InWorld)
    {
        OutputLinks.clear();
    }

    void Activated(SequenceContext& Context) override;

    Core::UObject* Instigator = nullptr;
    Core::FName EventName{};

private:
    RemoteEventWorld& World;
};
}
