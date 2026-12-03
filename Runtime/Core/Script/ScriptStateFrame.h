#pragma once

#include "ScriptFunctionScope.h"
#include <Core/Object/UnObj.h>

#include <limits>
#include <utility>
#include <vector>

namespace UE3::Core
{
constexpr FName ScriptAutoState{690, 0};
constexpr FName ScriptBeginLabel{100, 0};
constexpr FName ScriptBeginStateEvent{316, 0};
constexpr FName ScriptEndStateEvent{317, 0};
constexpr std::uint32_t ScriptAutoStateFlag = 0x02;

struct ScriptStateLabel
{
    FName Name{};
    std::uint32_t Offset;
};

struct ScriptStateNode
{
    FName Name{};
    ScriptFunctionScope Functions;
    std::uint64_t ProbeMask;
    std::uint64_t IgnoreMask;
    std::uint32_t Flags;
    std::vector<ScriptStateLabel> Labels;
    const ScriptStateNode* Super = nullptr;
};

struct ScriptStateClass
{
    ScriptStateNode Global;
    const ScriptStateClass* Super = nullptr;
    std::vector<const ScriptStateNode*> States;
};

enum class ScriptStateResult { NotFound, Success, Preempted };

struct ScriptStateCode
{
    const ScriptStateNode* Node;
    std::uint32_t Offset;
};

class ScriptStateFrame
{
public:
    explicit ScriptStateFrame(const ScriptStateClass& Class)
        : Class(Class), State(&Class.Global) {}
    ScriptStateFrame(const ScriptStateFrame&) = delete;
    ScriptStateFrame& operator=(const ScriptStateFrame&) = delete;

    FName StateName() const noexcept { return State == &Class.Global ? FName{} : State->Name; }
    const ScriptStateNode* ActiveState() const noexcept { return State == &Class.Global ? nullptr : State; }
    std::optional<ScriptStateCode> Code() const noexcept { return Continuation; }
    std::uint64_t Probes() const noexcept { return ProbeMask; }

    template<class Emit>
    ScriptStateResult GotoState(FName Requested, bool ForceEvents, const Emit& Notify)
    {
        const auto Previous = StateName();
        auto* Next = Resolve(Requested);
        if (!Next)
        {
            Requested = {};
            Next = &Class.Global;
        }
        else
            Requested = Next->Name;

        if ((ForceEvents || (Previous != FName{} && Requested != Previous)) &&
            IsProbing(ScriptEndStateEvent) && !InEndState)
        {
            StateChanged = false;
            InEndState = true;
            try { Notify(ScriptEndStateEvent, Requested); }
            catch (...) { InEndState = false; throw; }
            InEndState = false;
            if (StateChanged)
                return ScriptStateResult::Preempted;
        }

        State = Next;
        Continuation.reset();
        LatentAction = 0;
        ProbeMask = (Next->ProbeMask | Class.Global.ProbeMask) & Next->IgnoreMask;
        if (ForceEvents || (Requested != FName{} && Requested != Previous && IsProbing(ScriptBeginStateEvent)))
        {
            StateChanged = false;
            Notify(ScriptBeginStateEvent, Previous);
            if (StateChanged)
                return ScriptStateResult::Preempted;
        }
        if (Requested == FName{})
            return ScriptStateResult::NotFound;
        StateChanged = true;
        return ScriptStateResult::Success;
    }

    bool GotoLabel(FName Name)
    {
        LatentAction = 0;
        if (Name != FName{})
            for (auto* Node = State; Node; Node = Node->Super)
                for (const auto& Label : Node->Labels)
                    if (Label.Name == Name)
                    {
                        Continuation = ScriptStateCode{Node, Label.Offset};
                        return true;
                    }
        Continuation.reset();
        return false;
    }

    bool IsProbing(FName Event) const noexcept
    {
        constexpr std::int32_t FirstProbe = 300;
        constexpr std::int32_t PastLastProbe = FirstProbe + 64;
        return Event.Index < FirstProbe || Event.Index >= PastLastProbe ||
            (ProbeMask & (std::uint64_t{1} << (Event.Index - FirstProbe))) != 0;
    }

private:
    const ScriptStateNode* Resolve(FName Requested) const noexcept
    {
        if (Requested == FName{})
            return nullptr;
        const bool Auto = Requested == ScriptAutoState;
        if (Auto && (Class.Global.Flags & ScriptAutoStateFlag))
            return nullptr;
        for (auto* Owner = &Class; Owner; Owner = Owner->Super)
            for (auto* Candidate : Owner->States)
                if (Auto ? (Candidate->Flags & ScriptAutoStateFlag) != 0 : Candidate->Name == Requested)
                    return Candidate;
        return nullptr;
    }

    const ScriptStateClass& Class;
    const ScriptStateNode* State;
    std::optional<ScriptStateCode> Continuation;
    std::uint64_t ProbeMask = std::numeric_limits<std::uint64_t>::max();
    std::uint32_t LatentAction = 0;
    bool InEndState = false;
    bool StateChanged = false;
};
}
