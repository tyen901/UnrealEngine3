#include "../Inc/UnColladaSkeletalGeometry.h"
#include "UnColladaGeometryInternal.h"
#include "FCollada.h"

#include "FCDocument/FCDController.h"
#include "FCDocument/FCDControllerInstance.h"
#include "FCDocument/FCDGeometry.h"
#include "FCDocument/FCDGeometryMesh.h"
#include "FCDocument/FCDGeometrySource.h"
#include "FCDocument/FCDSceneNode.h"
#include "FCDocument/FCDSkinController.h"

#include <cmath>
#include <limits>
#include <unordered_map>
#include <utility>

namespace UnCollada
{
namespace
{
constexpr auto InvalidIndex = std::numeric_limits<std::size_t>::max();

bool IsAffine(const FMMatrix44& Matrix)
{
    for (int Axis = 0; Axis != 4; ++Axis)
    {
        for (int Component = 0; Component != 4; ++Component)
        {
            if (!std::isfinite(Matrix[Axis][Component]))
            {
                return false;
            }
        }
        if (!IsEquivalent(Matrix[Axis][3], Axis == 3 ? 1.0f : 0.0f))
        {
            return false;
        }
    }
    return true;
}

bool IsRigid(const FMMatrix44& Local)
{
    if (!IsAffine(Local) || !IsEquivalent(Local.Determinant(), 1.0f))
    {
        return false;
    }
    for (int Axis = 0; Axis != 3; ++Axis)
    {
        for (int Other = 0; Other <= Axis; ++Other)
        {
            const auto& A = Local.GetAxis(static_cast<FMath::AXIS>(Axis));
            const auto& B = Local.GetAxis(static_cast<FMath::AXIS>(Other));
            if (!IsEquivalent(A * B, Axis == Other ? 1.0f : 0.0f))
            {
                return false;
            }
        }
    }
    return true;
}

bool ReadJoints(const FCDControllerInstance& Instance, const FCDSkinController& Skin,
    std::vector<FJoint>& Output, std::vector<std::size_t>& Remap,
    std::string& Error)
{
    const std::size_t Count = Skin.GetJointCount();
    if (Count == 0 || Count != Instance.GetJointCount())
    {
        Error = "COLLADA could not resolve all skin joints in the instance skeleton";
        return false;
    }
    std::vector<const FCDSceneNode*> Nodes;
    std::unordered_map<const FCDSceneNode*, std::size_t> JointIndex;
    std::vector<FMMatrix44> GlobalBind;
    Nodes.reserve(Count);
    GlobalBind.reserve(Count);
    for (std::size_t Index = 0; Index < Count; ++Index)
    {
        const auto* Node = Instance.GetJoint(Index);
        const FMMatrix44& InverseBind = Skin.GetJoint(Index)->GetBindPoseInverse();
        const float Determinant = InverseBind.Determinant();
        if (!Node || !JointIndex.emplace(Node, Index).second || !IsAffine(InverseBind) ||
            !std::isfinite(Determinant) || Determinant == 0.0f)
        {
            Error = "COLLADA joint binding is invalid or ambiguous";
            return false;
        }
        Nodes.push_back(Node);
        GlobalBind.push_back(InverseBind.Inverted());
    }

    std::size_t Root = InvalidIndex;
    std::vector<std::vector<std::size_t>> Children(Count);
    std::vector<std::size_t> Parents(Count, InvalidIndex);
    for (std::size_t Index = 0; Index < Count; ++Index)
    {
        auto* Node = Nodes[Index];
        bool UnboundJoint = false;
        while (Node->GetParentCount() != 0)
        {
            if (Node->GetParentCount() != 1)
            {
                Error = "COLLADA skin joint belongs to multiple scene hierarchies";
                return false;
            }
            Node = Node->GetParent();
            const auto Found = JointIndex.find(Node);
            if (Found != JointIndex.end())
            {
                if (UnboundJoint)
                {
                    Error = "COLLADA has a joint between bound bones without an inverse bind pose";
                    return false;
                }
                Parents[Index] = Found->second;
                Children[Found->second].push_back(Index);
                break;
            }
            UnboundJoint |= Node->GetJointFlag();
        }
        if (Parents[Index] == InvalidIndex)
        {
            if (Root != InvalidIndex || UnboundJoint)
            {
                Error = "COLLADA requires a single explicitly bound skeleton root";
                return false;
            }
            Root = Index;
        }
    }
    if (Root == InvalidIndex)
    {
        Error = "COLLADA has no root skin joint";
        return false;
    }

    // A JOINT source lists inverse binds, not the runtime order. UE requires parents before children.
    Remap.resize(Count);
    std::vector<std::size_t> Pending{ Root };
    Output.reserve(Count);
    while (!Pending.empty())
    {
        const std::size_t Index = Pending.back();
        Pending.pop_back();
        const std::size_t Parent = Parents[Index];
        const FMMatrix44 Local = Parent == InvalidIndex ? GlobalBind[Index] :
            GlobalBind[Parent].Inverted() * GlobalBind[Index];
        if (!IsRigid(Local))
        {
            Error = "COLLADA joint reference pose is not a rigid UE3 bone transform";
            return false;
        }
        FJoint Joint{};
        Joint.Name = Skin.GetJoint(Index)->GetId().c_str();
        Joint.SceneNodeId = Nodes[Index]->GetDaeId().c_str();
        if (Joint.Name.empty())
        {
            Error = "COLLADA skin joint has no name";
            return false;
        }
        Joint.ParentIndex = Parent == InvalidIndex ? 0 : Remap[Parent];
        // H * Local * H with H = reflect Y; each source column is a UE basis row.
        for (int Axis = 0; Axis != 3; ++Axis)
        {
            for (int Component = 0; Component != 3; ++Component)
            {
                Joint.LocalAxes[Axis][Component] =
                    (Axis == 1) != (Component == 1) ? -Local[Axis][Component] : Local[Axis][Component];
            }
        }
        const auto& Translation = Local.GetTranslation();
        Joint.LocalTranslation = { Translation.x, -Translation.y, Translation.z };
        Remap[Index] = Output.size();
        Output.push_back(std::move(Joint));
        Pending.insert(Pending.end(), Children[Index].rbegin(), Children[Index].rend());
    }
    if (Output.size() != Count)
    {
        Error = "COLLADA skin hierarchy is disconnected";
        return false;
    }
    return true;
}

bool ReadPoints(const FCDSkinController& Skin, const std::vector<std::size_t>& JointRemap,
    FSkeletalGeometry& Output, std::string& Error)
{
    std::vector<std::size_t> PointRemap(Skin.GetInfluenceCount(), InvalidIndex);
    for (FTriangle& Triangle : Output.Mesh.Triangles)
    {
        for (FVertex& Vertex : Triangle.Vertices)
        {
            if (Vertex.PositionIndex >= PointRemap.size())
            {
                Error = "COLLADA corner indexes a position without skin weights";
                return false;
            }

            std::size_t& Point = PointRemap[Vertex.PositionIndex];
            if (Point == InvalidIndex)
            {
                const auto* VertexSkin = Skin.GetVertexInfluence(Vertex.PositionIndex);
                Point = Output.Points.size();
                Output.Points.push_back(Vertex.Position);
                const auto FirstInfluence = Output.Influences.size();
                for (std::size_t Pair = 0; Pair < VertexSkin->GetPairCount(); ++Pair)
                {
                    const auto* Weight = VertexSkin->GetPair(Pair);
                    if (!std::isfinite(Weight->weight) || Weight->weight < 0.0f)
                    {
                        Error = "COLLADA vertex has an invalid skin weight";
                        return false;
                    }
                    if (Weight->weight == 0.0f)
                    {
                        continue;
                    }
                    if (Weight->jointIndex < 0 || static_cast<std::size_t>(Weight->jointIndex) >= JointRemap.size())
                    {
                        Error = "COLLADA skin influence does not bind to a UE3 bone";
                        return false;
                    }
                    const auto Joint = JointRemap[Weight->jointIndex];
                    // Multiple entries for one joint are one linear contribution.
                    auto Existing = FirstInfluence;
                    while (Existing < Output.Influences.size() && Output.Influences[Existing].JointIndex != Joint)
                    {
                        ++Existing;
                    }
                    if (Existing == Output.Influences.size())
                    {
                        Output.Influences.push_back({ Point, Joint, Weight->weight });
                    }
                    else
                    {
                        Output.Influences[Existing].Weight += Weight->weight;
                    }
                }
                if (Output.Influences.size() == FirstInfluence)
                {
                    Error = "COLLADA used position has no nonzero skin influence";
                    return false;
                }
            }
            Vertex.PositionIndex = Point;
        }
    }
    return true;
}
}

namespace GeometryPrivate
{
bool ReadSkin(const FCDSceneNode& Node, const FCDControllerInstance& Instance,
    const FCDSkinController& Skin, FCDGeometryMesh& Mesh, FSkeletalGeometry& Output, std::string& Error)
{
    const auto* Positions = Mesh.GetPositionSource();
    if (!Positions || Positions->GetStride() < 3 || Positions->GetValueCount() != Skin.GetInfluenceCount())
    {
        Error = "COLLADA skin weight count disagrees with the mesh position stream";
        return false;
    }
    const FMMatrix44& BindShape = Skin.GetBindShapeTransform();
    if (!IsAffine(BindShape))
    {
        Error = "COLLADA bind shape is not an affine transform";
        return false;
    }
    std::vector<std::size_t> JointRemap;
    return ReadJoints(Instance, Skin, Output.Joints, JointRemap, Error) &&
        AppendMesh(Node, BindShape, Instance, Mesh, Output.Mesh, Error, Positions) &&
        ReadPoints(Skin, JointRemap, Output, Error);
}

bool ReadRigidSkeletalSurface(const FCDSceneNode& Node, const FCDGeometryInstance& Instance,
    FCDGeometryMesh& Mesh, FSkeletalGeometry& Output, std::string& Error)
{
    FMMatrix44 World = Node.ToMatrix();
    const FCDSceneNode* Parent = &Node;
    while (Parent->GetParentCount() != 0)
    {
        Parent = Parent->GetParent(0);
        World = Parent->ToMatrix() * World;
    }
    const auto* Positions = Mesh.GetPositionSource();
    if (!Positions || Positions->GetStride() < 3 || !IsAffine(World))
    {
        Error = "COLLADA rigid skeletal surface has invalid positions or transforms";
        return false;
    }
    if (!AppendMesh(Node, World, Instance, Mesh, Output.Mesh, Error, Positions))
    {
        return false;
    }

    const std::size_t Count = Positions->GetValueCount();
    Output.Points.reserve(Count);
    Output.Influences.reserve(Count);
    for (std::size_t Index = 0; Index < Count; ++Index)
    {
        const float* XYZ = Positions->GetValue(Index);
        const FMVector3 Position = World.TransformCoordinate(FMVector3(XYZ[0], XYZ[1], XYZ[2]));
        if (!std::isfinite(Position.x) || !std::isfinite(Position.y) || !std::isfinite(Position.z))
        {
            Error = "COLLADA rigid skeletal surface has a non-finite position";
            return false;
        }
        Output.Points.push_back({ Position.x, -Position.y, Position.z });
        // An unskinned selection adds no joints. PC COLLADA binds every new point to joint zero.
        Output.Influences.push_back({ Index, 0, 1.0f });
    }
    return true;
}

bool SameBind(const FJoint& A, const FJoint& B)
{
    for (int Component = 0; Component != 3; ++Component)
    {
        if (!IsEquivalent(A.LocalTranslation[Component], B.LocalTranslation[Component]))
        {
            return false;
        }
        for (int Axis = 0; Axis != 3; ++Axis)
        {
            if (!IsEquivalent(A.LocalAxes[Axis][Component], B.LocalAxes[Axis][Component]))
            {
                return false;
            }
        }
    }
    return true;
}

bool AppendSkeletalSurface(FSkeletalGeometry& Result, FSkeletalGeometry&& Part, std::string& Error)
{
    if (Result.Points.empty())
    {
        Result = std::move(Part);
        return true;
    }
    if (!Result.Joints.empty() && !Part.Joints.empty() &&
        Part.Joints.front().SceneNodeId != Result.Joints.front().SceneNodeId)
    {
        Error = "COLLADA selected skins do not share a skeleton root";
        return false;
    }

    std::unordered_map<std::string, std::size_t> JointByNode;
    JointByNode.reserve(Result.Joints.size() + Part.Joints.size());
    for (std::size_t Index = 0; Index < Result.Joints.size(); ++Index)
    {
        JointByNode.emplace(Result.Joints[Index].SceneNodeId, Index);
    }
    std::vector<std::size_t> JointRemap(Part.Joints.size());
    for (std::size_t Index = 0; Index < Part.Joints.size(); ++Index)
    {
        FJoint& Joint = Part.Joints[Index];
        Joint.ParentIndex = Index == 0 ? 0 : JointRemap[Joint.ParentIndex];
        const auto Existing = JointByNode.find(Joint.SceneNodeId);
        if (Existing != JointByNode.end())
        {
            const FJoint& SharedJoint = Result.Joints[Existing->second];
            if (Joint.ParentIndex != SharedJoint.ParentIndex || !SameBind(Joint, SharedJoint))
            {
                Error = "COLLADA selected skins have incompatible joint bind poses";
                return false;
            }
            JointRemap[Index] = Existing->second;
        }
        else
        {
            JointRemap[Index] = Result.Joints.size();
            JointByNode.emplace(Joint.SceneNodeId, JointRemap[Index]);
            Result.Joints.push_back(std::move(Joint));
        }
    }

    std::unordered_map<std::string, std::size_t> MaterialById;
    MaterialById.reserve(Result.Mesh.Materials.size() + Part.Mesh.Materials.size());
    for (std::size_t Index = 0; Index < Result.Mesh.Materials.size(); ++Index)
    {
        MaterialById.emplace(Result.Mesh.Materials[Index].DocumentId, Index);
    }
    std::vector<std::size_t> MaterialRemap;
    MaterialRemap.reserve(Part.Mesh.Materials.size());
    for (FMaterialReference& Material : Part.Mesh.Materials)
    {
        const auto Existing = MaterialById.emplace(Material.DocumentId, Result.Mesh.Materials.size());
        MaterialRemap.push_back(Existing.first->second);
        if (Existing.second)
        {
            Result.Mesh.Materials.push_back(std::move(Material));
        }
    }

    const auto PointBase = Result.Points.size();
    Result.Points.insert(Result.Points.end(), Part.Points.begin(), Part.Points.end());
    for (FInfluence& Influence : Part.Influences)
    {
        Influence.PointIndex += PointBase;
        if (!JointRemap.empty())
        {
            Influence.JointIndex = JointRemap[Influence.JointIndex];
        }
        Result.Influences.push_back(Influence);
    }
    for (FTriangle& Triangle : Part.Mesh.Triangles)
    {
        Triangle.MaterialSlot = MaterialRemap[Triangle.MaterialSlot];
        for (FVertex& Vertex : Triangle.Vertices)
        {
            Vertex.PositionIndex += PointBase;
        }
        Result.Mesh.Triangles.push_back(std::move(Triangle));
    }
    return true;
}
}
}
