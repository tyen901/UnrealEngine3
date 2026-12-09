#pragma once

namespace UE3::Launch
{
void GetDesktopEditorCallbacks(FCallbackEventObserver*& Events, FCallbackQueryDevice*& Queries);
FFeedbackContext* GetDesktopEditorFeedback();
void ConstructDesktopEditorEngine();
INT RunDesktopEditorApplication(HINSTANCE Instance, HINSTANCE PreviousInstance, INT ShowCommand,
	INT (*CreateMiniDump)(LPEXCEPTION_POINTERS), void (*ShutdownAfterError)());
void ShutdownDesktopEditorApplicationAfterError();
}
