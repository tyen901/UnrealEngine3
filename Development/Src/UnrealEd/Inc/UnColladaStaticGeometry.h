#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace UnCollada
{
constexpr std::size_t MaxStaticMeshUVs = 8;

struct FVertex
{
    std::array<float, 3> Position;
    std::size_t PositionIndex;
    std::array<float, 3> Normal;
    std::array<float, 4> Color;
    std::array<std::array<float, 2>, MaxStaticMeshUVs> UVs;
};

struct FTriangle
{
    std::array<FVertex, 3> Vertices;
    std::size_t MaterialSlot;
    std::size_t UVCount;
    std::uint32_t SmoothingMask;
    bool HasNormals;
    bool HasVertexColors;
};

struct FMaterialReference
{
    std::string DocumentId;
    std::wstring ObjectName;
};

struct FStaticGeometry
{
    std::string NodeId;
    std::wstring EntityName;
    std::vector<FMaterialReference> Materials;
    std::vector<FTriangle> Triangles;
};

}
