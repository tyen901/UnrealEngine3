#pragma once

#include "SequenceOutputLink.h"

namespace UE3::Core { class ScriptWarningSink; }

namespace UE3::Engine
{
class Sequence;
class SequenceOp;
class SequenceEvent;
class LatentSequenceAction;

class SequenceBindings
{
public:
    virtual ~SequenceBindings() = default;
    virtual void PublishLinkedVariableValues(SequenceOp&) = 0;
    virtual void PopulateLinkedVariableValues(SequenceOp&) = 0;
    virtual void EventActivated(SequenceOp&) = 0;
    virtual void EventDeactivated(SequenceOp&) = 0;
    virtual void DisplayObjectComment(SequenceOp&) = 0;
};

struct SequenceContext
{
    SequenceBindings& Bindings;
    Core::ScriptWarningSink& Warnings;
    bool IsEditor;
    bool OnScreenKismetWarnings;
};

struct SequenceClass
{
    const SequenceClass* Super;
};

class SequenceObject
{
public:
    static inline constexpr SequenceClass Class{nullptr};
    explicit SequenceObject(const SequenceClass& InClass = Class) : ObjectClass(InClass) {}
    virtual ~SequenceObject() = default;

    bool IsA(const SequenceClass* DesiredClass) const noexcept;
    Sequence* ParentSequence = nullptr;

private:
    const SequenceClass& ObjectClass;
};

class SequenceOp : public SequenceObject
{
public:
    static inline constexpr SequenceClass Class{&SequenceObject::Class};
    explicit SequenceOp(const SequenceClass& InClass = Class) : SequenceObject(InClass) {}
    virtual void Activated(SequenceContext&) {}
    virtual bool UpdateOp(float, SequenceContext&) { return true; }
    virtual void Deactivated(SequenceContext&);
    virtual void PostDeactivated(SequenceContext&) {}
    virtual void Reset() {}
    virtual void OnReceivedImpulse(SequenceOp* Activator, std::int32_t Input);

    std::vector<SequenceInputLink> InputLinks{1};
    std::vector<SequenceOutputLink> OutputLinks{1};
    std::int32_t PlayerIndex = -1;
    std::uint32_t ActivateCount = 0;
    bool Active = false;
    bool LatentExecution = false;
    bool AutoActivateOutputLinks = true;
    bool OutputObjCommentToScreen = false;
};

class LatentSequenceActor
{
public:
    virtual ~LatentSequenceActor() = default;
    virtual bool IsPendingKill() const = 0;
    virtual bool HasLatentAction(const LatentSequenceAction&) const = 0;
};

class LatentSequenceAction : public SequenceOp
{
public:
    static inline constexpr SequenceClass Class{&SequenceOp::Class};
    explicit LatentSequenceAction(const SequenceClass& InClass = Class);
    bool UpdateOp(float DeltaTime, SequenceContext& Context) override;
    void Deactivated(SequenceContext& Context) override;
    virtual bool Update(float, bool, Core::ScriptWarningSink&) { return false; }

    std::vector<LatentSequenceActor*> LatentActors;
    bool Aborted = false;
};

class Sequence : public SequenceOp
{
public:
    static inline constexpr SequenceClass Class{&SequenceOp::Class};
    explicit Sequence(const SequenceClass& InClass = Class) : SequenceOp(InClass) {}

    bool UpdateOp(float DeltaTime, SequenceContext& Context) override;
    void Reset() override;
    bool IsEnabled() const;
    bool Enabled = true;
    std::vector<SequenceObject*> SequenceObjects;
    std::vector<SequenceEvent*> UnregisteredEvents;
    std::vector<Sequence*> NestedSequences;

    void FindSeqObjectsByClass(const SequenceClass* DesiredClass,
        std::vector<SequenceObject*>& OutputObjects, bool Recursive, bool IsGame) const;
    bool QueueSequenceOp(SequenceOp* Op, bool PushTop = false);
    void RemoveActiveSequenceOp(SequenceOp* Op);
    bool ExecuteActiveOps(float DeltaTime, std::int32_t MaxSteps, SequenceContext& Context);

private:
    struct Activation
    {
        SequenceOp* Activator;
        SequenceOp* Op;
        std::int32_t Input;
        float RemainingDelay;
    };

    void ActivateInput(const Activation& Request, bool PushTop, SequenceContext& Context);
    void Delay(const Activation& Request);
    std::vector<SequenceOp*> ActiveSequenceOps;
    std::vector<Activation> DelayedActivatedOps;
};
}
