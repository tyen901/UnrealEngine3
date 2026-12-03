#pragma once

#include "UnName.h"

namespace UE3::Core
{
class WindowsNameText final : public NameText
{
public:
    static std::wstring WidenAnsi(const char* Text);
    bool EqualInsensitive(std::u16string_view A, std::u16string_view B) const override;
    std::int32_t Decimal(std::u16string_view Digits) const override;
};
}
