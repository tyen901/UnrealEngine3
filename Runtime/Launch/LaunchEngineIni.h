#pragma once

#include <filesystem>
#include <string_view>

namespace UE3::Core
{
class FConfigCacheIni;
}

namespace UE3::Launch
{
void BootstrapEngineIni(Core::FConfigCacheIni& Cache, const std::filesystem::path& BaseDirectory,
                        const std::filesystem::path& GameConfigDirectory, std::u16string_view GameName,
                        std::wstring_view Arguments);
}
