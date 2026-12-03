#pragma once

#include "UnObj.h"

#include <array>

namespace UE3::Core
{
class ObjectHash
{
public:
    ObjectHash() = default;
    ObjectHash(const ObjectHash&) = delete;
    ObjectHash& operator=(const ObjectHash&) = delete;

    void HashObject(UObject& Object) noexcept;
    void UnhashObject(UObject& Object) noexcept;
    UObject* StaticFindObjectFastInternal(const UClass* Class, const UObject* Outer, FName Name,
        bool ExactClass, bool AnyPackage, std::uint64_t ExcludeFlags) const noexcept;

private:
    static constexpr std::size_t BucketCount = 8192;

    std::array<UObject*, BucketCount> NameBuckets{};
    std::array<UObject*, BucketCount> OuterBuckets{};
};
}
