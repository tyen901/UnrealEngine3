#pragma once

#include "ScriptScalarLocals.h"

#include <stdexcept>

namespace UE3::Core
{
class ScriptFunctionContext;
class ScriptStateWarningSink;

struct ScriptMember
{
    ScriptMemberKey Identity;
    ScriptPropertyType Type;
    bool Networked;
};

class ScriptReplicationSink
{
public:
    virtual ~ScriptReplicationSink() = default;
    virtual void NetDirty(UObject& Object, const ScriptPropertyBinding& Property) = 0;
};

struct ScriptPropertyAddress
{
    ScriptScalarStorage& Storage;
    const ScriptPropertyBinding& Binding;
    UObject* Owner = nullptr;
    ScriptReplicationSink* Replication = nullptr;

    ScriptScalarValue Read() const { return Storage.Read(Binding); }
    template<class EvaluateValue>
    void Assign(EvaluateValue Evaluate) const
    {
        if (Owner && Binding.Networked)
        {
            if (!Replication)
                throw std::runtime_error("Retail replicated property has no NetDirty owner");
            Replication->NetDirty(*Owner, Binding);
        }
        Storage.Write(Binding, Evaluate());
    }
};

class ScriptReceiver
{
public:
    ScriptReceiver(UObject& Self, ScriptScalarStorage& Properties, ScriptReplicationSink* Replication = nullptr,
        const ScriptFunctionContext* FunctionContext = nullptr, ScriptStateWarningSink* StateWarnings = nullptr)
        : Self(Self), Properties(Properties), Replication(Replication), FunctionContext(FunctionContext),
          StateWarnings(StateWarnings) {}

    UObject& Self;
    ScriptStateWarningSink* StateWarningSink() const noexcept { return StateWarnings; }
    const ScriptFunctionContext& Functions() const
    {
        if (!FunctionContext)
            throw std::runtime_error("Retail script receiver has no linked function scopes");
        return *FunctionContext;
    }


    ScriptPropertyAddress Resolve(std::uint32_t Reference) const
    {
        return {Properties, Properties.Resolve(Reference), &Self, Replication};
    }
    ScriptPropertyAddress Resolve(ScriptMember Member) const
    {
        const ScriptPropertyAddress Address{Properties, Properties.Resolve(Member.Identity), &Self, Replication};
        if (Address.Binding.Type != Member.Type || Address.Binding.Networked != Member.Networked)
            throw std::runtime_error("Retail instance property does not match its declaration");
        return Address;
    }

private:
    ScriptScalarStorage& Properties;
    ScriptReplicationSink* Replication;
    const ScriptFunctionContext* FunctionContext;
    ScriptStateWarningSink* StateWarnings;
};
}
