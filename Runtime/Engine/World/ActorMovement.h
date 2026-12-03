#pragma once

#include "Rotator.h"
#include "UnName.h"
#include "Vector.h"

#include <cstdint>
#include <vector>

namespace UE3::Engine
{
class ActorMoveRequests;
class UPrimitiveComponent;
class SkeletalMeshComponent;

enum class ActorPhysics : std::uint8_t
{
    None, Walking, Falling, Swimming, Flying, Rotating, Projectile, Interpolating,
    Spider, Ladder, RigidBody, SoftBody, WallRunning, WallClimbing, Unused
};

class ActorMovement
{
public:
    ActorMovement(ActorMoveRequests& World, Core::Vector Location = {}, Core::Rotator Rotation = {}) noexcept;
    virtual ~ActorMovement() = default;

    Core::Vector Location() const noexcept { return Position; }
    Core::Rotator Rotation() const noexcept { return Facing; }
    bool SetLocation(Core::Vector Location);
    bool SetRotation(Core::Rotator Rotation);

    virtual bool IsBrush() const noexcept { return false; }
    virtual bool IsVolume() const noexcept { return false; }
    void UpdateRelativeRotation();
    bool IsEncroacher() const noexcept;
    bool IsBasedOn(const ActorMovement* Other) const noexcept;

    bool ComponentOutsideWorld = false;
    bool ProjectileTarget = false;
    bool ExcludedFromFlaggedTraces = false;
    ActorMovement* Owner = nullptr;

    bool DeleteMe = false;
    bool AlwaysEncroachCheck = false;
    bool PushedByEncroachers = true;
    bool NoEncroachCheck = false;
    bool WorldGeometry = false;
    bool HardAttach = false;
    bool IgnoreBaseRotation = false;
    bool BlockActors = false;
    bool Static = false;
    bool Movable = true;
    bool CollideWhenPlacing = false;
    bool CollideActors = false;
    bool CollideWorld = false;
    bool CollideComplex = false;
    bool JustTeleported = true;
    ActorPhysics Physics = ActorPhysics::None;
    ActorMovement* Base = nullptr;
    SkeletalMeshComponent* BaseSkelComponent = nullptr;
    Core::FName BaseBoneName{};
    UPrimitiveComponent* CollisionComponent = nullptr;
    Core::Vector RelativeLocation{};
    Core::Rotator RelativeRotation{};
    std::vector<UPrimitiveComponent*> Components;
    std::vector<ActorMovement*> Attached;
    std::vector<ActorMovement*> Touching;

private:
    friend class ActorMoveRequests;

    ActorMoveRequests& World;
    Core::Vector Position;
    Core::Rotator Facing;
};

class PawnMovement : public ActorMovement
{
public:
    PawnMovement(ActorMoveRequests& World, Core::Vector Location = {}, Core::Rotator Rotation = {}) noexcept;

    ActorMovement* Controller() const noexcept { return ControllingActor; }
    void SetController(ActorMovement* Actor) noexcept { ControllingActor = Actor; }

private:
    ActorMovement* ControllingActor = nullptr;
};
}
