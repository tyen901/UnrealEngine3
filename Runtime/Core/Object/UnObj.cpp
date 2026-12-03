#include "UnObj.h"
#include "ScriptStateFrame.h"

namespace UE3::Core
{
UObject::UObject(FName Name, UObject* Outer, const UClass* Class, std::uint64_t Flags) noexcept
    : Name(Name), Outer(Outer), Class(Class), Flags(Flags) {}

UObject::~UObject() = default;

void UObject::SetStateFrame(std::unique_ptr<ScriptStateFrame> Frame) noexcept
{
    constexpr std::uint64_t HasStack = 0x0200000000000000ull;
    StateFrame = std::move(Frame);
    if (StateFrame)
        Flags |= HasStack;
    else
        Flags &= ~HasStack;
}

bool UObject::IsA(const UClass* Base) const noexcept
{
    for (auto* Current = Class; Current; Current = Current->GetSuperClass())
        if (Current == Base)
            return true;
    return Base == nullptr;
}
}
