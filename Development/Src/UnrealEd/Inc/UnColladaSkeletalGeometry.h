#pragma once

#include "UnColladaStaticGeometry.h"

namespace UnCollada
{
struct FJoint
{
    std::string Name;
    std::string SceneNodeId;
    std::size_t ParentIndex; // The root is its own parent.
    std::array<std::array<float, 3>, 3> LocalAxes;
    std::array<float, 3> LocalTranslation;
};

struct FInfluence
{
    std::size_t PointIndex;
    std::size_t JointIndex;
    float Weight;
};

struct FSkeletalGeometry
{
    FStaticGeometry Mesh;
    std::vector<std::array<float, 3>> Points;
    std::vector<FJoint> Joints;
    std::vector<FInfluence> Influences;
};

}
