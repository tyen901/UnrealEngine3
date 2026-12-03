#pragma once

#include "UnColladaMeshDocument.h"

namespace UnCollada
{
bool ImportStaticMeshSelection(FMeshDocument& Document, const std::vector<std::wstring>& EntityNames,
    UObject* Parent, FName Name, EObjectFlags Flags, TArray<UStaticMesh*>& Assets, FString& Error);
}
