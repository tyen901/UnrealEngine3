#include "UnColladaGeometryInternal.h"

#include "FCollada.h"
#include "FCDocument/FCDGeometryInstance.h"
#include "FCDocument/FCDGeometryMesh.h"
#include "FCDocument/FCDGeometryPolygons.h"
#include "FCDocument/FCDGeometryPolygonsInput.h"
#include "FCDocument/FCDGeometrySource.h"
#include "FCDocument/FCDMaterial.h"
#include "FCDocument/FCDMaterialInstance.h"
#include "FCDocument/FCDSceneNode.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace UnCollada
{
namespace
{
using FUVInputs = std::array<const FCDGeometryPolygonsInput*, MaxStaticMeshUVs>;

const float* ReadCorner(const FCDGeometryPolygonsInput* Input, std::size_t Index,
    std::size_t Components)
{
    if (!Input || !Input->GetSource() || Index >= Input->GetIndexCount())
    {
        return nullptr;
    }
    const FCDGeometrySource& Source = *Input->GetSource();
    const auto SourceIndex = Input->GetIndices()[Index];
    if (Source.GetStride() < Components || SourceIndex >= Source.GetValueCount())
    {
        return nullptr;
    }
    const float* Data = Source.GetValue(SourceIndex);
    return std::all_of(Data, Data + Components, [](float Value) { return std::isfinite(Value); })
        ? Data : nullptr;
}

std::array<float, 3> ToUnreal(const FMVector3& Vector)
{
    return { Vector.x, -Vector.y, Vector.z };
}

const FCDMaterial* FindMaterial(const FCDGeometryInstance& Instance, const FCDGeometryPolygons& Polygons)
{
    if (Polygons.GetMaterialSemantic().empty())
    {
        return nullptr;
    }
    const auto* Binding = Instance.FindMaterialInstance(Polygons.GetMaterialSemantic().c_str());
    return Binding ? Binding->GetMaterial() : nullptr;
}

bool ReadUVInputs(const FCDGeometryPolygons& Polygons, bool RetailStatic, FUVInputs& Inputs,
    std::size_t& Count, std::string& Error)
{
    for (std::size_t Index = 0; Index < Polygons.GetInputCount(); ++Index)
    {
        const auto* Input = Polygons.GetInput(Index);
        const auto* Source = Input->GetSource();
        if (!Source || Source->GetType() != FUDaeGeometryInput::TEXCOORD)
        {
            continue;
        }
        if (RetailStatic)
        {
            if (Source->GetStride() >= 2 && Count < Inputs.size())
            {
                Inputs[Count++] = Input;
            }
            continue;
        }

        const auto Channel = static_cast<std::size_t>(std::max<int>(0, Input->GetSet()));
        if (Channel >= Inputs.size() || Inputs[Channel])
        {
            Error = "COLLADA polygon group has unsupported or ambiguous UV sets";
            return false;
        }
        Inputs[Channel] = Input;
        Count = std::max(Count, Channel + 1);
    }
    return true;
}

bool ReadVertex(FVertex& Vertex, std::size_t Index, const FCDGeometryPolygonsInput* Positions,
    const FCDGeometryPolygonsInput* Normals, const FCDGeometryPolygonsInput* Colors,
    const FUVInputs& Inputs, std::size_t UVCount, const FMMatrix44& World, const FMMatrix44& NormalMatrix,
    std::string& Error)
{
    Vertex = {};
    const float* Position = ReadCorner(Positions, Index, 3);
    if (!Position)
    {
        Error = "COLLADA position index is out of range";
        return false;
    }
    Vertex.PositionIndex = Positions->GetIndices()[Index];
    Vertex.Position = ToUnreal(World.TransformCoordinate(FMVector3(Position[0], Position[1], Position[2])));
    if (Normals)
    {
        const float* Normal = ReadCorner(Normals, Index, 3);
        if (!Normal)
        {
            Error = "COLLADA normal index is out of range";
            return false;
        }
        FMVector3 Direction = NormalMatrix.TransformVector(FMVector3(Normal[0], Normal[1], Normal[2]));
        Direction.NormalizeIt();
        Vertex.Normal = ToUnreal(Direction);
    }
    Vertex.Color = { 1.0f, 1.0f, 1.0f, 1.0f };
    if (Colors)
    {
        const auto* Source = Colors->GetSource();
        const auto Components = Source ? std::min<std::size_t>(4, Source->GetStride()) : 0;
        const float* Color = Components >= 3 ? ReadCorner(Colors, Index, Components) : nullptr;
        if (!Color)
        {
            Error = "COLLADA color index is out of range";
            return false;
        }
        std::copy_n(Color, Components, Vertex.Color.begin());
    }
    for (std::size_t Channel = 0; Channel < UVCount; ++Channel)
    {
        if (!Inputs[Channel])
        {
            continue;
        }
        const float* Value = ReadCorner(Inputs[Channel], Index, 2);
        if (!Value)
        {
            Error = "COLLADA texture coordinate index is out of range";
            return false;
        }
        Vertex.UVs[Channel] = { Value[0], 1.0f - Value[1] };
    }
    return true;
}
}

namespace GeometryPrivate
{
bool AppendMesh(const FCDSceneNode& Node, const FMMatrix44& World,
    const FCDGeometryInstance& Instance, FCDGeometryMesh& Mesh, FStaticGeometry& Output,
    std::string& Error, const FCDGeometrySource* SkinPositions,
    const std::vector<std::uint32_t>* RetailSmoothing)
{
    const float Determinant = World.Determinant();
    if (!std::isfinite(Determinant) || Determinant == 0.0f)
    {
        Error = "COLLADA geometry has a singular scene transform";
        return false;
    }

    Output.NodeId = Node.GetDaeId().c_str();
    const FMMatrix44 NormalMatrix = World.Inverted().Transposed();
    // The retail static loader writes authored fan order; the skeletal adapter translates handedness.
    const bool ReverseWinding = !RetailSmoothing && Determinant > 0.0f;
    std::size_t FaceIndex = 0;
    std::vector<FVertex> FaceVertices;
    for (std::size_t Group = 0; Group < Mesh.GetPolygonsCount(); ++Group)
    {
        const auto& Polygons = *Mesh.GetPolygons(Group);
        if (Polygons.GetPrimitiveType() != FCDGeometryPolygons::POLYGONS ||
            Polygons.GetHoleCount() != 0)
        {
            Error = "COLLADA mesh import requires solid polygon faces";
            return false;
        }

        const auto* Positions = Polygons.FindInput(FUDaeGeometryInput::POSITION);
        if (!Positions || (SkinPositions && Positions->GetSource() != SkinPositions))
        {
            Error = "COLLADA polygon group does not use the mesh position source";
            return false;
        }
        const auto* Normals = RetailSmoothing ? nullptr : Polygons.FindInput(FUDaeGeometryInput::NORMAL);
        const auto* Colors = Polygons.FindInput(FUDaeGeometryInput::COLOR);
        FUVInputs UVInputs{};
        std::size_t UVCount = 0;
        if (!ReadUVInputs(Polygons, RetailSmoothing != nullptr, UVInputs, UVCount, Error))
        {
            return false;
        }

        const FCDMaterial* Material = FindMaterial(Instance, Polygons);
        FMaterialReference Reference;
        if (Material)
        {
            Reference.DocumentId = Material->GetDaeId().c_str();
            Reference.ObjectName = Material->GetName().c_str();
        }
        std::size_t Slot = Output.Materials.size();
        if (RetailSmoothing)
        {
            // Native static import allocates a section per polygon group, even for repeated materials.
            Output.Materials.push_back(std::move(Reference));
        }
        else
        {
            const auto Existing = std::find_if(Output.Materials.begin(), Output.Materials.end(),
                [&](const FMaterialReference& Other) { return Other.DocumentId == Reference.DocumentId; });
            if (Existing == Output.Materials.end())
            {
                Output.Materials.push_back(std::move(Reference));
            }
            else
            {
                Slot = static_cast<std::size_t>(Existing - Output.Materials.begin());
            }
        }

        std::size_t CornerCount = 0;
        for (std::size_t Face = 0; Face < Polygons.GetFaceCount(); ++Face)
        {
            const auto Count = Polygons.GetFaceVertexCount(Face);
            if (Count < 3 || Count > std::numeric_limits<std::size_t>::max() - CornerCount)
            {
                Error = "COLLADA contains a malformed polygon";
                return false;
            }
            CornerCount += Count;
        }
        for (std::size_t Input = 0; Input < Polygons.GetInputCount(); ++Input)
        {
            if (Polygons.GetInput(Input)->GetIndexCount() != CornerCount)
            {
                Error = "COLLADA polygon input indices do not match its face counts";
                return false;
            }
        }
        std::size_t Offset = 0;
        for (std::size_t Face = 0; Face < Polygons.GetFaceCount(); ++Face, ++FaceIndex)
        {
            const auto Count = Polygons.GetFaceVertexCount(Face);
            FaceVertices.resize(Count);
            for (std::size_t Corner = 0; Corner < Count; ++Corner)
            {
                if (!ReadVertex(FaceVertices[Corner], Offset + Corner, Positions, Normals, Colors, UVInputs,
                        UVCount, World, NormalMatrix, Error))
                {
                    return false;
                }
            }
            for (std::size_t Corner = 1; Corner + 1 < Count; ++Corner)
            {
                FTriangle& Triangle = Output.Triangles.emplace_back();
                Triangle.MaterialSlot = Slot;
                Triangle.UVCount = UVCount;
                Triangle.SmoothingMask = RetailSmoothing ? (*RetailSmoothing)[FaceIndex] : 0;
                Triangle.HasNormals = Normals != nullptr;
                Triangle.HasVertexColors = Colors != nullptr;
                Triangle.Vertices[0] = FaceVertices[0];
                Triangle.Vertices[1] = FaceVertices[ReverseWinding ? Corner + 1 : Corner];
                Triangle.Vertices[2] = FaceVertices[ReverseWinding ? Corner : Corner + 1];
            }
            Offset += Count;
        }
    }
    return true;
}

}
}
