#pragma once

#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace UE3::Launch
{
using PackageNames = std::vector<std::u16string>;
using PackageExists = std::function<bool(std::u16string_view)>;

using AppendTitlePackages = void (*)(PackageNames& Names, bool IncludeEditor);

void AppendEngineScriptPackages(PackageNames& Names, bool IncludeEditor);
PackageNames GetNativeStartupPackageNames(bool SeekFree, AppendTitlePackages AppendNativeTitlePackages,
                                          const PackageExists& Exists, bool ForceLocalized = false);
std::u16string_view GetCombinedStartupPackageName(bool IsEditor, bool IsCommandlet);

namespace GameStartup
{
    void AppendNativeScriptPackages(PackageNames& Names, bool IncludeEditor);
    void AppendScriptPackages(PackageNames& Names, bool IncludeEditor);
}
}
