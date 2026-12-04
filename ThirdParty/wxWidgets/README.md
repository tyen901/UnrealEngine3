# wxWidgets

[wxWidgets 2.8.9](https://github.com/wxWidgets/wxWidgets/tree/11b1694b60007dca517db51c89f9e71c015bf658),
from the official release archive (SHA-256
`47cc799469c00fd86408a3805416385a4acb749107ef3d228533d17222d15ec7`).

`Source/` contains the Win32 MSVC makefiles, their runtime modules and code
dependencies, public headers, source resource inputs, and upstream notices.
No compiled libraries, tools, samples, or unrelated platform source modules
are included. Upstream's [wxWindows licence](Source/docs/licence.txt) and
[GNU LGPL](Source/docs/lgpl.txt) are included along with the notices shipped
in the embedded dependency directories.

The stock editor installs its event-loop callbacks before `wxEntry`. They
advance the engine, leave native viewport messages for Windows to dispatch,
and route window-procedure exceptions to the engine crash handler. Standard wx
entry and nested modal event loops still use the normal dispatcher. The MSVC
makefiles build in the CMake binary tree, not in this source directory.
