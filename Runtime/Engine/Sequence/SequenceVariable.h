#pragma once

#include "Sequence.h"

namespace UE3::Core { class UObject; }

namespace UE3::Engine
{
class SequenceVariable : public SequenceObject
{
public:
    static inline constexpr SequenceClass Class{&SequenceObject::Class};
    explicit SequenceVariable(const SequenceClass& InClass = Class) : SequenceObject(InClass) {}
};

class SeqVarObject : public SequenceVariable
{
public:
    static inline constexpr SequenceClass Class{&SequenceVariable::Class};
    explicit SeqVarObject(const SequenceClass& InClass = Class) : SequenceVariable(InClass) {}

    virtual Core::UObject* GetObjectValue() { return ObjValue; }

    Core::UObject* ObjValue = nullptr;
};

class SeqVarObjectList : public SeqVarObject
{
public:
    static inline constexpr SequenceClass Class{&SeqVarObject::Class};
    explicit SeqVarObjectList(const SequenceClass& InClass = Class) : SeqVarObject(InClass) {}

    Core::UObject* GetObjectValue() override { return ObjList.empty() ? nullptr : ObjList.front(); }

    std::vector<Core::UObject*> ObjList;
};
}
