#include "Sequence.h"

#include "SequenceEvent.h"

#include <algorithm>

namespace UE3::Engine
{
bool SequenceObject::IsA(const SequenceClass* DesiredClass) const noexcept
{
    if (!DesiredClass)
        return true;
    for (auto* Current = &ObjectClass; Current; Current = Current->Super)
        if (Current == DesiredClass)
            return true;
    return false;
}

void SequenceOp::Deactivated(SequenceContext& Context)
{
    if (AutoActivateOutputLinks)
        for (auto& Output : OutputLinks)
            Output.Activate(Context.IsEditor);
}

void SequenceOp::OnReceivedImpulse(SequenceOp* Activator, std::int32_t)
{
    if (Activator)
        PlayerIndex = Activator->PlayerIndex;
}

LatentSequenceAction::LatentSequenceAction(const SequenceClass& InClass) : SequenceOp(InClass)
{
    LatentExecution = true;
    OutputLinks.resize(2);
}

bool LatentSequenceAction::UpdateOp(float DeltaTime, SequenceContext& Context)
{
    if (Aborted)
        LatentActors.clear();
    else
        std::erase_if(LatentActors, [this](const auto* Actor) {
            return !Actor || Actor->IsPendingKill() || !Actor->HasLatentAction(*this);
        });
    return !Update(DeltaTime, Context.IsEditor, Context.Warnings) && LatentActors.empty();
}

void LatentSequenceAction::Deactivated(SequenceContext& Context)
{
    if (!OutputLinks.empty())
        OutputLinks[Aborted && OutputLinks.size() > 1 ? 1 : 0].Activate(Context.IsEditor);
    Aborted = false;
}

void Sequence::Reset()
{
    for (std::size_t Index = 0; Index < SequenceObjects.size(); ++Index)
    {
        auto* Object = SequenceObjects[Index];
        if (Object && Object->IsA(&SequenceOp::Class))
            static_cast<SequenceOp*>(Object)->Reset();
    }
}

bool Sequence::IsEnabled() const
{
    return Enabled && (!ParentSequence || ParentSequence->IsEnabled());
}

bool Sequence::UpdateOp(float DeltaTime, SequenceContext& Context)
{
    for (std::size_t I = 0; I < UnregisteredEvents.size();)
    {
        if (UnregisteredEvents[I]->RegisterEvent())
            UnregisteredEvents.erase(UnregisteredEvents.begin() + I);
        else
            ++I;
    }
    if (IsEnabled())
    {
        ExecuteActiveOps(DeltaTime, 0, Context);
        for (std::size_t I = 0; I < NestedSequences.size();)
        {
            if (auto* Child = NestedSequences[I])
            {
                Child->UpdateOp(DeltaTime, Context);
                ++I;
            }
            else
                NestedSequences.erase(NestedSequences.begin() + I);
        }
    }
    return false;
}

void Sequence::FindSeqObjectsByClass(const SequenceClass* DesiredClass,
    std::vector<SequenceObject*>& OutputObjects, bool Recursive, bool IsGame) const
{
    for (auto* Object : SequenceObjects)
        if (Object && Object->IsA(DesiredClass))
            OutputObjects.push_back(Object);
    if (!Recursive)
        return;
    if (IsGame)
    {
        for (auto* Child : NestedSequences)
            if (Child)
                Child->FindSeqObjectsByClass(DesiredClass, OutputObjects, true, true);
    }
    else
    {
        for (auto* Object : SequenceObjects)
            if (Object && Object->IsA(&Sequence::Class))
                static_cast<Sequence*>(Object)->FindSeqObjectsByClass(DesiredClass, OutputObjects, true, false);
    }
}

bool Sequence::QueueSequenceOp(SequenceOp* Op, bool PushTop)
{
    if (!Op)
        return false;
    if (std::find(ActiveSequenceOps.begin(), ActiveSequenceOps.end(), Op) == ActiveSequenceOps.end())
        ActiveSequenceOps.insert(PushTop ? ActiveSequenceOps.end() : ActiveSequenceOps.begin(), Op);
    return true;
}

void Sequence::RemoveActiveSequenceOp(SequenceOp* Op)
{
    std::erase(ActiveSequenceOps, Op);
}

void Sequence::ActivateInput(const Activation& Request, bool PushTop, SequenceContext& Context)
{
    auto& Op = *Request.Op;
    if (!Op.InputLinks[Request.Input].Activate(Context.IsEditor))
        return;
    Op.OnReceivedImpulse(Request.Activator, Request.Input);
    if (PushTop)
        QueueSequenceOp(&Op, true);
    if (Context.OnScreenKismetWarnings && Op.OutputObjCommentToScreen)
        Context.Bindings.DisplayObjectComment(Op);
    if (!PushTop)
        QueueSequenceOp(&Op);
}

void Sequence::Delay(const Activation& Request)
{
    const auto Match = std::find_if(DelayedActivatedOps.begin(), DelayedActivatedOps.end(),
        [&](const auto& Pending) { return Pending.Op == Request.Op && Pending.Input == Request.Input; });
    if (Match == DelayedActivatedOps.end())
        DelayedActivatedOps.push_back(Request);
    else
        *Match = Request;
}

bool Sequence::ExecuteActiveOps(float DeltaTime, std::int32_t MaxSteps, SequenceContext& Context)
{
    for (std::size_t I = 0; I < DelayedActivatedOps.size();)
    {
        auto& Request = DelayedActivatedOps[I];
        Request.RemainingDelay -= DeltaTime;
        if (Request.RemainingDelay <= 0.0f)
        {
            const auto Due = Request;
            ActivateInput(Due, false, Context);
            DelayedActivatedOps.erase(DelayedActivatedOps.begin() + I);
        }
        else
            ++I;
    }

    std::vector<SequenceOp*> Reactivate;
    std::vector<Activation> Immediate;
    constexpr std::int32_t StepLimit = 1000;
    for (std::int32_t Step = 1; !ActiveSequenceOps.empty() && Step < StepLimit &&
        (MaxSteps == 0 || Step <= MaxSteps); ++Step)
    {
        auto* Op = ActiveSequenceOps.back();
        ActiveSequenceOps.pop_back();
        Context.Bindings.PublishLinkedVariableValues(*Op);
        if (!Op->Active)
        {
            Op->Active = true;
            ++Op->ActivateCount;
            Op->Activated(Context);
            Context.Bindings.EventActivated(*Op);
        }

        bool Completed = false;
        if (Op->Active)
        {
            Op->Active = !Op->UpdateOp(DeltaTime, Context);
            Completed = !Op->Active;
            if (Completed)
            {
                Op->Deactivated(Context);
                Context.Bindings.EventDeactivated(*Op);
                Context.Bindings.PopulateLinkedVariableValues(*Op);
            }
            else if (Op->LatentExecution &&
                std::find(Reactivate.begin(), Reactivate.end(), Op) == Reactivate.end())
                Reactivate.push_back(Op);

            if (Completed || Op->LatentExecution)
                for (const auto& Output : Op->OutputLinks)
                    if (Output.HasImpulse)
                        for (const auto& Link : Output.Links)
                        {
                            if (!Link.LinkedOp)
                                continue;
                            const float Seconds = Link.LinkedOp->InputLinks[Link.InputLinkIdx].ActivateDelay + Output.ActivateDelay;
                            const Activation Request{Op, Link.LinkedOp, Link.InputLinkIdx, Seconds};
                            if (Seconds <= 0.0f)
                                Immediate.push_back(Request);
                            else
                                Delay(Request);
                        }
        }

        for (auto& Input : Op->InputLinks)
            Input.HasImpulse = false;
        for (auto& Output : Op->OutputLinks)
            Output.HasImpulse = false;
        while (!Immediate.empty())
        {
            const auto Request = Immediate.back();
            Immediate.pop_back();
            ActivateInput(Request, true, Context);
        }
        if (Completed)
            Op->PostDeactivated(Context);
    }
    for (auto I = Reactivate.rbegin(); I != Reactivate.rend(); ++I)
        if ((*I)->Active)
            QueueSequenceOp(*I, true);
    return ActiveSequenceOps.empty();
}
}
