#pragma once

#include "UnColladaSkeletalGeometry.h"

#include <memory>

namespace UnCollada
{
struct FMeshChoice
{
    std::wstring EntityName;
    bool IsController;
};

class FMeshDocument
{
public:
    FMeshDocument();
    ~FMeshDocument();

    FMeshDocument(const FMeshDocument&) = delete;
    FMeshDocument& operator=(const FMeshDocument&) = delete;

    bool Load(const void* Bytes, std::size_t ByteCount, std::string& Error);
    const std::vector<FMeshChoice>& Choices() const;

    bool ReadStaticSelection(const std::vector<std::wstring>& EntityNames,
        std::vector<FStaticGeometry>& Geometry, std::string& Error);
    bool ReadSkeletalSelection(const std::vector<std::wstring>& EntityNames,
        FSkeletalGeometry& Geometry, std::string& Error);

private:
    struct FScene;
    std::unique_ptr<FScene> Scene;
};
}
