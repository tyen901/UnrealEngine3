#include "UnColladaGeometryInternal.h"

#include "FCollada.h"
#include "FCDocument/FCDGeometryMesh.h"
#include "FCDocument/FCDGeometryPolygons.h"
#include "FCDocument/FCDGeometryPolygonsInput.h"
#include "FCDocument/FCDGeometrySource.h"

#include <algorithm>
#include <limits>
#include <numeric>

namespace UnCollada::GeometryPrivate
{
namespace
{
using FIndexList = std::vector<std::size_t>;
constexpr std::size_t NoIndex = std::numeric_limits<std::size_t>::max();

struct FFace
{
    FIndexList Positions;
    FIndexList Normals;
    FIndexList Groups;
};

struct FSmoothingGroup
{
    FIndexList Compatible;
    FIndexList Separated;
};

bool Contains(const FIndexList& List, std::size_t Value)
{
    return std::find(List.begin(), List.end(), Value) != List.end();
}

void AddUnique(FIndexList& List, std::size_t Value)
{
    if (!Contains(List, Value))
    {
        List.push_back(Value);
    }
}

void SetRelation(std::vector<FSmoothingGroup>& Groups, std::size_t A, std::size_t B, bool Smooth)
{
    if (A == B)
    {
        return;
    }
    if (B < A)
    {
        std::swap(A, B);
    }
    FSmoothingGroup& Group = Groups[A];
    if (Smooth)
    {
        if (!Contains(Group.Separated, B))
        {
            AddUnique(Group.Compatible, B);
        }
    }
    else
    {
        Group.Compatible.erase(std::remove(Group.Compatible.begin(), Group.Compatible.end(), B),
            Group.Compatible.end());
        AddUnique(Group.Separated, B);
    }
}

void MergeGroups(std::vector<FSmoothingGroup>& Groups, FIndexList& Representatives,
    std::size_t Into, std::size_t From)
{
    Representatives[From] = Into;
    for (std::size_t Neighbor : Groups[From].Compatible)
    {
        SetRelation(Groups, Into, Neighbor, true);
    }
    for (std::size_t Neighbor : Groups[From].Separated)
    {
        SetRelation(Groups, Into, Neighbor, false);
    }
}

std::size_t FirstAdjacentFace(const std::vector<FIndexList>& FacesAtPosition, std::size_t Face,
    std::size_t A, std::size_t B)
{
    for (std::size_t Neighbor : FacesAtPosition[A])
    {
        if (Neighbor != Face && Contains(FacesAtPosition[B], Neighbor))
        {
            return Neighbor;
        }
    }
    return NoIndex;
}

bool SharesNormal(const FFace& Neighbor, std::size_t Position, std::size_t Normal)
{
    for (std::size_t Corner = 0; Corner < Neighbor.Positions.size(); ++Corner)
    {
        if (Neighbor.Positions[Corner] == Position && Neighbor.Normals[Corner] == Normal)
        {
            return true;
        }
    }
    return false;
}
}

bool ReadRetailStaticSmoothing(const FCDGeometryMesh& Mesh, std::vector<std::uint32_t>& Masks,
    std::string& Error)
{
    const auto* PositionSource = Mesh.GetPositionSource();
    if (!PositionSource)
    {
        Error = "COLLADA mesh has no position source";
        return false;
    }

    std::vector<FIndexList> FacesAtPosition(PositionSource->GetValueCount());
    std::vector<FFace> Faces;
    for (std::size_t Section = 0; Section < Mesh.GetPolygonsCount(); ++Section)
    {
        const auto& Polygons = *Mesh.GetPolygons(Section);
        if (Polygons.GetPrimitiveType() != FCDGeometryPolygons::POLYGONS || Polygons.GetHoleCount() != 0)
        {
            Error = "COLLADA mesh import requires solid polygon faces";
            return false;
        }
        const auto* Positions = Polygons.FindInput(FUDaeGeometryInput::POSITION);
        const auto* Normals = Polygons.FindInput(FUDaeGeometryInput::NORMAL);
        if (!Positions || Positions->GetSource() != PositionSource || (Normals && !Normals->GetSource()))
        {
            Error = "COLLADA polygon group has invalid position or normal input";
            return false;
        }
        std::size_t Offset = 0;
        for (std::size_t Face = 0; Face < Polygons.GetFaceCount(); ++Face)
        {
            const std::size_t FaceIndex = Faces.size();
            FFace& Entry = Faces.emplace_back();
            const std::size_t Count = Polygons.GetFaceVertexCount(Face);
            if (Count < 3 || Offset > Positions->GetIndexCount() || Count > Positions->GetIndexCount() - Offset ||
                (Normals && (Offset > Normals->GetIndexCount() || Count > Normals->GetIndexCount() - Offset)))
            {
                Error = "COLLADA face counts do not match the position or normal streams";
                return false;
            }

            if (Normals)
            {
                Entry.Positions.reserve(Count);
                Entry.Normals.reserve(Count);
                for (std::size_t Index = Offset; Index != Offset + Count; ++Index)
                {
                    const std::size_t Position = Positions->GetIndices()[Index];
                    const std::size_t Normal = Normals->GetIndices()[Index];
                    if (Position >= FacesAtPosition.size() || Normal >= Normals->GetSource()->GetValueCount())
                    {
                        Error = "COLLADA smoothing corner index is out of range";
                        return false;
                    }
                    Entry.Positions.push_back(Position);
                    Entry.Normals.push_back(Normal);
                    FacesAtPosition[Position].push_back(FaceIndex);
                }
            }
            Offset += Count;
        }
    }

    std::vector<FSmoothingGroup> Groups;
    std::size_t IsolatedGroup = NoIndex;
    for (std::size_t Index = 0; Index < Faces.size(); ++Index)
    {
        FFace& Face = Faces[Index];
        FIndexList Excluded;
        bool HasNeighbor = false;
        for (std::size_t A = 0; A < Face.Positions.size(); ++A)
        {
            const std::size_t B = (A + 1) % Face.Positions.size();
            const std::size_t Other = FirstAdjacentFace(FacesAtPosition, Index, Face.Positions[A], Face.Positions[B]);
            if (Other == NoIndex)
            {
                continue;
            }
            HasNeighbor = true;
            const FFace& Neighbor = Faces[Other];
            // The authored normal indices at both ends of the edge decide continuity, not an angle test.
            if (SharesNormal(Neighbor, Face.Positions[A], Face.Normals[A]) &&
                SharesNormal(Neighbor, Face.Positions[B], Face.Normals[B]))
            {
                for (std::size_t Current : Face.Groups)
                {
                    for (std::size_t Adjacent : Neighbor.Groups)
                    {
                        SetRelation(Groups, Current, Adjacent, true);
                    }
                }
                for (std::size_t Adjacent : Neighbor.Groups)
                {
                    if (!Contains(Excluded, Adjacent))
                    {
                        AddUnique(Face.Groups, Adjacent);
                    }
                }
            }
            else
            {
                for (std::size_t Adjacent : Neighbor.Groups)
                {
                    Face.Groups.erase(std::remove(Face.Groups.begin(), Face.Groups.end(), Adjacent), Face.Groups.end());
                    AddUnique(Excluded, Adjacent);
                }
            }
        }

        if (Face.Groups.empty())
        {
            if (HasNeighbor || IsolatedGroup == NoIndex)
            {
                const std::size_t NewGroup = Groups.size();
                Groups.emplace_back();
                Face.Groups.push_back(NewGroup);
                if (!HasNeighbor)
                {
                    IsolatedGroup = NewGroup;
                }
            }
            else
            {
                Face.Groups.push_back(IsolatedGroup);
            }
        }
        for (std::size_t Current : Face.Groups)
        {
            for (std::size_t Adjacent : Excluded)
            {
                SetRelation(Groups, Current, Adjacent, false);
            }
        }
    }

    FIndexList Representatives(Groups.size());
    std::iota(Representatives.begin(), Representatives.end(), std::size_t{0});
    // Merge the first surviving compatible group, then reuse bits for unrelated groups.
    for (std::size_t Group = 0; Group < Groups.size(); ++Group)
    {
        if (Representatives[Group] == Group)
        {
            const auto& Compatible = Groups[Group].Compatible;
            const auto First = std::find_if(Compatible.begin(), Compatible.end(),
                [&](std::size_t Candidate) { return Representatives[Candidate] == Candidate; });
            if (First != Compatible.end())
            {
                MergeGroups(Groups, Representatives, Group, *First);
            }
        }
    }
    for (std::size_t Group = 0; Group < Groups.size(); ++Group)
    {
        if (Representatives[Group] != Group)
        {
            continue;
        }
        for (std::size_t Other = Group + 1; Other < Groups.size(); ++Other)
        {
            if (Representatives[Other] == Other && !Contains(Groups[Group].Compatible, Other) &&
                !Contains(Groups[Group].Separated, Other))
            {
                MergeGroups(Groups, Representatives, Group, Other);
            }
        }
    }

    std::vector<std::uint32_t> GroupMasks(Groups.size());
    unsigned Bit = 0;
    for (std::size_t Group = 0; Group < Groups.size(); ++Group)
    {
        if (Representatives[Group] == Group)
        {
            GroupMasks[Group] = std::uint32_t{1} << Bit;
            Bit = (Bit + 1) % std::numeric_limits<std::uint32_t>::digits;
        }
        else
        {
            GroupMasks[Group] = GroupMasks[Representatives[Group]];
        }
    }
    Masks.assign(Faces.size(), 0);
    for (std::size_t Index = 0; Index < Faces.size(); ++Index)
    {
        for (std::size_t Group : Faces[Index].Groups)
        {
            Masks[Index] |= GroupMasks[Group];
        }
    }
    return true;
}
}
