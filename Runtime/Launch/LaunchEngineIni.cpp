#include "LaunchEngineIni.h"
#include "LaunchCommandLine.h"
#include "UnConfig.h"

#include <algorithm>

namespace UE3::Launch
{
namespace
{
std::filesystem::path ParseOverridePath(std::wstring_view Value)
{
    std::wstring Text(Value);
#ifdef _WIN32
    return std::filesystem::path(Text);
#else
    std::ranges::replace(Text, L'\\', L'/');
    return std::filesystem::path(std::u32string(Text.begin(), Text.end()));
#endif
}
}

void BootstrapEngineIni(Core::FConfigCacheIni& Cache, const std::filesystem::path& BaseDirectory,
                        const std::filesystem::path& GameConfigDirectory, std::u16string_view GameName,
                        std::wstring_view Arguments)
{
    constexpr std::size_t IniFilenameCapacity = 1024;
    auto Paths = Core::MakeEngineIniPaths(GameConfigDirectory, GameName);
    if (const auto Default = ReadCommandLineValue(Arguments, L"DEFENGINEINI="))
        Paths.Default = ParseOverridePath(Default->substr(0, IniFilenameCapacity - 1));
    if (const auto Generated = ReadCommandLineValue(Arguments, L"ENGINEINI="))
        Paths.Generated = ParseOverridePath(Generated->substr(0, IniFilenameCapacity - 1));
    Cache.BootstrapEngine(BaseDirectory, std::move(Paths), GameName, HasCommandLineSwitch(Arguments, L"NOWRITE"));
}
}
