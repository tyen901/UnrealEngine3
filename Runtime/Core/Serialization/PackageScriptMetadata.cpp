#include "PackageScriptMetadata.h"

#include "PackageFieldReader.h"

#include <stdexcept>

namespace UE3::Core
{
namespace
{
PackageState ReadState(const RetailPackage& Package, FMemoryReader& Reader)
{
    PackageState Result{Reader.Read<std::uint64_t>(), Reader.Read<std::uint64_t>(), Reader.Read<std::uint16_t>(), Reader.Read<std::uint32_t>(), {}};
    const auto Count = Reader.ReadArrayCount(12);
    Result.Functions.reserve(Count);
    for (std::size_t Index = 0; Index < Count; ++Index)
        Result.Functions.push_back({Detail::ReadFieldName(Package, Reader), Reader.Read<std::int32_t>()});
    return Result;
}

PackageFunction ReadFunction(const RetailPackage& Package, FMemoryReader& Reader)
{
    constexpr std::uint32_t Net = 0x40;
    PackageFunction Result{Reader.Read<std::uint16_t>(), Reader.Read<std::uint8_t>(), Reader.Read<std::uint32_t>(), std::nullopt, {}};
    if (Result.FunctionFlags & Net)
        Result.ReplicationOffset = Reader.Read<std::uint16_t>();
    Result.FriendlyName = Detail::ReadFieldName(Package, Reader);
    return Result;
}
}

std::optional<PackageScriptMetadata> ReadRetailScriptMetadata(const RetailPackage& Package,
    std::size_t ExportIndex)
{
    const auto Name = Package.ExportClassName(ExportIndex);
    const bool IsClass = Name == u"Class";
    if (!IsClass && Name != u"Function" && Name != u"State" && Name != u"ScriptStruct")
        return std::nullopt;

    FMemoryReader Reader(Package.SerialData(ExportIndex), true);
    PackageScriptMetadata Result{};
    auto& Struct = Result.Struct;
    Struct.NetIndex = Reader.Read<std::int32_t>();
    Struct.Field = Detail::ReadField(Package, Reader, !IsClass);
    Struct.ScriptText = Reader.Read<std::int32_t>();
    Struct.Children = Reader.Read<std::int32_t>();
    Struct.CppText = Reader.Read<std::int32_t>();
    Struct.Line = Reader.Read<std::int32_t>();
    Struct.TextPosition = Reader.Read<std::int32_t>();
    Struct.Script = Reader.TakeBytes(Reader.ReadArrayCount(1));

    if (Name == u"Function")
        Result.Type = ReadFunction(Package, Reader);
    else if (Name == u"State")
        Result.Type = ReadState(Package, Reader);
    else if (IsClass)
    {
        PackageClass Class{};
        Class.State = ReadState(Package, Reader);
        Class.ClassFlags = Reader.Read<std::uint32_t>();
        Class.SerializedClassByte = Reader.Read<std::uint8_t>();
        Class.WithinClass = Reader.Read<std::int32_t>();
        Class.ConfigName = Detail::ReadFieldName(Package, Reader);
        const auto ReadNames = [&](std::vector<PackageNameRef>& Names)
        {
            const auto Count = Reader.ReadArrayCount(8);
            Names.reserve(Count);
            for (std::size_t Index = 0; Index < Count; ++Index)
                Names.push_back(Detail::ReadFieldName(Package, Reader));
        };
        ReadNames(Class.HiddenCategories);

        const auto Components = Reader.ReadArrayCount(12);
        Class.ComponentTemplates.reserve(Components);
        for (std::size_t Index = 0; Index < Components; ++Index)
            Class.ComponentTemplates.push_back({Detail::ReadFieldName(Package, Reader), Reader.Read<std::int32_t>()});

        const auto Interfaces = Reader.ReadArrayCount(8);
        Class.Interfaces.reserve(Interfaces);
        for (std::size_t Index = 0; Index < Interfaces; ++Index)
            Class.Interfaces.push_back({Reader.Read<std::int32_t>(), Reader.Read<std::int32_t>()});

        ReadNames(Class.ExpandedCategories);
        Class.ClassDefaultObject = Reader.Read<std::int32_t>();
        Result.Type = std::move(Class);
    }
    else
    {
        const auto Flags = Reader.Read<std::uint32_t>();
        const auto Payload = Reader.TakeBytes(Reader.Remaining());
        auto Defaults = ReadRetailPropertyList(Package, Payload);
        if (Defaults.SerializedSize != Payload.size())
            throw std::runtime_error("Trailing bytes in retail script struct defaults");
        Result.Type = PackageScriptStruct{Flags, std::move(Defaults)};
    }

    if (Reader.Remaining() != 0)
        throw std::runtime_error("Trailing bytes in retail script metadata");
    return Result;
}
}
