#pragma once

namespace UE3::Core::Detail
{
constexpr char16_t FoldPackageNameCharacter(char16_t Value) noexcept
{
    return Value >= u'A' && Value <= u'Z' ?
        static_cast<char16_t>(Value + (u'a' - u'A')) : Value;
}
}
