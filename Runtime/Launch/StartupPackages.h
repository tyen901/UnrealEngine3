#pragma once

#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace UE3::Launch
{
using PackageNames = std::vector<std::u16string>;
using PackageExists = std::function<bool(std::u16string_view)>;

struct StartupConfigEntry
{
    std::u16string_view Key;
    std::u16string_view Value;
};

void AppendEngineScriptPackages(PackageNames& Names, bool IncludeEditor);
void AppendGameNativeScriptPackages(PackageNames& Names, bool IncludeEditor);
void AppendGameScriptPackages(PackageNames& Names, bool IncludeEditor);
PackageNames GetNativeStartupPackageNames(bool SeekFree, const PackageExists& Exists);
void AppendNonNativeStartupPackages(PackageNames& Names, bool IsEditor, bool IsCommandlet,
                                    std::span<const StartupConfigEntry> StartupSection);
}
