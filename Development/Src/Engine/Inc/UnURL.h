/*=============================================================================
	UnURL.h: Unreal URL class.
	Copyright 1997-1999 Epic Games, Inc. All Rights Reserved.

	Revision history:
		* Created by Tim Sweeney
=============================================================================*/

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace UE3::Core { class FConfigFile; }
namespace UE3::Core { class FMemoryReader; }

namespace UE3::Engine
{
enum class ETravelType : std::uint8_t
{
    Absolute,
    Partial,
    Relative
};

struct UrlDefaults
{
    static UrlDefaults FromEngineConfig(const Core::FConfigFile& Config,
        std::optional<std::wstring_view> PortOverride = std::nullopt);

    std::wstring Protocol;
    std::wstring Name;
    std::wstring Map;
    std::wstring LocalMap;
    std::wstring TransitionMap;
    std::wstring Host;
    std::wstring Portal;
    std::wstring MapExt;
    std::wstring SaveExt;
    std::int32_t Port = 0;
};

class FURL
{
public:
    explicit FURL(const UrlDefaults& Defaults, std::optional<std::wstring_view> Filename = std::nullopt);
    FURL(const UrlDefaults& Defaults, const FURL* Base, std::wstring_view Address, ETravelType Travel);

    bool IsInternal(const UrlDefaults& Defaults) const;
    bool IsLocalInternal(const UrlDefaults& Defaults) const;
    std::wstring String(const UrlDefaults& Defaults, bool FullyQualified = false) const;
    bool operator==(const FURL& Other) const;
    friend Core::FMemoryReader& operator<<(Core::FMemoryReader& Ar, FURL& Url);

    void LoadURLConfig(const Core::FConfigFile& Config, std::u16string_view Section);
    void AddOption(std::wstring_view Option);
    bool HasOption(std::wstring_view Match) const;
    std::wstring_view GetOption(std::wstring_view Match, std::wstring_view Default = {}) const;

    std::wstring Protocol;
    std::wstring Host;
    std::int32_t Port;
    std::wstring Map;
    std::vector<std::wstring> Op;
    std::wstring Portal;
    bool Valid = true;
};
}
