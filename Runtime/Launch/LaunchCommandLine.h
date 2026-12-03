#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace UE3::Launch
{
bool HasCommandLineSwitch(std::wstring_view Arguments, std::wstring_view UppercaseName);
std::optional<std::wstring_view> ReadCommandLineValue(std::wstring_view Arguments, std::wstring_view UppercaseKey);
bool ReadCommandLineInteger(std::wstring_view Arguments, std::wstring_view UppercaseKey, std::int32_t& Value);
std::wstring_view ConsumeCommandLineToken(std::wstring_view& Arguments) noexcept;
std::wstring_view FirstStartupToken(std::wstring_view Arguments) noexcept;
std::wstring_view RemoveExecutableName(std::wstring_view ProcessCommandLine) noexcept;

struct LaunchSwitches
{
    bool SeekFreePackageMap;
    bool CookForDemo;
    bool ForceLogFlush;
    bool BiasCompressionForSize;
    bool NoWrite;
};

LaunchSwitches ReadPreInitSwitches(std::wstring_view Arguments, bool SeekFreePackageMap);
bool UsesWxWindows(std::wstring_view EngineCommandLine, bool IsEditor);
std::wstring_view GetSplashBitmap(std::wstring_view EngineCommandLine, bool IsEditor);
}
