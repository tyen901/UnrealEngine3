#include "PackageClassConfig.h"

#include "UnConfig.h"

#include <algorithm>
#include <bit>
#include <cwchar>
#include <cwctype>
#include <limits>
#include <stdexcept>

namespace UE3::Core::Detail
{
namespace
{
std::int32_t ReadConfigInt(const std::wstring& Text)
{
    const auto* Start = Text.c_str();
    while (std::iswspace(*Start))
        ++Start;
    const bool Negative = *Start == L'-';
    if (Negative || *Start == L'+')
        ++Start;
    if (*Start < L'0' || *Start > L'9')
        return 0;
    constexpr auto Max = std::numeric_limits<std::uint32_t>::max();
    const auto Magnitude = std::wcstoull(Start, nullptr, 0);
    const std::uint32_t Bits = Magnitude > Max ? Max :
        Negative ? 0u - static_cast<std::uint32_t>(Magnitude) : static_cast<std::uint32_t>(Magnitude);
    return std::bit_cast<std::int32_t>(Bits);
}

bool StartsFloat(std::u16string_view Text)
{
    if (Text.empty())
        return false;
    const auto First = Text.front();
    return First == u'+' || First == u'-' || First == u'.' || (First >= u'0' && First <= u'9');
}
}

const FConfigFile* FindClassConfig(std::span<const PackageClassConfigSource> Configs, FName Family)
{
    const auto Found = std::ranges::find(Configs, Family, &PackageClassConfigSource::Family);
    return Found != Configs.end() ? &Found->File : nullptr;
}

std::optional<ScriptScalarValue> ReadClassConfigScalar(ScriptPropertyType Type, std::u16string_view Text)
{
    switch (Type)
    {
    case ScriptPropertyType::Int:
        return ReadConfigInt(std::wstring(Text.begin(), Text.end()));
    case ScriptPropertyType::Float:
        if (!StartsFloat(Text))
            return std::nullopt;
        return static_cast<float>(std::wcstod(std::wstring(Text.begin(), Text.end()).c_str(), nullptr));
    case ScriptPropertyType::Byte:
    case ScriptPropertyType::Bool:
    case ScriptPropertyType::Object:
        throw std::runtime_error("Retail config text importer for this property type is not linked");
    }
    throw std::runtime_error("Invalid retail config property type");
}
}
