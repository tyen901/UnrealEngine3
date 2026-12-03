#include "../Inc/UnColladaMeshDocument.h"
#include "UnColladaGeometryInternal.h"

#include "FCollada.h"
#include "FCDocument/FCDController.h"
#include "FCDocument/FCDControllerInstance.h"
#include "FCDocument/FCDGeometry.h"
#include "FCDocument/FCDGeometryMesh.h"
#include "FCDocument/FCDSceneNode.h"
#include "FCDocument/FCDSkinController.h"
#include "FCDocument/FCDocument.h"
#include "FCDocument/FCDocumentTools.h"

#include <limits>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace UnCollada
{
namespace
{
std::mutex ColladaLibraryMutex;

class FScopedCollada
{
public:
    FScopedCollada() : Lock(ColladaLibraryMutex), RestoreDereference(FCollada::GetDereferenceFlag())
    {
        FCollada::SetDereferenceFlag(false);
    }
    ~FScopedCollada()
    {
        FCollada::SetDereferenceFlag(RestoreDereference);
    }
private:
    const std::lock_guard<std::mutex> Lock;
    const bool RestoreDereference;
};

struct FMeshInstance
{
    const FCDSceneNode* Node;
    const FCDGeometryInstance* Instance;
    FCDGeometryMesh* Mesh;
    const FCDSkinController* Skin;
};

FCDGeometryMesh* FindPolygonMesh(FCDEntity* Entity, const FCDSkinController*& DirectSkin)
{
    DirectSkin = nullptr;
    if (Entity->GetType() == FCDEntity::CONTROLLER)
    {
        const auto* Skin = static_cast<FCDController*>(Entity)->GetSkinController();
        std::unordered_set<const FCDEntity*> Controllers;
        do
        {
            if (!Controllers.insert(Entity).second)
            {
                return nullptr;
            }
            Entity = static_cast<FCDController*>(Entity)->GetBaseTarget();
        } while (Entity && Entity->GetType() == FCDEntity::CONTROLLER);
        if (Skin && Skin->GetTarget() == Entity)
        {
            DirectSkin = Skin;
        }
    }
    if (!Entity || Entity->GetType() != FCDEntity::GEOMETRY)
    {
        return nullptr;
    }
    auto* Geometry = static_cast<FCDGeometry*>(Entity);
    return Geometry->IsMesh() && Geometry->GetMesh()->GetPolygonsCount() != 0 ? Geometry->GetMesh() : nullptr;
}
}

struct FMeshDocument::FScene
{
    ~FScene()
    {
        if (Document)
        {
            const FScopedCollada Guard;
            Document->Release();
            FCollada::Release();
        }
    }

    FCDocument* Document = nullptr;
    std::vector<FMeshChoice> MeshChoices;
    std::unordered_map<std::wstring, FMeshInstance> Instances;
};

FMeshDocument::FMeshDocument() = default;
FMeshDocument::~FMeshDocument() = default;

bool FMeshDocument::Load(const void* Bytes, std::size_t ByteCount, std::string& Error)
{
    Scene.reset();
    Error.clear();
    if (!Bytes || ByteCount == 0 || ByteCount > std::numeric_limits<int>::max())
    {
        Error = "COLLADA document size is invalid";
        return false;
    }
    auto NewScene = std::make_unique<FScene>();
    {
        const FScopedCollada Guard;
        FCollada::Initialize();
        NewScene->Document = FCollada::NewTopDocument();
        if (!FCollada::LoadDocumentFromMemory(FC("Memory.dae"), NewScene->Document, const_cast<void*>(Bytes), ByteCount))
        {
            Error = "FCollada could not parse the document";
            return false;
        }
        FCDocumentTools::StandardizeUpAxisAndLength(NewScene->Document, FMVector3::ZAxis, 0.01f);
        const auto* Root = NewScene->Document->GetVisualSceneInstance();
        if (!Root)
        {
            Error = "COLLADA has no active visual scene";
            return false;
        }

        std::vector<const FCDSceneNode*> Pending{ Root };
        std::vector<FMeshChoice> Geometries;
        while (!Pending.empty())
        {
            const FCDSceneNode* Node = Pending.back();
            Pending.pop_back();
            for (std::size_t Index = 0; Index < Node->GetChildrenCount(); ++Index)
            {
                Pending.push_back(Node->GetChild(Index));
            }
            for (std::size_t Index = 0; Index < Node->GetInstanceCount(); ++Index)
            {
                const auto* Instance = Node->GetInstance(Index);
                const auto Type = Instance->GetEntityType();
                if (Type != FCDEntity::GEOMETRY && Type != FCDEntity::CONTROLLER)
                {
                    continue;
                }
                auto* Entity = const_cast<FCDEntity*>(Instance->GetEntity());
                if (!Entity)
                {
                    continue;
                }
                const FCDSkinController* Skin;
                auto* Mesh = FindPolygonMesh(Entity, Skin);
                if (!Mesh)
                {
                    continue;
                }
                const bool IsController = Type == FCDEntity::CONTROLLER;
                const std::wstring Name(Entity->GetName().c_str());
                auto& Choices = IsController ? NewScene->MeshChoices : Geometries;
                Choices.push_back({ Name, IsController });
                // The picker keeps duplicate names; the scene search resolves the first match.
                NewScene->Instances.emplace(Name,
                    FMeshInstance{ Node, static_cast<const FCDGeometryInstance*>(Instance), Mesh, Skin });
            }
        }
        NewScene->MeshChoices.insert(NewScene->MeshChoices.end(), Geometries.begin(), Geometries.end());
    }
    Scene = std::move(NewScene);
    return true;
}

const std::vector<FMeshChoice>& FMeshDocument::Choices() const
{
    static const std::vector<FMeshChoice> Empty;
    return Scene ? Scene->MeshChoices : Empty;
}

bool FMeshDocument::ReadStaticSelection(const std::vector<std::wstring>& EntityNames,
    std::vector<FStaticGeometry>& Geometry, std::string& Error)
{
    Geometry.clear();
    Error.clear();
    if (!Scene || EntityNames.empty())
    {
        Error = "No COLLADA mesh entities selected";
        return false;
    }
    const FScopedCollada Guard;
    std::vector<FStaticGeometry> Selected;
    Selected.reserve(EntityNames.size());
    for (const auto& Name : EntityNames)
    {
        const auto Found = Scene->Instances.find(Name);
        if (Found == Scene->Instances.end())
        {
            Error = "Selected COLLADA entity was not found in the active visual scene";
            return false;
        }
        const auto& Source = Found->second;
        FStaticGeometry& Mesh = Selected.emplace_back();
        Mesh.EntityName = Name;
        std::vector<std::uint32_t> Smoothing;
        if (!GeometryPrivate::ReadRetailStaticSmoothing(*Source.Mesh, Smoothing, Error))
        {
            return false;
        }
        if (!GeometryPrivate::AppendMesh(*Source.Node, FMMatrix44::Identity,
                *Source.Instance, *Source.Mesh, Mesh, Error, nullptr, &Smoothing))
        {
            return false;
        }
        if (Mesh.Triangles.empty())
        {
            Error = "Selected COLLADA entity contains no polygon faces";
            return false;
        }
    }
    Geometry = std::move(Selected);
    return true;
}

bool FMeshDocument::ReadSkeletalSelection(const std::vector<std::wstring>& EntityNames,
    FSkeletalGeometry& Geometry, std::string& Error)
{
    Geometry = {};
    Error.clear();
    if (!Scene || EntityNames.empty())
    {
        Error = "No COLLADA mesh entities selected";
        return false;
    }
    const FScopedCollada Guard;
    FSkeletalGeometry Selected;
    for (const auto& Name : EntityNames)
    {
        const auto Found = Scene->Instances.find(Name);
        if (Found == Scene->Instances.end())
        {
            Error = "Selected COLLADA entity was not found in the active visual scene";
            return false;
        }
        const auto& Source = Found->second;
        FSkeletalGeometry Part;
        Part.Mesh.EntityName = Name;
        const bool Read = Source.Skin
            ? GeometryPrivate::ReadSkin(*Source.Node, static_cast<const FCDControllerInstance&>(*Source.Instance),
                *Source.Skin, *Source.Mesh, Part, Error)
            : GeometryPrivate::ReadRigidSkeletalSurface(*Source.Node, *Source.Instance, *Source.Mesh, Part, Error);
        if (!Read)
        {
            return false;
        }
        if (Part.Mesh.Triangles.empty())
        {
            Error = "Selected COLLADA skeletal entity contains no polygon faces";
            return false;
        }
        if (!GeometryPrivate::AppendSkeletalSurface(Selected, std::move(Part), Error))
        {
            return false;
        }
    }
    if (Selected.Joints.empty())
    {
        // The stock rigid-only COLLADA path constructs a single identity reference bone.
        FJoint& Main = Selected.Joints.emplace_back();
        Main.Name = "Main";
        Main.ParentIndex = 0;
        Main.LocalAxes = {{ { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }};
        Main.LocalTranslation = { 0, 0, 0 };
    }
    Geometry = std::move(Selected);
    return true;
}
}
