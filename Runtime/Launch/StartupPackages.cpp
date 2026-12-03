#include "StartupPackages.h"
#include <utility>

namespace UE3::Launch
{
PackageNames GetNativeStartupPackageNames(bool SeekFree, AppendTitlePackages AppendNativeTitlePackages,
                                          const PackageExists& Exists)
{
    PackageNames Script{u"Core", u"Engine", u"GameFramework"};
    if (!SeekFree)
        Script.insert(Script.end(), {u"Editor", u"UnrealEd"});
    Script.emplace_back(u"IpDrv");
    AppendNativeTitlePackages(Script, !SeekFree);
    if (!SeekFree)
        return Script;

    PackageNames Names;
    Names.reserve(Script.size() * 2);
    for (auto& Name : Script)
    {
        auto Localized = Name + u"_LOC";
        if (Exists(Localized))
            Names.push_back(std::move(Localized));
        Names.push_back(std::move(Name));
    }
    return Names;
}

std::u16string_view GetCombinedStartupPackageName(bool IsEditor, bool IsCommandlet)
{
    return !IsEditor && !IsCommandlet ? u"Startup" : std::u16string_view{};
}
}
