#pragma once

namespace UE3::Launch
{
void InitializeDesktopEditorServices();
void ConstructDesktopEditorEngine();
INT RunDesktopEditorApplication(HINSTANCE Instance, HINSTANCE PreviousInstance, INT ShowCommand,
	INT (*CreateMiniDump)(LPEXCEPTION_POINTERS), void (*ShutdownAfterError)());
void ShutdownDesktopEditorApplicationAfterError();
}
