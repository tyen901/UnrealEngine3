#pragma once

#include "InterpGroup.h"
#include "UnName.h"

namespace UE3::Engine
{
struct MatineeAnimSequence
{
    Core::FName Name{};
    float Length;
    std::int32_t NumFrames;
    bool HasNotifies;
};

using MatineeAnimSet = std::vector<MatineeAnimSequence>;

struct MatineeAnimSets
{
    const MatineeAnimSequence* Find(Core::FName Name) const noexcept;

    std::vector<MatineeAnimSet> Sets;
};

class MatineeAnimNotifyDispatch
{
public:
    virtual ~MatineeAnimNotifyDispatch() = default;
    virtual void IssueNotifies(const MatineeAnimSequence&, float CurrentTime, float Movement, bool Looping) = 0;
};

class MatineeAnimNodeSequence
{
public:
    void SetAnim(Core::FName Name, const MatineeAnimSets& Sets);
    void SetPosition(float Position, bool FireNotifies);

    Core::FName AnimSeqName{};
    const MatineeAnimSequence* AnimSeq = nullptr;
    MatineeAnimNotifyDispatch* NotifyDispatch = nullptr;
    float CurrentTime = 0.0f;
    float PreviousTime = 0.0f;
    float NodeTotalWeight = 0.0f;
    float NotifyWeightThreshold = 0.0f;
    bool Looping = false;
    bool NoNotifies = false;
};

class SkeletalMeshActorAnimation
{
public:
    void BeginAnimControl(const MatineeAnimSets& GroupSets);
    void FinishAnimControl() noexcept;
    void SetAnimPosition(Core::FName SlotName, std::size_t Channel, Core::FName AnimName, float Position,
        bool FireNotifies, bool Looping);

    MatineeAnimNodeSequence Animation;
    MatineeAnimSets AuthoredAnimSets;
    bool Deleted = false;

private:
    const MatineeAnimSets* ActiveAnimSets = &AuthoredAnimSets;
    const MatineeAnimSets* SavedAnimSets = nullptr;
};

struct AnimControlTrackKey
{
    float StartTime = 0.0f;
    Core::FName AnimSeqName{};
    float AnimStartOffset = 0.0f;
    float AnimEndOffset = 0.0f;
    float AnimPlayRate = 0.0f;
    bool Looping = false;
    bool Reverse = false;
};

struct InterpTrackInstAnimControl : InterpTrackInst
{
    InterpTrackInstAnimControl(SkeletalMeshActorAnimation* InActor, const MatineeAnimSets& InSets, float Position)
        : Actor(InActor), GroupSets(InSets), LastUpdatePosition(Position) {}
    void RestoreActorState(const InterpTrack&) override {}

    SkeletalMeshActorAnimation* Actor;
    const MatineeAnimSets& GroupSets;
    std::size_t Channel = 0;
    float LastUpdatePosition;
};

class InterpTrackAnimControl : public InterpTrack
{
public:
    void UpdateTrack(float Position, InterpTrackInst& Instance, SeqActInterp& Action, bool Jump) const override;
    void PreviewUpdateTrack(float, InterpTrackInst&, SeqActInterp&) const override;

    Core::FName SlotName{};
    std::vector<AnimControlTrackKey> AnimSeqs;
};
}
