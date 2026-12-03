#pragma once

#include "ScriptScalarLocals.h"
#include "UnName.h"

#include <optional>
#include <span>
#include <string_view>

namespace UE3::Core
{
class FConfigFile;

struct PackageClassConfigSource
{
    FName Family{};
    const FConfigFile& File;
};

namespace Detail
{
const FConfigFile* FindClassConfig(std::span<const PackageClassConfigSource> Configs, FName Family);
std::optional<ScriptScalarValue> ReadClassConfigScalar(ScriptPropertyType Type, std::u16string_view Text);
}
}
