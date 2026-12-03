#include "LaunchCommandLine.h"

#include <algorithm>
#include <cwchar>
#include <cstdlib>
#include <limits>
#include <string>

namespace UE3::Launch
{
namespace
{
wchar_t FoldAscii(wchar_t Char)
{
    return Char >= L'a' && Char <= L'z' ? Char - (L'a' - L'A') : Char;
}

bool IsAsciiAlphanumeric(wchar_t Char)
{
    const auto Upper = FoldAscii(Char);
    return (Upper >= L'A' && Upper <= L'Z') || (Char >= L'0' && Char <= L'9');
}

std::size_t FindCommandKey(std::wstring_view Args, std::wstring_view Key, std::size_t Start)
{
    for (auto Pos = Start; Pos <= Args.size() && Key.size() <= Args.size() - Pos; ++Pos)
    {
        if (Pos != Start && IsAsciiAlphanumeric(Args[Pos - 1]))
            continue;

        std::size_t Matched = 0;
        while (Matched < Key.size() && FoldAscii(Args[Pos + Matched]) == Key[Matched])
            ++Matched;
        if (Matched == Key.size())
            return Pos;
    }
    return Args.npos;
}

bool IsTokenSpace(wchar_t Char)
{
    return Char == L' ' || Char == L'\t';
}
}

bool HasCommandLineSwitch(std::wstring_view Args, std::wstring_view Switch)
{
    for (auto Match = FindCommandKey(Args, Switch, 1); Match != Args.npos;
         Match = FindCommandKey(Args, Switch, Match + 1))
    {
        const auto End = Match + Switch.size();
        const auto Prefix = Args[Match - 1];
        if ((Prefix == L'-' || Prefix == L'/') && (End == Args.size() || IsTokenSpace(Args[End])))
            return true;
    }
    return false;
}

std::optional<std::wstring_view> ReadCommandLineValue(std::wstring_view Args, std::wstring_view Key)
{
    const auto Offset = FindCommandKey(Args, Key, 0);
    if (Offset == Args.npos)
        return std::nullopt;

    auto Value = Args.substr(Offset + Key.size());
    const bool Quoted = Value.starts_with(L'"');
    if (Quoted)
        Value.remove_prefix(1);
    const auto End = Quoted ? Value.find(L'"') : Value.find_first_of(L" \r\n\t,");
    return Value.substr(0, End);
}

bool ReadCommandLineInteger(std::wstring_view Args, std::wstring_view Key, std::int32_t& Value)
{
    const auto KeyOffset = FindCommandKey(Args, Key, 0);
    if (KeyOffset == Args.npos)
        return false;
    const std::wstring Tail(Args.substr(KeyOffset + Key.size()));
#ifdef _WIN32
    Value = ::_wtoi(Tail.c_str());
#else
    Value = static_cast<std::int32_t>(std::clamp(std::wcstol(Tail.c_str(), nullptr, 10),
        static_cast<long>(std::numeric_limits<std::int32_t>::min()),
        static_cast<long>(std::numeric_limits<std::int32_t>::max())));
#endif
    return true;
}

std::wstring_view ConsumeCommandLineToken(std::wstring_view& Args) noexcept
{
    const auto Start = Args.find_first_not_of(L" \t");
    if (Start == Args.npos)
    {
        Args = {};
        return {};
    }
    Args.remove_prefix(Start);

    const bool Quoted = Args.front() == L'"';
    if (Quoted)
        Args.remove_prefix(1);
    const auto End = Quoted ? Args.find(L'"') : Args.find_first_of(L" \t");
    const auto Token = Args.substr(0, End);
    Args.remove_prefix(Token.size());
    if (Quoted && !Args.empty())
        Args.remove_prefix(1);
    return Token;
}

std::wstring_view FirstStartupToken(std::wstring_view Args) noexcept
{
    constexpr std::size_t StartupTokenCapacity = 4096;
    return ConsumeCommandLineToken(Args).substr(0, StartupTokenCapacity - 1);
}

std::wstring_view RemoveExecutableName(std::wstring_view Line) noexcept
{
    if (Line.starts_with(L'"'))
    {
        const auto EndQuote = Line.find(L'"', 1);
        if (EndQuote == Line.npos)
            return {};
        Line.remove_prefix(EndQuote + 1);
    }

    const auto Space = Line.find(L' ');
    if (Space == Line.npos)
        return {};
    const auto FirstArgument = Line.find_first_not_of(L' ', Space);
    return FirstArgument == Line.npos ? std::wstring_view{} : Line.substr(FirstArgument);
}

LaunchSwitches ReadPreInitSwitches(std::wstring_view Args, bool SeekFreePackageMap)
{
    return {SeekFreePackageMap || HasCommandLineSwitch(Args, L"SEEKFREEPACKAGEMAP"), HasCommandLineSwitch(Args, L"COOKFORDEMO"),
            HasCommandLineSwitch(Args, L"FORCELOGFLUSH"), HasCommandLineSwitch(Args, L"BIASCOMPRESSIONFORSIZE"), HasCommandLineSwitch(Args, L"NOWRITE")};
}

bool UsesWxWindows(std::wstring_view Args, bool IsEditor)
{
    return IsEditor || HasCommandLineSwitch(Args, L"WXWINDOWS") || HasCommandLineSwitch(Args, L"REMOTECONTROL");
}

std::wstring_view GetSplashBitmap(std::wstring_view Args, bool IsEditor)
{
    if (HasCommandLineSwitch(Args, L"NOSPLASH"))
        return {};
    return IsEditor ? L"PC\\EdSplash.bmp" : L"PC\\Splash.bmp";
}
}
