#pragma once

#include "ScriptVirtualDispatch.h"
#include "ScriptWarningSink.h"

namespace UE3::Core
{
inline constexpr std::uint16_t NativeGotoState = 113;

struct ScriptGotoStateResult
{
    ScriptStateResult State;
    bool ExplicitLabelMissing = false;
};

class ScriptGotoStateCall
{
public:
    explicit ScriptGotoStateCall(const ScriptReceiver& InReceiver)
        : Receiver(InReceiver), CurrentState(CurrentName(InReceiver.Self)) {}

    ScriptGotoStateResult Execute(std::optional<FName> Request = std::nullopt, FName Label = {},
        bool ForceEvents = false) const
    {
        auto* Frame = Receiver.Self.GetStateFrame();
        const auto StateName = Request.value_or(CurrentState);
        auto Result = ScriptStateResult::Success;
        if (StateName != CurrentState || ForceEvents)
        {
            if (!Frame)
                return {ScriptStateResult::NotFound};
            Result = Frame->GotoState(StateName, ForceEvents, [&](FName Event, FName Argument)
            {
                const auto& Slot = Receiver.Functions().FindVirtualFunction(Receiver.Self, Event);
                if (!Slot.DeclaredOnly && Frame->IsProbing(Event))
                    ScriptVirtualCall<void, FName>(Receiver, Event)(Argument);
            });
        }
        if (Result != ScriptStateResult::Success)
            return {Result};

        const bool FoundLabel = Frame && Frame->GotoLabel(Label == FName{} ? ScriptBeginLabel : Label);
        return {Result, !FoundLabel && Label != FName{}};
    }

    template<class StateArg, class LabelArg, class ForceArg, class StackArg>
    static void InvokeNative(const ScriptReceiver& Receiver, StateArg ReadState, LabelArg ReadLabel,
        ForceArg ReadForceEvents, StackArg ReadKeepStack)
    {
        const ScriptGotoStateCall Call(Receiver);
        const std::optional<FName> State = ReadState();
        const FName Label = ReadLabel();
        const bool ForceEvents = ReadForceEvents();
        // Both stack policies produce the same transition when the frame has no suspended states.
        [[maybe_unused]] const bool KeepStack = ReadKeepStack();
        Call.Report(Call.Execute(State, Label, ForceEvents), State.value_or(Call.CurrentState), Label);
    }

private:
    void Report(ScriptGotoStateResult Result, FName State, FName Label) const
    {
        auto* Warnings = Receiver.StateWarningSink();
        if (!Warnings)
            return;
        if (Result.ExplicitLabelMissing)
            Warnings->GotoStateWarning(Receiver.Self, {ScriptStateWarningKind::LabelNotFound, State, Label});
        else if (Result.State == ScriptStateResult::NotFound && State != FName{} && State != ScriptAutoState)
            Warnings->GotoStateWarning(Receiver.Self, {ScriptStateWarningKind::StateNotFound, State, Label});
    }

    static FName CurrentName(const UObject& Object)
    {
        const auto* Frame = Object.GetStateFrame();
        return Frame ? Frame->StateName() : FName{};
    }

    const ScriptReceiver& Receiver;
    FName CurrentState{};
};

inline ScriptGotoStateResult ScriptGotoState(const ScriptReceiver& Receiver, std::optional<FName> Request = std::nullopt,
    FName Label = {}, bool ForceEvents = false)
{
    return ScriptGotoStateCall(Receiver).Execute(Request, Label, ForceEvents);
}
}
