# EasyHook

Native [EasyHook](https://github.com/EasyHook/EasyHook/tree/16f641c8e2197b01095f548c94dcbe696a816a05)
DLL source subset. The upstream archive SHA-256 is
`d167fda8ea8e1d4b95f4261a6d657e3860feb6a4ad02b53eb33f843d11f1d0bf`.
The vendor [MIT license](Source/LICENSE) and the disassembler's [BSD notice](Source/DriverShared/Disassembler/udis86-LICENSE.txt)
are included. No examples, drivers, managed applications, certificates, or
prebuilt libraries are imported.

The checked-in native project uses the Windows SDK resource and COM headers.
It links Microsoft’s [Aux_ulib](https://learn.microsoft.com/en-us/windows/win32/api/aux_ulib/)
from the installed Win32 SDK rather than the upstream archive's old copies.
The Windows SDK 10.0.26100.0 package contains both `um/aux_ulib.h` and the
Win32 `um/x86/aux_ulib.lib`; no Microsoft SDK files are redistributed here.
