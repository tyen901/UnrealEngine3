#pragma once

#include "UnColladaMeshDocument.h"

class USkeletalMesh;

namespace UnCollada
{
USkeletalMesh* ImportSkeletalMeshSelection(FMeshDocument& Document, const std::vector<std::wstring>& EntityNames,
    UObject* Parent, FName Name, EObjectFlags Flags, FString& Error);
}
