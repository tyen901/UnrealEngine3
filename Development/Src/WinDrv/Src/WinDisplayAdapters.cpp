#include "EnginePrivate.h"

#include <cstddef>

UBOOL GUseToneMappingCPUReadback;

namespace
{
constexpr DWORD RenderGpuCountOperation = 0x00400134;
constexpr INT LegacyDriverEscape = 0x7306;
constexpr DWORD WddmDriverPrivateType = 0;
constexpr DWORD WddmDriverProtocol = 0x00010000;
constexpr DWORD WddmDriverCommand = 0x03000003;

struct FDriverGpuCountInput
{
	DWORD HeaderBytes = 0x10;
	DWORD Operation = RenderGpuCountOperation;
	DWORD Reserved0[2] = {};
	DWORD OutputDwordCount = 0x40;
	DWORD RequestCount = 1;
	DWORD Reserved1[14] = {};
};

struct FDriverGpuCountOutput
{
	DWORD OutputBytes = 0;
	DWORD ActiveGpuCount = 0;
	DWORD Reserved[78] = {};
};

struct FWddmGpuCountData
{
	DWORD HeaderBytes = 0x80;
	DWORD Protocol = WddmDriverProtocol;
	DWORD Command = WddmDriverCommand;
	DWORD Reserved[29] = {};
	DWORD InputBytes = sizeof(FDriverGpuCountInput);
	FDriverGpuCountInput Input;
	DWORD OutputCapacity = sizeof(FDriverGpuCountOutput);
	FDriverGpuCountOutput Output;
};

static_assert(sizeof(FDriverGpuCountInput) == 0x50);
static_assert(sizeof(FDriverGpuCountOutput) == 0x140);
static_assert(offsetof(FWddmGpuCountData, Input) == 0x84);
static_assert(offsetof(FWddmGpuCountData, Output) == 0xd8);
static_assert(sizeof(FWddmGpuCountData) == 0x218);

// Win32 D3DKMT records for dynamically bound Vista display-driver calls.
struct FOpenDisplayAdapter
{
	HDC DeviceContext;
	UINT Adapter;
	LUID AdapterLuid;
	UINT VidPnSourceId;
};

struct FDisplayDriverEscape
{
	UINT Adapter;
	UINT Device;
	UINT Type;
	UINT Flags;
	VOID* DriverData;
	UINT DriverDataBytes;
	UINT Context;
};

struct FCloseDisplayAdapter
{
	UINT Adapter;
};

static_assert(sizeof(FOpenDisplayAdapter) == 0x14);
static_assert(offsetof(FOpenDisplayAdapter, VidPnSourceId) == 0x10);
static_assert(sizeof(FDisplayDriverEscape) == 0x1c);
static_assert(offsetof(FDisplayDriverEscape, DriverData) == 0x10);
static_assert(sizeof(FCloseDisplayAdapter) == 0x4);

using FOpenDisplayAdapterProc = LONG (WINAPI*)(FOpenDisplayAdapter*);
using FDisplayDriverEscapeProc = LONG (WINAPI*)(const FDisplayDriverEscape*);
using FCloseDisplayAdapterProc = LONG (WINAPI*)(const FCloseDisplayAdapter*);

HDC OpenPrimaryDisplayDC()
{
	DISPLAY_DEVICEA Display = {};
	Display.cb = sizeof(Display);
	for (DWORD DeviceIndex = 0; ::EnumDisplayDevicesA(NULL, DeviceIndex, &Display, 0); ++DeviceIndex)
	{
		if (Display.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE)
			return ::CreateDCA(NULL, Display.DeviceName, NULL, NULL);
	}
	return NULL;
}

bool ReadWddmRenderGpuCount(DWORD& OutGpuCount)
{
	HMODULE Gdi = ::GetModuleHandleW(L"gdi32.dll");
	const auto OpenAdapter = reinterpret_cast<FOpenDisplayAdapterProc>(::GetProcAddress(Gdi, "D3DKMTOpenAdapterFromHdc"));
	const auto Escape = reinterpret_cast<FDisplayDriverEscapeProc>(::GetProcAddress(Gdi, "D3DKMTEscape"));
	const auto CloseAdapter = reinterpret_cast<FCloseDisplayAdapterProc>(::GetProcAddress(Gdi, "D3DKMTCloseAdapter"));
	if (!OpenAdapter || !Escape || !CloseAdapter)
		return false;

	const HDC DC = OpenPrimaryDisplayDC();
	if (!DC)
		return false;

	FOpenDisplayAdapter Open = {};
	Open.DeviceContext = DC;
	const LONG OpenStatus = OpenAdapter(&Open);
	::DeleteDC(DC);
	if (OpenStatus < 0)
		return false;

	FWddmGpuCountData DriverData;
	DriverData.Output.OutputBytes = sizeof(DriverData.Output);
	const FDisplayDriverEscape Request = {
		Open.Adapter, 0, WddmDriverPrivateType, 0, &DriverData, sizeof(DriverData), 0
	};
	const LONG Status = Escape(&Request);
	const FCloseDisplayAdapter Close = { Open.Adapter };
	CloseAdapter(&Close);
	if (Status < 0)
		return false;

	OutGpuCount = DriverData.Output.ActiveGpuCount;
	return true;
}

bool ReadLegacyRenderGpuCount(DWORD& OutGpuCount)
{
	const HDC DC = ::CreateDCA("DISPLAY", NULL, NULL, NULL);
	if (!DC)
		return false;

	const FDriverGpuCountInput Input;
	FDriverGpuCountOutput Output;
	const INT Status = ::ExtEscape(DC, LegacyDriverEscape, sizeof(Input),
		reinterpret_cast<const char*>(&Input), sizeof(Output), reinterpret_cast<char*>(&Output));
	::DeleteDC(DC);
	if (Status != 0)
		return false;

	OutGpuCount = Output.ActiveGpuCount;
	return true;
}

DWORD GetRenderGpuCount()
{
	OSVERSIONINFOA Version = {};
	Version.dwOSVersionInfoSize = sizeof(Version);
	const bool bWddm = ::GetVersionExA(&Version) && Version.dwMajorVersion >= 6;
	DWORD GpuCount = 0;
	const bool bRead = bWddm ? ReadWddmRenderGpuCount(GpuCount) : ReadLegacyRenderGpuCount(GpuCount);
	return bRead && GpuCount > 0 ? GpuCount : 1;
}
}

void InitializeRetailToneMappingReadback()
{
	GUseToneMappingCPUReadback = GetRenderGpuCount() > 1;
}
