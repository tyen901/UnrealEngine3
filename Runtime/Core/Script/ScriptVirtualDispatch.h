#pragma once

#include "ScriptCall.h"
#include "ScriptFunctionScope.h"
#include "ScriptStateFrame.h"

#include <array>
#include <compare>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace UE3::Core
{
class ScriptFunctionScopes
{
public:
    virtual ~ScriptFunctionScopes() = default;
    virtual const ScriptFunctionScope& ClassOf(const UObject& Object) const = 0;
};

class ScriptFunctionLibrary
{
public:
    explicit ScriptFunctionLibrary(NamePool& Names) : Names(Names) {}

    void Bind(ScriptScopeKey Scope, std::u16string_view Spelling, std::int32_t Number, const ScriptCallable* Body,
        bool DeclaredOnly = false)
    {
        auto& Slots = Functions[Scope];
        const auto Name = Names.Make(Spelling, Number, FindName::Add, false);
        for (const auto& Slot : Slots)
            if (Slot.Name == Name)
                throw std::runtime_error("Duplicate linked retail function name");
        Slots.push_back({Name, Body, DeclaredOnly});
    }

    std::span<const ScriptFunctionSlot> LocalFunctions(ScriptScopeKey Scope) const
    {
        const auto It = Functions.find(Scope);
        return It == Functions.end() ? std::span<const ScriptFunctionSlot>{} : It->second;
    }

    void BindCallName(ScriptFunctionNameIndex Id, std::u16string_view Spelling, std::int32_t Number)
    {
        if (Id.Index >= LinkedCallNames.size())
            LinkedCallNames.resize(std::size_t(Id.Index) + 1);
        auto& Target = LinkedCallNames[Id.Index];
        if (Target)
            throw std::runtime_error("Duplicate virtual script call name index");
        Target = Names.Make(Spelling, Number, FindName::Add, false);
    }

    FName CallName(ScriptFunctionNameIndex Id) const
    {
        const auto Name = LinkedCallNames.at(Id.Index);
        if (!Name)
            throw std::runtime_error("Retail script name operand is not linked");
        return *Name;
    }

private:
    NamePool& Names;
    std::vector<std::optional<FName>> LinkedCallNames;
    std::map<ScriptScopeKey, std::vector<ScriptFunctionSlot>> Functions;
};

class ScriptFunctionContext
{
public:
    ScriptFunctionContext(const ScriptFunctionLibrary& Library, const ScriptFunctionScopes& Scopes)
        : Library(Library), Scopes(Scopes) {}

    FName CallName(ScriptFunctionNameIndex Id) const { return Library.CallName(Id); }

    const ScriptFunctionSlot& FindVirtualFunction(const UObject& Object, FName Name) const
    {
        if (const auto* Frame = Object.GetStateFrame())
            if (const auto* State = Frame->ActiveState())
                if (const auto* Slot = Find(&State->Functions, Name))
                    return *Slot;
        if (const auto* Slot = Find(&Scopes.ClassOf(Object), Name))
            return *Slot;
        throw std::runtime_error("Retail virtual function is absent from state and class scopes");
    }

private:
    static const ScriptFunctionSlot* Find(const ScriptFunctionScope* Scope, FName Name)
    {
        for (; Scope; Scope = Scope->Super)
            for (const auto& Slot : Scope->Functions)
                if (Slot.Name == Name)
                    return &Slot;
        return nullptr;
    }

    const ScriptFunctionLibrary& Library;
    const ScriptFunctionScopes& Scopes;
};

template<class Result, class... Args>
struct ScriptCallSignature
{
    static inline const char Identity = 0;

    template<auto Body, std::size_t... N>
    static std::optional<ScriptScalarValue> Invoke(const ScriptReceiver& Receiver,
        std::span<const ScriptScalarValue> Values, std::index_sequence<N...>)
    {
        if constexpr (std::is_void_v<Result>)
        {
            CallFinalFunction(Body, Receiver, std::get<Args>(Values[N])...);
            return {};
        }
        else
            return ScriptScalarValue{CallFinalFunction(Body, Receiver, std::get<Args>(Values[N])...)};
    }

    template<auto Body>
    static constexpr ScriptCallable Binding{
        &Identity,
        [](const ScriptReceiver& Receiver, std::span<const ScriptScalarValue> Values) {
            return Invoke<Body>(Receiver, Values, std::index_sequence_for<Args...>{});
        }};
};

template<class Result, class... Args>
class ScriptVirtualCall
{
public:
    ScriptVirtualCall(const ScriptReceiver& Receiver, FName Name)
        : Receiver(Receiver), Invoke(Resolve(Receiver, Name)) {}

    ScriptVirtualCall(const ScriptReceiver& Receiver, ScriptFunctionNameIndex Name)
        : ScriptVirtualCall(Receiver, Receiver.Functions().CallName(Name)) {}

    Result operator()(Args... ArgsIn) const
    {
        const std::array<ScriptScalarValue, sizeof...(Args)> Values{ArgsIn...};
        const auto Value = Invoke(Receiver, Values);
        if constexpr (!std::is_void_v<Result>)
            return std::get<Result>(*Value);
    }

private:
    static ScriptCallable::InvokeFunction Resolve(const ScriptReceiver& Receiver,
        FName Name)
    {
        const auto& Slot = Receiver.Functions().FindVirtualFunction(Receiver.Self, Name);
        if (!Slot.Body)
            throw std::runtime_error("Retail virtual function has no recovered body");
        if (Slot.Body->Signature != &ScriptCallSignature<Result, Args...>::Identity)
            throw std::runtime_error("Retail virtual function signature does not match its caller");
        return Slot.Body->Invoke;
    }

    const ScriptReceiver& Receiver;
    ScriptCallable::InvokeFunction Invoke;
};
}
