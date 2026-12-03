#pragma once

#include "EngineLaunch.h"

#include <stdexcept>

namespace UE3::Core
{
class FConfigCacheIni;
class FConfigFile;
class NamePool;
class PackageClassObjects;
class UClass;
}

namespace UE3::Launch
{
enum class EngineClassFailure
{
    MissingConfigValue,
    InvalidClassPath,
    MissingBaseClass,
    MissingClass,
    IncompatibleClass,
    ConstructionUnavailable
};

class EngineClassError final : public std::runtime_error
{
public:
    EngineClassError(EngineClassFailure Failure, const char* Message)
        : std::runtime_error(Message), Failure(Failure) {}

    EngineClassFailure Reason() const noexcept { return Failure; }

private:
    EngineClassFailure Failure;
};

class EngineInstanceConstruction
{
public:
    virtual ~EngineInstanceConstruction() = default;
    virtual EngineInstance* ConstructEngineInstance(const Core::UClass& Class) = 0;
};

class PackageEngineClassObjects final : public EngineClassObjects
{
public:
    PackageEngineClassObjects(Core::NamePool& Names, const Core::PackageClassObjects& Classes,
                              const Core::FConfigCacheIni& Config, EngineInstanceConstruction* Construction = nullptr);

    const Core::UClass& ResolveConfiguredEngineClass(EngineClassKind Base) const;
    EngineInstance& ConstructConfiguredEngine(EngineClassKind Base) override;

private:
    const Core::UClass* FindClass(std::u16string_view PackageName, std::u16string_view ClassName) const;

    Core::NamePool& Names;
    const Core::PackageClassObjects& Classes;
    const Core::FConfigFile& Config;
    EngineInstanceConstruction* Construction;
};
}
