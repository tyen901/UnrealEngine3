#include "PackageScriptDeclaration.h"

#include "PackageFieldReader.h"

#include <stdexcept>

namespace UE3::Core
{
namespace
{
template <typename T, bool HasSecondReference = false>
PackageDeclaredType ReadType(FMemoryReader& Reader)
{
    if constexpr (HasSecondReference)
        return T{Reader.Read<std::int32_t>(), Reader.Read<std::int32_t>()};
    else
        return T{Reader.Read<std::int32_t>()};
}

template <PackagePrimitiveProperty Type>
PackageDeclaredType ReadPrimitive(FMemoryReader&)
{
    return Type;
}

using TypeReader = PackageDeclaredType (*)(FMemoryReader&);
struct PropertyReader
{
    std::u16string_view ClassName;
    TypeReader Read;
};

constexpr PropertyReader PropertyTypes[]{
    {u"BoolProperty", ReadPrimitive<PackagePrimitiveProperty::Bool>},
    {u"FloatProperty", ReadPrimitive<PackagePrimitiveProperty::Float>},
    {u"IntProperty", ReadPrimitive<PackagePrimitiveProperty::Int>},
    {u"StrProperty", ReadPrimitive<PackagePrimitiveProperty::String>},
    {u"NameProperty", ReadPrimitive<PackagePrimitiveProperty::Name>},
    {u"ByteProperty", ReadType<PackageByteDeclaration>},
    {u"ObjectProperty", ReadType<PackageObjectDeclaration>},
    {u"ComponentProperty", ReadType<PackageComponentDeclaration>},
    {u"ClassProperty", ReadType<PackageClassDeclaration, true>},
    {u"StructProperty", ReadType<PackageStructDeclaration>},
    {u"ArrayProperty", ReadType<PackageArrayDeclaration>},
    {u"MapProperty", ReadType<PackageMapDeclaration, true>},
    {u"InterfaceProperty", ReadType<PackageInterfaceDeclaration>},
    {u"DelegateProperty", ReadType<PackageDelegateDeclaration, true>}
};

TypeReader FindPropertyReader(std::u16string_view Name)
{
    for (const auto& Type : PropertyTypes)
        if (Type.ClassName == Name)
            return Type.Read;
    return nullptr;
}
}

std::optional<PackageScriptDeclaration> ReadRetailScriptDeclaration(const RetailPackage& Package,
    std::size_t ExportIndex)
{
    const auto Name = Package.ExportClassName(ExportIndex);
    const auto ReadPropertyType = FindPropertyReader(Name);
    if (ReadPropertyType == nullptr && Name != u"Enum" && Name != u"Const")
        return std::nullopt;

    FMemoryReader Reader(Package.SerialData(ExportIndex), true);
    PackageScriptDeclaration Result{};
    Result.NetIndex = Reader.Read<std::int32_t>();
    Result.Field = Detail::ReadField(Package, Reader, true);
    if (ReadPropertyType)
    {
        constexpr std::uint64_t Net = 0x20;
        PackagePropertyDeclaration Property{};
        Property.ArrayDimension = Reader.Read<std::int32_t>();
        if (Property.ArrayDimension < 1)
            throw std::runtime_error("Invalid retail script array dimension");
        Property.Flags = Reader.Read<std::uint64_t>();
        Property.Category = Detail::ReadFieldName(Package, Reader);
        Property.ArraySizeEnum = Reader.Read<std::int32_t>();
        if (Property.Flags & Net)
            Property.ReplicationOffset = Reader.Read<std::uint16_t>();
        Property.Type = ReadPropertyType(Reader);
        Result.Type = Property;
    }
    else if (Name == u"Enum")
    {
        PackageEnumDeclaration Enum;
        const auto Count = Reader.ReadArrayCount(8);
        Enum.Values.reserve(Count);
        for (std::size_t Index = 0; Index < Count; ++Index)
            Enum.Values.push_back(Detail::ReadFieldName(Package, Reader));
        Result.Type = std::move(Enum);
    }
    else
    {
        Result.Type = PackageConstantDeclaration{Reader.ReadString()};
    }

    if (Reader.Remaining() != 0)
        throw std::runtime_error("Trailing bytes in retail script declaration");
    return Result;
}
}
