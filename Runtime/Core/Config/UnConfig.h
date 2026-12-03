#pragma once

#include "UnName.h"

#include <cstdint>
#include <filesystem>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace UE3::Core
{
struct ConfigEntry
{
    std::u16string Key;
    std::u16string Value;
};

class FConfigFile;

class ConfigSection
{
public:
    const std::u16string* Find(std::u16string_view Key, const NameText& Text) const;
    std::span<const ConfigEntry> Entries() const noexcept { return Pairs; }

private:
    friend class FConfigFile;
    std::vector<ConfigEntry> Pairs;
};

class FConfigFile
{
public:
    explicit FConfigFile(const NameText& Text) noexcept : Text(Text) {}

    void Read(std::u16string_view Source, std::u16string_view GameName);
    void Combine(std::u16string_view Source, std::u16string_view GameName);
    const ConfigSection* FindSection(std::u16string_view Section) const;
    const std::u16string* FindString(std::u16string_view Section, std::u16string_view Key) const;

    void SetString(std::u16string_view Section, std::u16string_view Key, std::u16string_view Value);

private:
    friend class FConfigCacheIni;
    bool WriteGenerated(const std::filesystem::path& Filename) const;

    struct Section
    {
        std::u16string Name;
        ConfigSection Config;
    };

    void Apply(std::u16string_view Source, std::u16string_view GameName, bool Combining);
    ConfigSection& FindOrAddSection(std::u16string_view Name);

    const NameText& Text;
    std::vector<Section> Sections;
};

struct ConfigIniPaths
{
    std::filesystem::path Default;
    std::filesystem::path Generated;
};

ConfigIniPaths MakeEngineIniPaths(const std::filesystem::path& GameConfigDirectory, std::u16string_view GameName);
FConfigFile LoadConfigHierarchy(const std::filesystem::path& BaseDirectory, const std::filesystem::path& DefaultFile,
    const NameText& Text, std::u16string_view GameName);

enum class ConfigFileKind { Engine, Input, Other };

class FConfigCacheIni
{
public:
    explicit FConfigCacheIni(const NameText& Text) noexcept : Text(Text) {}

    void BootstrapEngine(const std::filesystem::path& BaseDirectory, ConfigIniPaths Paths,
        std::u16string_view GameName, bool NoWrite = false);
    const FConfigFile& BootstrapFile(const std::filesystem::path& BaseDirectory, ConfigIniPaths Paths,
        std::u16string_view GameName, ConfigFileKind Kind, bool NoWrite = false);
    const FConfigFile* FindFile(const std::filesystem::path& Filename) const;
    const FConfigFile& Engine() const;

private:
    const NameText& Text;
    std::map<std::filesystem::path, FConfigFile> Files;
    std::filesystem::path EngineIni;
};
}
