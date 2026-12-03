#include "PackageEngineClassObjects.h"
#include "PackageClassObjects.h"
#include "UnConfig.h"

namespace UE3::Launch
{
namespace
{
struct QualifiedClassName
{
    std::u16string_view Package;
    std::u16string_view Class;
};

QualifiedClassName ParseTopLevelClassPath(std::u16string_view Name)
{
    const auto FirstQuote = Name.find(u'\'');
    if (FirstQuote != Name.npos)
    {
        const auto LastQuote = Name.rfind(u'\'');
        if (FirstQuote >= LastQuote)
            throw EngineClassError(EngineClassFailure::InvalidClassPath, "Unterminated configured engine class path");
        Name = Name.substr(FirstQuote + 1, LastQuote - FirstQuote - 1);
    }

    const auto Dot = Name.find(u'.');
    if (Dot == Name.npos || Dot == 0 || Dot + 1 == Name.size() || Name.find(u'.', Dot + 1) != Name.npos ||
        Name.find(u':') != Name.npos)
        throw EngineClassError(EngineClassFailure::InvalidClassPath, "Configured engine class must be a top-level package class");
    return {Name.substr(0, Dot), Name.substr(Dot + 1)};
}
}

PackageEngineClassObjects::PackageEngineClassObjects(Core::NamePool& Names, const Core::PackageClassObjects& Classes,
    const Core::FConfigCacheIni& Config, EngineInstanceConstruction* Construction)
    : Names(Names), Classes(Classes), Config(Config.Engine()), Construction(Construction)
{
}

const Core::UClass* PackageEngineClassObjects::FindClass(std::u16string_view PackageName, std::u16string_view ClassName) const
{
    const auto Package = Names.Make(PackageName, 0, Core::FindName::Find);
    const auto Class = Names.Make(ClassName, 0, Core::FindName::Find);
    return Classes.FindTopLevelClass(Package, Class);
}

const Core::UClass& PackageEngineClassObjects::ResolveConfiguredEngineClass(EngineClassKind Base) const
{
    const bool IsEditor = Base == EngineClassKind::UnrealEdEngine;
    const std::u16string_view BaseClass = IsEditor ? u"UnrealEdEngine" : u"GameEngine";
    const auto* ExpectedBase = FindClass(IsEditor ? u"UnrealEd" : u"Engine", BaseClass);
    if (!ExpectedBase)
        throw EngineClassError(EngineClassFailure::MissingBaseClass, "Required engine base class not in loaded packages");

    const auto* ConfigName = Config.FindString(u"Engine.Engine", BaseClass);
    if (!ConfigName || ConfigName->empty())
        throw EngineClassError(EngineClassFailure::MissingConfigValue, "Missing effective [Engine.Engine] engine class");

    const auto [PackageName, ClassName] = ParseTopLevelClassPath(*ConfigName);
    const auto* Class = FindClass(PackageName, ClassName);
    if (!Class)
        throw EngineClassError(EngineClassFailure::MissingClass, "Configured engine class not in loaded packages");

    for (auto* Super = Class; Super; Super = Super->GetSuperClass())
    {
        if (Super == ExpectedBase)
            return *Class;
    }
    throw EngineClassError(EngineClassFailure::IncompatibleClass, "Configured engine class does not derive from required base");
}

EngineInstance& PackageEngineClassObjects::ConstructConfiguredEngine(EngineClassKind Base)
{
    const auto& Class = ResolveConfiguredEngineClass(Base);
    if (Construction)
    {
        if (auto* Instance = Construction->ConstructEngineInstance(Class))
            return *Instance;
    }

    throw EngineClassError(EngineClassFailure::ConstructionUnavailable, "Configured engine class has no runtime instance");
}
}
