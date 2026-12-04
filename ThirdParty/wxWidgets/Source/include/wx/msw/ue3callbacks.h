// Faithful stock UnrealEd integration, 2026-12-04.
// Distributed under the wxWindows Library Licence.

#ifndef _WX_MSW_UE3CALLBACKS_H_
#define _WX_MSW_UE3CALLBACKS_H_

#include "wx/defs.h"
#include "wx/msw/wrapwin.h"

class wxUnrealCallbacks
{
public:
    virtual ~wxUnrealCallbacks() {}
    virtual bool IsUnrealWindowHandle(HWND window) const = 0;
    virtual bool IsRequestingExit() const = 0;
    virtual void SetRequestingExit(bool requested) = 0;
    virtual int WndProcExceptionFilter(LPEXCEPTION_POINTERS exception) = 0;
    virtual void WndProcUnhandledExceptionCallback() = 0;
};

WXDLLIMPEXP_CORE void SetUnrealCallbacks(wxUnrealCallbacks* callbacks);
WXDLLIMPEXP_CORE wxUnrealCallbacks* GetUnrealCallbacks();

#endif
