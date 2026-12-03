#pragma once

#include "Vector.h"

#include <cstdint>

namespace UE3::Engine
{
class ActorMovement;
class ULevel;
class MaterialInterface;
class PhysicalMaterial;
class UPrimitiveComponent;

struct CollisionHit
{
    ActorMovement* Actor = nullptr;
    Core::Vector Location{};
    Core::Vector Normal{};
    float Time = 1.0f;
    std::int32_t Item = -1;
    MaterialInterface* Material = nullptr;
    PhysicalMaterial* PhysMaterial = nullptr;
    UPrimitiveComponent* Component = nullptr;
    ULevel* HitLevel = nullptr;
    std::int32_t LevelIndex = -1;
    bool StartPenetrating = false;
};
}
