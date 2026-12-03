#include "ObjectHash.h"

#include <limits>

namespace UE3::Core
{
namespace
{
std::uintptr_t GetObjectHash(FName Name) noexcept
{
    return static_cast<std::uint32_t>(Name.Index) ^ static_cast<std::uint32_t>(Name.Number);
}

std::uintptr_t GetObjectOuterHash(FName Name, const UObject* Outer) noexcept
{
    return GetObjectHash(Name) ^ reinterpret_cast<std::uintptr_t>(Outer);
}
}

void ObjectHash::HashObject(UObject& Object) noexcept
{
    auto& NameHead = NameBuckets[GetObjectHash(Object.Name) & (BucketCount - 1)];
    Object.HashNext = NameHead;
    NameHead = &Object;

    auto& OuterHead = OuterBuckets[GetObjectOuterHash(Object.Name, Object.Outer) & (BucketCount - 1)];
    Object.HashOuterNext = OuterHead;
    OuterHead = &Object;
}

void ObjectHash::UnhashObject(UObject& Object) noexcept
{
    const auto Remove = [&Object](UObject** Link, UObject* UObject::* Next)
    {
        for (; *Link; Link = &((*Link)->*Next))
            if (*Link == &Object)
            {
                *Link = Object.*Next;
                return;
            }
    };
    Remove(&NameBuckets[GetObjectHash(Object.Name) & (BucketCount - 1)], &UObject::HashNext);
    Remove(&OuterBuckets[GetObjectOuterHash(Object.Name, Object.Outer) & (BucketCount - 1)],
        &UObject::HashOuterNext);
}

UObject* ObjectHash::StaticFindObjectFastInternal(const UClass* Class, const UObject* Outer, FName Name,
    bool ExactClass, bool AnyPackage, std::uint64_t ExcludeFlags) const noexcept
{
    const auto Next = Outer ? &UObject::HashOuterNext : &UObject::HashNext;
    auto* Candidate = Outer ? OuterBuckets[GetObjectOuterHash(Name, Outer) & (BucketCount - 1)] :
        NameBuckets[GetObjectHash(Name) & (BucketCount - 1)];

    for (; Candidate; Candidate = Candidate->*Next)
        if (Candidate->GetFName() == Name && (Candidate->GetFlags() & ExcludeFlags) == 0 &&
            ExcludeFlags != std::numeric_limits<std::uint64_t>::max() && (Candidate->GetOuter() == Outer || (!Outer && AnyPackage)) &&
            (!Class || (ExactClass ? Candidate->GetClass() == Class : Candidate->IsA(Class))))
            return Candidate;
    return nullptr;
}
}
