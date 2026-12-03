# WinTab SDK headers

The three headers in `Include/` are unmodified
[Wacom WinTab SDK headers](https://github.com/Wacom-Developer/wacom-device-kit-windows/tree/8c8fe264697a2720c2679c046c0c016a18990a45/WintabSDK),
with filenames lowercased for the existing UE3 include paths. The copyright
and redistribution permission are in each header.

The stock editor loads the tablet driver's `Wintab32.dll` dynamically.
No tablet driver or DLL is required to build the editor. This SDK is not
used by the retail game target.
