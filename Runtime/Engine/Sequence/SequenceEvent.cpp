#include "SequenceEvent.h"

#include <bit>
#include <utility>

namespace UE3::Engine
{
SequenceEvent::SequenceEvent(SequenceEventWorld& InWorld, const SequenceClass& InClass)
    : SequenceOp(InClass), World(InWorld)
{
    InputLinks.clear();
}

bool SequenceEvent::RegisterEvent()
{
    if (Originator && !World.IsActorPendingKill(*Originator))
        World.AddUniqueGeneratedEvent(*Originator, *this);
    World.EventRegisterEvent(*this);
    Registered = true;
    return Registered;
}

bool SequenceEvent::ScriptCheckActivate(Core::UObject* InOriginator, Core::UObject* InInstigator,
    SequenceContext& Context, bool Test, std::span<const std::int32_t> ActivateIndices, bool PushTop)
{
    return CheckActivate(InOriginator, InInstigator, Context, Test,
        ActivateIndices.empty() ? OutputSelection{} : OutputSelection{ActivateIndices}, PushTop);
}

bool SequenceEvent::CheckActivate(Core::UObject* InOriginator, Core::UObject* InInstigator,
    SequenceContext& Context, bool Test, OutputSelection ActivateIndices, bool PushTop)
{
    const bool AppropriateWorld = ClientSideOnly ? World.IsClient() : World.IsServer() || World.IsStandalone();
    if (!AppropriateWorld || !World.HasBegunPlay() || World.IsPendingKill(*this) ||
        (ParentSequence && !ParentSequence->IsEnabled()) || !InOriginator)
        return false;
    if (PlayerOnly && (!InInstigator || !World.IsActorPlayerOwned(*InInstigator)))
        return false;
    if (MaxTriggerCount != 0 && TriggerCount >= MaxTriggerCount)
        return false;
    if (ReTriggerDelay != 0.0f && TriggerCount != 0 &&
        !(static_cast<long double>(World.TimeSeconds()) - ActivationTime > ReTriggerDelay))
        return false;
    if (!Test && Enabled)
        ActivateEvent(InOriginator, InInstigator, Context, ActivateIndices, PushTop);
    return true;
}

void SequenceEvent::ActivateEvent(Core::UObject* InOriginator, Core::UObject* InInstigator,
    SequenceContext& Context, OutputSelection ActivateIndices, bool PushTop, bool FromQueued)
{
    Originator = InOriginator;
    Instigator = InInstigator;
    if (!FromQueued)
    {
        ActivationTime = World.TimeSeconds();
        TriggerCount = std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(TriggerCount) + 1u);
    }
    if (Active)
    {
        auto& Request = QueuedActivations.emplace_back(InOriginator, InInstigator, std::vector<std::int32_t>{}, PushTop);
        if (ActivateIndices)
            Request.Indices.assign(ActivateIndices->begin(), ActivateIndices->end());
        return;
    }

    Active = true;
    Activated(Context);
    Context.Bindings.EventActivated(*this);
    InitializeLinkedVariableValues();
    Context.Bindings.PopulateLinkedVariableValues(*this);

    if (ActivateIndices)
    {
        for (auto Index : *ActivateIndices)
            if (Index >= 0 && static_cast<std::size_t>(Index) < OutputLinks.size())
                OutputLinks[Index].Activate(Context.IsEditor);
    }
    else
    {
        for (auto& Output : OutputLinks)
            Output.Activate(Context.IsEditor);
    }
    if (Context.OnScreenKismetWarnings && OutputObjCommentToScreen)
        Context.Bindings.DisplayObjectComment(*this);
    ParentSequence->QueueSequenceOp(this, PushTop);
}

void SequenceEvent::InitializeLinkedVariableValues()
{
    for (auto** Variable : World.InstigatorVariables(*this))
        *Variable = Instigator;
}

void SequenceEvent::Reset()
{
    ActivationTime = 0.0f;
    TriggerCount = 0;
    Instigator = nullptr;
}

void SequenceEvent::PostDeactivated(SequenceContext& Context)
{
    if (QueuedActivations.empty())
        return;
    const auto Request = std::move(QueuedActivations.front());
    const OutputSelection Indices = Request.Indices.empty() ? OutputSelection{} : OutputSelection{Request.Indices};
    ActivateEvent(Request.Originator, Request.Instigator, Context, Indices, Request.PushTop, true);
    QueuedActivations.erase(QueuedActivations.begin());
}
}
