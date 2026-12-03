#pragma once

#include "UnName.h"

#include <memory>

namespace UE3::Core
{
class UClass;
class PackageClassObjects;
class ObjectHash;
class ScriptStateFrame;

class UObject
{
public:
    UObject(FName Name, UObject* Outer, const UClass* Class, std::uint64_t Flags = 0) noexcept;
    virtual ~UObject();

    ScriptStateFrame* GetStateFrame() const noexcept { return StateFrame.get(); }
    void SetStateFrame(std::unique_ptr<ScriptStateFrame> Frame) noexcept;
    UObject(const UObject&) = delete;
    UObject& operator=(const UObject&) = delete;

    FName GetFName() const noexcept { return Name; }
    UObject* GetOuter() const noexcept { return Outer; }
    const UClass* GetClass() const noexcept { return Class; }
    std::uint64_t GetFlags() const noexcept { return Flags; }
    bool IsA(const UClass* Base) const noexcept;

private:
    friend class PackageClassObjects;
    friend class ObjectHash;

    UObject* HashNext = nullptr;
    UObject* HashOuterNext = nullptr;
    FName Name{};
    UObject* Outer;
    const UClass* Class;
    std::uint64_t Flags;
    std::unique_ptr<ScriptStateFrame> StateFrame;
};

class UClass : public UObject
{
public:
    const UClass* GetSuperClass() const noexcept { return SuperClass; }
    std::uint32_t GetClassFlags() const noexcept { return ClassFlags; }

private:
    friend class PackageClassObjects;
    UClass(FName Name, UObject* Outer, std::uint64_t Flags, std::uint32_t ClassFlags) noexcept
        : UObject(Name, Outer, nullptr, Flags), ClassFlags(ClassFlags) {}

    std::uint32_t ClassFlags;
    const UClass* SuperClass = nullptr;
};
}
