#pragma once

#include "../Inc/UnColladaMeshDocument.h"

namespace UnCollada
{
bool ChooseImportResources(const std::vector<FMeshChoice>& Choices, std::vector<std::wstring>& Selected);
}
