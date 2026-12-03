#include "PackagePropertyTags.h"

#include "UnArcMemory.h"

#include <stdexcept>

namespace UE3::Core
{
PackagePropertyList ReadRetailPropertyList(const RetailPackage& Package,
    std::span<const std::byte> Input)
{
    FMemoryReader Reader(Input, true);
    const auto& Names = Package.ObjectTables().Names;
    const auto ReadName = [&]()
    {
        PackageNameRef Ref{Reader.Read<std::int32_t>(), Reader.Read<std::int32_t>()};
        if (Ref.Index < 0 || static_cast<std::size_t>(Ref.Index) >= Names.size() || Ref.Number < 0)
            throw std::runtime_error("Invalid retail property name reference");
        return Ref;
    };
    const auto IsName = [&](PackageNameRef Ref, std::u16string_view Text)
    {
        return Ref.Number == 0 && Names[static_cast<std::size_t>(Ref.Index)].Text == Text;
    };

    PackagePropertyList List{};
    for (;;)
    {
        const auto Offset = Input.size() - Reader.Remaining();
        const auto Name = ReadName();
        if (IsName(Name, u"None"))
        {
            List.SerializedSize = Input.size() - Reader.Remaining();
            return List;
        }

        const auto Type = ReadName();
        const auto Size = Reader.Read<std::int32_t>();
        const auto ArrayIndex = Reader.Read<std::int32_t>();
        if (Size < 0 || ArrayIndex < 0)
            throw std::runtime_error("Negative retail property size or index");

        PackagePropertyTag Tag{Name, Type, ArrayIndex, Size, std::nullopt, std::nullopt, {}, Offset, 0};
        if (IsName(Type, u"StructProperty"))
            Tag.StructType = ReadName();
        Tag.PayloadOffset = Input.size() - Reader.Remaining();
        if (IsName(Type, u"BoolProperty"))
        {
            if (Size != 0)
                throw std::runtime_error("Invalid retail inline bool size");
            Tag.Boolean = Reader.Read<std::int32_t>() != 0;
        }
        else
        {
            Tag.Payload = Reader.TakeBytes(static_cast<std::size_t>(Size));
        }
        List.Tags.push_back(Tag);
    }
}

}
