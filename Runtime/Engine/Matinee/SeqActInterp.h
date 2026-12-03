#pragma once

#include "InterpGroup.h"
#include "Sequence.h"
#include "UnName.h"

namespace UE3::Engine
{
class SeqActInterp;

struct InterpData
{
    float InterpLength = 5.0f;
    float PathBuildTime = 0.0f;
};

enum class MatineeNetMode : std::uint8_t
{
    Standalone = 0,
    DedicatedServer = 1,
    ListenServer = 2,
    Client = 3
};

class InterpBoundActor : public LatentSequenceActor
{
public:
    virtual ~InterpBoundActor() = default;
    virtual float LastRenderTime() const = 0;
    virtual float WorldTimeSeconds() const = 0;
    virtual bool IsDeleted() const = 0;
    virtual bool IsInterpolating() const = 0;
    virtual std::size_t AddLatentAction(SeqActInterp&) = 0;
    virtual void RemoveLatentAction(std::size_t Slot) = 0;
    virtual void RemoveLatentAction(SeqActInterp&) = 0;
    virtual void PhysInterpolating(float DeltaSeconds) = 0;
    virtual void ForceNetRelevant(float Duration) = 0;
    virtual void InterpolationStarted(SeqActInterp&) = 0;
    virtual void InterpolationChanged(SeqActInterp&) = 0;
    virtual void InterpolationFinished(SeqActInterp&) = 0;
};

class MatineeReplication
{
public:
    virtual ~MatineeReplication() = default;
    virtual bool IsDeleted() const = 0;
    virtual void Update() = 0;
    virtual void PublishLoopedPosition() = 0;
    virtual void SetPosition(float Position) = 0;
};

class MatineeWorld
{
public:
    virtual ~MatineeWorld() = default;
    virtual MatineeNetMode NetMode() const = 0;
    virtual bool IsEditor() const = 0;
    virtual void InitInterp(SeqActInterp&) = 0;
    virtual std::vector<InterpBoundActor*> GetObjectVarActors(SeqActInterp&) = 0;
    virtual MatineeReplication* SpawnReplicatedActor(SeqActInterp&) = 0;
    virtual void AutoAdjustLinkedCover(SeqActInterp&) = 0;
};

struct SeqActInterpSettings
{
    float PlayRate = 1.0f;
    float Position = 0.0f;
    float ForceStartPosition = 0.0f;
    bool IsPlaying = false;
    bool Paused = false;
    bool Looping = false;
    bool RewindOnPlay = false;
    bool NoResetOnRewind = false;
    bool RewindIfAlreadyPlaying = false;
    bool ReversePlayback = false;
    bool InterpForPathBuilding = false;
    bool ForceStartPos = false;
    bool ClientSideOnly = false;
    bool SkipUpdateIfNotVisible = false;
};

class SeqActInterp : public LatentSequenceAction, public SeqActInterpSettings
{
public:
    static inline constexpr SequenceClass Class{&LatentSequenceAction::Class};
    SeqActInterp(MatineeWorld& InWorld, const Core::NamePool& InNames, const Core::NameText& InNameText);

    void Activated(SequenceContext&) override;
    bool UpdateOp(float DeltaTime, SequenceContext&) override;
    void Deactivated(SequenceContext&) override;
    void Reset() override;
    void SetPosition(float NewPosition, bool Jump = false);
    void Stop() noexcept;
    void StepInterp(float DeltaSeconds, bool Preview);
    void ActivateNamedOutput(Core::FName EventName);

    InterpData* Data = nullptr;
    std::vector<InterpGroupInst*> GroupInst;
    MatineeReplication* ReplicatedActor = nullptr;
    bool HasReplicatedActorClass = true;

private:
    void Play();
    void Reverse() noexcept;
    void Pause() noexcept;
    void ChangeDirection() noexcept;
    void UpdateInterp(float NewPosition, bool Preview, bool Jump);
    void ResetMovementInitialTransforms();
    void NotifyActorsOfChange();
    void TermInterp();


    MatineeWorld& World;
    const Core::NamePool& Names;
    const Core::NameText& NameText;
};
}
