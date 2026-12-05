#pragma once

#include <wx/msw/ue3callbacks.h>

bool IsUnrealWindowHandle(HWND Window);

class WxUnrealCallbacks : public wxUnrealCallbacks
{
public:
	WxUnrealCallbacks(INT (*Dump)(LPEXCEPTION_POINTERS), void (*Shutdown)())
		: Dump(Dump), Shutdown(Shutdown)
	{
	}

	bool IsUnrealWindowHandle(HWND Window) const override
	{
		return ::IsUnrealWindowHandle(Window);
	}

	bool IsRequestingExit() const override
	{
		return GIsRequestingExit != 0;
	}

	void SetRequestingExit(bool bRequestingExit) override
	{
		GIsRequestingExit = bRequestingExit;
	}

	INT WndProcExceptionFilter(LPEXCEPTION_POINTERS Exception) override
	{
		if (IsDebuggerPresent())
		{
			appDebugBreak();
			return EXCEPTION_CONTINUE_SEARCH;
		}
		return Dump(Exception);
	}

	void WndProcUnhandledExceptionCallback() override
	{
		GError->HandleError();
		Shutdown();
	}

private:
	INT (*Dump)(LPEXCEPTION_POINTERS);
	void (*Shutdown)();
};
