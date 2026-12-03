#pragma once

#include <vector>

namespace UE3::Engine
{
class SeqActInterp;
class InterpTrack;
class SkeletalMeshActorAnimation;
struct MatineeAnimSets;

class InterpTrackInst
{
public:
    virtual ~InterpTrackInst() = default;
    virtual void RestoreActorState(const InterpTrack&) = 0;
};

class InterpTrack
{
public:
    virtual ~InterpTrack() = default;
    virtual bool IsFaceFx() const { return false; }
    virtual void UpdateTrack(float Position, InterpTrackInst& Instance, SeqActInterp& Action, bool Jump) const = 0;
    virtual void PreviewUpdateTrack(float Position, InterpTrackInst& Instance, SeqActInterp& Action) const = 0;

    bool Disabled = false;
    bool NeedsAnimControl = false;
};

class InterpGroupInst
{
public:
    virtual ~InterpGroupInst() = default;
    void UpdateGroup(SeqActInterp& Action, float Position, bool Preview, bool Jump);
    virtual void ResetMovementInitialTransforms() = 0;
    virtual void Terminate(bool DeleteInstances) = 0;
    void BeginDirectAnimation(SkeletalMeshActorAnimation& Actor, const MatineeAnimSets& Sets);
    void FinishDirectAnimation();

    struct TrackBinding
    {
        InterpTrack* Track;
        InterpTrackInst* Instance;
    };
    std::vector<TrackBinding> Tracks;

protected:
    virtual void UpdateAnimWeights(SeqActInterp& Action, float Position, bool Preview, bool Jump) = 0;
    virtual void UpdateAttachedActors() = 0;

private:
    SkeletalMeshActorAnimation* DirectAnimation = nullptr;
};
}
