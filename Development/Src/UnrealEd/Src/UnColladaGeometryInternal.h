#pragma once

#include "../Inc/UnColladaStaticGeometry.h"

class FCDEntityInstance;
class FCDGeometryInstance;
class FCDGeometryMesh;
class FCDGeometrySource;
class FCDSceneNode;
class FCDSkinController;
class FCDControllerInstance;
class FMMatrix44;

namespace UnCollada { struct FSkeletalGeometry; }

namespace UnCollada::GeometryPrivate
{
bool ReadRetailStaticSmoothing(const FCDGeometryMesh& Mesh, std::vector<std::uint32_t>& Masks,
    std::string& Error);

bool AppendMesh(const FCDSceneNode& Node, const FMMatrix44& World, const FCDGeometryInstance& Instance,
    FCDGeometryMesh& Mesh, FStaticGeometry& Output, std::string& Error,
    const FCDGeometrySource* SkinPositions = nullptr,
    const std::vector<std::uint32_t>* RetailSmoothing = nullptr);
bool ReadSkin(const FCDSceneNode& Node, const FCDControllerInstance& Instance,
    const FCDSkinController& Skin, FCDGeometryMesh& Mesh, FSkeletalGeometry& Output, std::string& Error);

bool ReadRigidSkeletalSurface(const FCDSceneNode& Node, const FCDGeometryInstance& Instance,
    FCDGeometryMesh& Mesh, FSkeletalGeometry& Output, std::string& Error);
bool AppendSkeletalSurface(FSkeletalGeometry& Result, FSkeletalGeometry&& Part, std::string& Error);
}
