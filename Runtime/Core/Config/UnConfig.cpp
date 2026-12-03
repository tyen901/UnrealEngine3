#include "UnConfig.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cwchar>
#include <fstream>
#include <stdexcept>
#include <utility>


namespace UE3::Core
{
namespace
{
bool IsIniSpace(char16_t Ch)
{
    return Ch == u' ' || Ch == u'\t';
}

void TrimTail(std::u16string_view& Value)
{
    while (!Value.empty() && IsIniSpace(Value.back()))
        Value.remove_suffix(1);
}

std::u16string_view Trim(std::u16string_view Value)
{
    while (!Value.empty() && IsIniSpace(Value.front()))
        Value.remove_prefix(1);
    TrimTail(Value);
    return Value;
}

std::u16string ReplaceGame(std::u16string_view Source, std::u16string_view GameName)
{
    std::u16string Result(Source);
    constexpr std::u16string_view Tag = u"%GAME%";
    for (auto At = Result.find(Tag); At != Result.npos; At = Result.find(Tag, At + GameName.size()))
        Result.replace(At, Tag.size(), GameName);
    return Result;
}

unsigned HexDigit(char16_t Ch)
{
    if (Ch >= u'0' && Ch <= u'9')
        return Ch - u'0';
    if (Ch >= u'a' && Ch <= u'f')
        return Ch - u'a' + 10;
    if (Ch >= u'A' && Ch <= u'F')
        return Ch - u'A' + 10;
    return 0;
}

std::u16string ParseValue(std::u16string_view Value, bool Combining)
{
    if (!Value.starts_with(u'"'))
        return std::u16string(Value);

    if (Combining)
        Value.remove_prefix(1);
    else if (Value.size() > 1 && Value.ends_with(u'"'))
    {
        Value.remove_prefix(1);
        Value.remove_suffix(1);
    }

    std::u16string Parsed;
    for (std::size_t Index = 0; Index < Value.size(); ++Index)
    {
        const auto Ch = Value[Index];
        if (Combining && Ch == u'"')
            break;

        if (Ch != u'\\')
        {
            Parsed.push_back(Ch);
            continue;
        }
        if (++Index == Value.size())
            break;

        const auto Escape = Value[Index];
        if (Escape == u'\\' || Escape == u'"')
            Parsed.push_back(Escape);
        else if (Escape == u'n')
            Parsed.push_back(u'\n');
        else if (Index + 1 < Value.size())
        {
            Parsed.push_back(static_cast<char16_t>(HexDigit(Escape) * 16 + HexDigit(Value[Index + 1])));
            ++Index;
        }
    }
    return Parsed;
}

std::u16string_view NextLine(std::u16string_view& Source)
{
    const auto End = Source.find_first_of(u"\r\n");
    const auto Line = Source.substr(0, End);
    Source.remove_prefix(Line.size());
    const auto NextLine = Source.find_first_not_of(u"\r\n");
    Source.remove_prefix(NextLine == Source.npos ? Source.size() : NextLine);
    return Line;
}

std::filesystem::path ConfigPath(std::u16string Text)
{
#ifndef _WIN32
    std::ranges::replace(Text, u'\\', u'/');
#endif
    return std::filesystem::path(std::move(Text));
}

std::u16string DecodeConfigText(std::span<const std::uint8_t> Bytes)
{
    std::u16string Result;
    const bool HasWordPairs = Bytes.size() >= 2 && (Bytes.size() % 2) == 0;
    const bool LittleEndian = HasWordPairs && Bytes[0] == 0xff && Bytes[1] == 0xfe;
    const bool BigEndian = HasWordPairs && Bytes[0] == 0xfe && Bytes[1] == 0xff;
    if (LittleEndian || BigEndian)
    {
        Result.reserve((Bytes.size() - 2) / 2);
        for (std::size_t Pos = 2; Pos < Bytes.size(); Pos += 2)
        {
            const auto Low = Bytes[Pos + (BigEndian ? 1 : 0)];
            const auto High = Bytes[Pos + (BigEndian ? 0 : 1)];
            Result.push_back(static_cast<char16_t>(Low | (High << 8)));
        }
    }
    else if (!Bytes.empty())
    {
        Result.assign(Bytes.begin(), Bytes.end());
    }

    if (const auto Null = Result.find(u'\0'); Null != Result.npos)
        Result.resize(Null);
    return Result;
}

std::u16string ReadConfigText(const std::filesystem::path& Path)
{
    std::ifstream File(Path, std::ios::binary | std::ios::ate);
    if (!File)
        throw std::runtime_error("Cannot open retail config: " + Path.string());
    const auto Count = File.tellg();
    if (Count < 0)
        throw std::runtime_error("Cannot size retail config: " + Path.string());

    std::vector<std::uint8_t> Bytes(static_cast<std::size_t>(Count));
    File.seekg(0);
    if (!Bytes.empty() && !File.read(reinterpret_cast<char*>(Bytes.data()), static_cast<std::streamsize>(Bytes.size())))
        throw std::runtime_error("Cannot read retail config: " + Path.string());
    return DecodeConfigText(Bytes);
}
}

const std::u16string* ConfigSection::Find(std::u16string_view Key, const NameText& Text) const
{
    const auto Found = std::ranges::find_if(Pairs.rbegin(), Pairs.rend(), [&](const auto& Pair)
    {
        return Text.EqualInsensitive(Pair.Key, Key);
    });
    return Found == Pairs.rend() ? nullptr : &Found->Value;
}

const ConfigSection* FConfigFile::FindSection(std::u16string_view Name) const
{
    const auto Found = std::ranges::find_if(Sections, [&](const auto& Section) { return Text.EqualInsensitive(Section.Name, Name); });
    return Found == Sections.end() ? nullptr : &Found->Config;
}

ConfigSection& FConfigFile::FindOrAddSection(std::u16string_view Name)
{
    const auto Found = std::ranges::find_if(Sections, [&](const auto& Section) { return Text.EqualInsensitive(Section.Name, Name); });
    if (Found != Sections.end())
        return Found->Config;
    return Sections.emplace_back(Section{std::u16string(Name), {}}).Config;
}

const std::u16string* FConfigFile::FindString(std::u16string_view Section, std::u16string_view Key) const
{
    if (const auto* Values = FindSection(Section))
        return Values->Find(Key, Text);
    return nullptr;
}

void FConfigFile::Read(std::u16string_view Source, std::u16string_view GameName)
{
    Sections.clear();
    Apply(Source, GameName, false);
}

void FConfigFile::Combine(std::u16string_view Source, std::u16string_view GameName)
{
    Apply(Source, GameName, true);
}

void FConfigFile::Apply(std::u16string_view Source, std::u16string_view GameName, bool Combining)
{
    const auto Expanded = ReplaceGame(Source, GameName);
    std::u16string_view Cursor(Expanded);
    ConfigSection* Current = nullptr;
    while (!Cursor.empty())
    {
        const auto Property = NextLine(Cursor);
        if (Property.starts_with(u'[') && Property.ends_with(u']'))
        {
            Current = &FindOrAddSection(Property.substr(1, Property.size() - 2));
            continue;
        }
        if (!Current || Property.empty() || Property.front() == u';')
            continue;

        const auto Equal = Property.find(u'=');
        if (Equal == Property.npos)
            continue;
        auto Key = Trim(Property.substr(0, Equal));
        if (Key.empty())
            continue;
        const auto Value = ParseValue(Trim(Property.substr(Equal + 1)), Combining);
        char16_t Operator = 0;
        if (Combining && std::u16string_view(u"+-.!").find(Key.front()) != Key.npos)
        {
            Operator = Key.front();
            Key.remove_prefix(1);
        }
        auto& Pairs = Current->Pairs;
        const auto SameKey = [&](const auto& Pair) { return Text.EqualInsensitive(Pair.Key, Key); };
        const auto SamePair = [&](const auto& Pair) { return SameKey(Pair) && Text.EqualInsensitive(Pair.Value, Value); };
        if (Operator == u'!')
            std::erase_if(Pairs, SameKey);
        else if (Operator == u'-')
            std::erase_if(Pairs, SamePair);
        else if (Operator == u'+')
        {
            if (!std::ranges::any_of(Pairs, SamePair))
                Pairs.push_back({std::u16string(Key), Value});
        }
        else if (!Combining || Operator == u'.')
            Pairs.push_back({std::u16string(Key), Value});
        else
        {
            const auto Found = std::ranges::find_if(Pairs.rbegin(), Pairs.rend(), SameKey);
            if (Found != Pairs.rend())
                Found->Value = Value;
            else
                Pairs.push_back({std::u16string(Key), Value});
        }
    }
}

ConfigIniPaths MakeEngineIniPaths(const std::filesystem::path& GameConfigDirectory, std::u16string_view GameName)
{
    return {GameConfigDirectory / "DefaultEngine.ini",
        GameConfigDirectory / ConfigPath(std::u16string(GameName) + u"Engine.ini")};
}

void FConfigFile::SetString(std::u16string_view Section, std::u16string_view Key, std::u16string_view Value)
{
    auto& Rows = FindOrAddSection(Section).Pairs;
    const auto Found = std::ranges::find_if(Rows.rbegin(), Rows.rend(), [&](const auto& Row)
    {
        return Text.EqualInsensitive(Row.Key, Key);
    });
    if (Found != Rows.rend())
        Found->Value = Value;
    else
        Rows.push_back({std::u16string(Key), std::u16string(Value)});
}

bool FConfigFile::WriteGenerated(const std::filesystem::path& Filename) const
{
    std::u16string Output;
    for (const auto& Section : Sections)
    {
        Output += u'[';
        Output += Section.Name;
        Output += u"]\r\n";
        for (const auto& Entry : Section.Config.Entries())
        {
            const bool Quote = Entry.Value.starts_with(u' ');
            Output += Entry.Key;
            Output += u'=';
            if (Quote)
                Output += u'"';
            Output += Entry.Value;
            if (Quote)
                Output += u'"';
            Output += u"\r\n";
        }
        Output += u"\r\n";
    }

    if (Output.empty())
        return true;

    std::ofstream Stream(Filename, std::ios::binary | std::ios::trunc);
    const bool Wide = std::ranges::any_of(Output, [](char16_t Ch) { return Ch > 0x7f; });
    if (Wide)
    {
        Stream.put(static_cast<char>(0xff));
        Stream.put(static_cast<char>(0xfe));
    }
    for (const auto Ch : Output)
    {
        Stream.put(static_cast<char>(Ch & 0xff));
        if (Wide)
            Stream.put(static_cast<char>(Ch >> 8));
    }
    Stream.close();
    return static_cast<bool>(Stream);
}

namespace
{
constexpr std::u16string_view IniVersion = u"IniVersion";

std::u16string OrdinalKey(std::size_t Ordinal)
{
    const auto Digits = std::to_string(Ordinal);
    return std::u16string(Digits.begin(), Digits.end());
}

double FileTimestamp(const std::filesystem::path& Path)
{
    std::error_code Error;
    const auto Modified = std::filesystem::last_write_time(Path, Error);
    if (Error)
        return -1.0;

    using namespace std::chrono;
    const auto SystemTime = [](auto FileTime) {
        if constexpr (requires { clock_cast<system_clock>(FileTime); })
        {
            return clock_cast<system_clock>(FileTime);
        }
        else
        {
            return decltype(FileTime)::clock::to_sys(FileTime);
        }
    }(Modified);
    return static_cast<double>(floor<seconds>(SystemTime).time_since_epoch().count());
}

std::u16string FormatTimestamp(double Timestamp)
{
    std::array<wchar_t, 64> Buffer{};
    const auto Size = std::swprintf(Buffer.data(), Buffer.size(), L"%f", Timestamp);
    if (Size < 0)
        throw std::runtime_error("Cannot format a retail config timestamp");
    return std::u16string(Buffer.begin(), Buffer.begin() + Size);
}

double ReadTimestamp(const std::u16string* Value)
{
    if (!Value)
        return 0.0;
    const std::wstring Wide(Value->begin(), Value->end());
    return std::wcstod(Wide.c_str(), nullptr);
}

bool TimestampsDiffer(const FConfigFile& Default, const FConfigFile& Generated)
{
    for (std::size_t Index = 0;; ++Index)
    {
        const auto Key = OrdinalKey(Index);
        const auto* Expected = Default.FindString(IniVersion, Key);
        const auto* Actual = Generated.FindString(IniVersion, Key);
        if (ReadTimestamp(Expected) != ReadTimestamp(Actual))
            return true;
        if (!Expected)
            return false;
    }
}

FConfigFile ReadHierarchy(const std::filesystem::path& BaseDirectory, const std::filesystem::path& FirstFile,
    const NameText& Text, std::u16string_view GameName, bool StampSources)
{
    auto Path = (BaseDirectory / FirstFile).lexically_normal();
    std::error_code Error;
    const auto Size = std::filesystem::file_size(Path, Error);
    if (Error || Size == 0)
        return FConfigFile(Text);

    std::vector<std::filesystem::path> Visited;
    std::vector<std::u16string> Layers;
    for (;;)
    {
        if (std::ranges::find(Visited, Path) != Visited.end())
            throw std::runtime_error("Cyclic retail BasedOn config chain: " + Path.string());
        Visited.push_back(Path);
        Layers.push_back(ReadConfigText(Path));
        FConfigFile Layer(Text);
        Layer.Read(Layers.back(), GameName);
        const auto* Parent = Layer.FindString(u"Configuration", u"BasedOn");
        if (!Parent)
            break;

        Path = (BaseDirectory / ConfigPath(*Parent)).lexically_normal();
    }

    FConfigFile Result(Text);
    Result.Read(Layers.back(), GameName);
    for (auto It = Layers.rbegin() + 1; It != Layers.rend(); ++It)
        Result.Combine(*It, GameName);
    if (StampSources)
    {
        std::size_t Ordinal = 0;
        for (auto It = Visited.rbegin(); It != Visited.rend(); ++It, ++Ordinal)
            Result.SetString(IniVersion, OrdinalKey(Ordinal), FormatTimestamp(FileTimestamp(*It)));
    }
    return Result;
}
}

FConfigFile LoadConfigHierarchy(const std::filesystem::path& BaseDirectory, const std::filesystem::path& DefaultFile,
    const NameText& Text, std::u16string_view GameName)
{
    return ReadHierarchy(BaseDirectory, DefaultFile, Text, GameName, false);
}

const FConfigFile& FConfigCacheIni::BootstrapFile(const std::filesystem::path& BaseDirectory, ConfigIniPaths Paths,
    std::u16string_view GameName, ConfigFileKind Kind, bool NoWrite)
{
    auto File = (BaseDirectory / Paths.Generated).lexically_normal();
    if (const auto Found = Files.find(File); Found != Files.end())
        return Found->second;

    auto Defaults = ReadHierarchy(BaseDirectory, Paths.Default, Text, GameName, true);
    const auto Generated = ReadHierarchy(BaseDirectory, File, Text, GameName, false);
    if (TimestampsDiffer(Defaults, Generated) && !NoWrite && Kind != ConfigFileKind::Other)
        Defaults.WriteGenerated(File);

    return Files.emplace(std::move(File), std::move(Defaults)).first->second;
}

void FConfigCacheIni::BootstrapEngine(const std::filesystem::path& BaseDirectory, ConfigIniPaths Paths,
    std::u16string_view GameName, bool NoWrite)
{
    BootstrapFile(BaseDirectory, Paths, GameName, ConfigFileKind::Engine, NoWrite);
    EngineIni = (BaseDirectory / Paths.Generated).lexically_normal();
}

const FConfigFile* FConfigCacheIni::FindFile(const std::filesystem::path& Filename) const
{
    const auto Found = Files.find(Filename.lexically_normal());
    return Found == Files.end() ? nullptr : &Found->second;
}

const FConfigFile& FConfigCacheIni::Engine() const
{
    return Files.at(EngineIni);
}
}
