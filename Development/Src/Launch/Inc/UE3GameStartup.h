#pragma once

namespace UE3::Launch::GameStartup
{
    extern const wchar_t GameName[];
    extern const wchar_t InstanceMutex[];
    extern const int GameIcon;
    extern const int EditorIcon;

    void InitializeNativeRegistrants();
}
