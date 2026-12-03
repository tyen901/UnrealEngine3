#ifdef _WIN32

#include "WindowsNameText.h"

#pragma pack(push,8)
#include <windows.h>
#pragma pack(pop)
#include <stdexcept>
#include <wchar.h>

namespace UE3::Core
{
std::wstring WindowsNameText::WidenAnsi(const char* Text)
{
    const int Size = ::MultiByteToWideChar(CP_ACP, 0, Text, -1, nullptr, 0);
    if (!Size)
        throw std::invalid_argument("Invalid ANSI name");
    std::wstring Result(Size, L'\0');
    if (!::MultiByteToWideChar(CP_ACP, 0, Text, -1, Result.data(), Size))
        throw std::invalid_argument("Invalid ANSI name");
    Result.pop_back();
    return Result;
}

bool WindowsNameText::EqualInsensitive(std::u16string_view A, std::u16string_view B) const
{
    const std::wstring Left(A.begin(), A.end());
    const std::wstring Right(B.begin(), B.end());
    return ::_wcsicmp(Left.c_str(), Right.c_str()) == 0;
}

std::int32_t WindowsNameText::Decimal(std::u16string_view Digits) const
{
    const std::wstring Value(Digits.begin(), Digits.end());
    return ::_wtoi(Value.c_str());
}
}

#endif
