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

void AppendGameNativeScriptPackages(PackageNames& Names, bool IncludeEditor)
{
    Names.insert(Names.end(), {u"Ts", u"Tp", u"TdGame"});
    if (IncludeEditor)
        Names.emplace_back(u"TdEditor");
    Names.emplace_back(u"Fp");
}

void AppendGameScriptPackages(PackageNames& Names, bool IncludeEditor)
{
    Names.insert(Names.end(), {u"Ts", u"Tp", u"TdGame", u"TdSharedContent", u"TdSpContent",
                               u"TdSpBossContent", u"TdMpContent", u"TdTTContent", u"TdTuContent", u"TdMenuContent"});
    if (IncludeEditor)
        Names.emplace_back(u"TdEditor");
}

PackageNames GetNativeStartupPackageNames(bool SeekFree, const PackageExists& Exists)
{
    PackageNames Script;
    AppendEngineScriptPackages(Script, !SeekFree);
    AppendGameNativeScriptPackages(Script, !SeekFree);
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

void AppendNonNativeStartupPackages(PackageNames& Names, bool IsEditor, bool IsCommandlet,
                                    std::span<const StartupConfigEntry> StartupSection)
{
    if (!IsEditor && !IsCommandlet)
    {
        Names.emplace_back(u"Startup");
        return;
    }

    for (const auto& Entry : StartupSection)
    {
        constexpr std::u16string_view Key = u"PACKAGE";
        if (Entry.Key.size() != Key.size())
            continue;
        std::size_t Index = 0;
        while (Index < Key.size())
        {
            const auto C = Entry.Key[Index];
            if ((C >= u'a' && C <= u'z' ? C - (u'a' - u'A') : C) != Key[Index])
                break;
            ++Index;
        }
        if (Index == Key.size())
            Names.emplace_back(Entry.Value);
    }
}
}
