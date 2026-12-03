#pragma once

#include "Sequence.h"

#include <optional>
#include <span>

namespace UE3::Core { class UObject; }

namespace UE3::Engine
{
class SequenceEvent;

class SequenceEventWorld
{
public:
    virtual ~SequenceEventWorld() = default;
    virtual bool IsClient() const = 0;
    virtual bool IsServer() const = 0;
    virtual bool IsStandalone() const = 0;
    virtual bool HasBegunPlay() const = 0;
    virtual bool IsPendingKill(const SequenceEvent& Event) const = 0;
    virtual bool IsActorPendingKill(const Core::UObject& Actor) const = 0;
    virtual bool IsActorPlayerOwned(const Core::UObject& Actor) const = 0;
    virtual float TimeSeconds() const = 0;
    virtual void AddUniqueGeneratedEvent(Core::UObject& Actor, SequenceEvent& Event) = 0;
    virtual void EventRegisterEvent(SequenceEvent& Event) = 0;
    virtual std::span<Core::UObject** const> InstigatorVariables(SequenceEvent& Event) = 0;
};

class SequenceEvent : public SequenceOp
{
public:
    using OutputSelection = std::optional<std::span<const std::int32_t>>;

    static inline constexpr SequenceClass Class{&SequenceOp::Class};
    explicit SequenceEvent(SequenceEventWorld& InWorld, const SequenceClass& InClass = Class);

    virtual bool RegisterEvent();
    bool ScriptCheckActivate(Core::UObject* InOriginator, Core::UObject* InInstigator, SequenceContext& Context,
        bool Test = false, std::span<const std::int32_t> ActivateIndices = {}, bool PushTop = false);
    virtual bool CheckActivate(Core::UObject* InOriginator, Core::UObject* InInstigator,
        SequenceContext& Context, bool Test = false, OutputSelection ActivateIndices = {}, bool PushTop = false);
    virtual void ActivateEvent(Core::UObject* InOriginator, Core::UObject* InInstigator, SequenceContext& Context,
        OutputSelection ActivateIndices = {}, bool PushTop = false, bool FromQueued = false);

    void Deactivated(SequenceContext&) override {}
    void PostDeactivated(SequenceContext& Context) override;
    void Reset() override;
    virtual void InitializeLinkedVariableValues();

    Core::UObject* Originator = nullptr;
    Core::UObject* Instigator = nullptr;
    float ActivationTime = 0.0f;
    std::int32_t TriggerCount = 0;
    std::int32_t MaxTriggerCount = 1;
    float ReTriggerDelay = 0.0f;
    bool Enabled = true;
    bool PlayerOnly = true;
    bool Registered = false;
    bool ClientSideOnly = false;

private:
    struct QueuedActivation
    {
        Core::UObject* Originator;
        Core::UObject* Instigator;
        std::vector<std::int32_t> Indices;
        bool PushTop;
    };

    SequenceEventWorld& World;
    std::vector<QueuedActivation> QueuedActivations;
};
}
