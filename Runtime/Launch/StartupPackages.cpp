#include "StartupPackages.h"
#include <utility>

namespace UE3::Launch
{
void AppendEngineScriptPackages(PackageNames& Names, bool IncludeEditor)
{
    Names.insert(Names.end(), {u"Core", u"Engine", u"GameFramework"});
    if (IncludeEditor)
        Names.insert(Names.end(), {u"Editor", u"UnrealEd"});
    Names.emplace_back(u"IpDrv");
}

PackageNames GetNativeStartupPackageNames(bool SeekFree, AppendTitlePackages AppendNativeTitlePackages,
                                          const PackageExists& Exists, bool ForceLocalized)
{
    PackageNames Script;
    AppendEngineScriptPackages(Script, !SeekFree);
    AppendNativeTitlePackages(Script, !SeekFree);
    if (!SeekFree && !ForceLocalized)
        return Script;

    PackageNames Names;
    Names.reserve(Script.size() * 2);
    for (auto& Name : Script)
    {
        auto Localized = Name + u"_LOC";
        if (!SeekFree || Exists(Localized))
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
