/*=============================================================================
CompatibilityEvaluator.cpp:
Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "D3D9DrvPrivate.h"
#include "HardwareID.h"
#include "VideoDevice.h"

#include <algorithm>
#include <functional>

#if !DEDICATED_SERVER

/**
 *	Assign compatibility settings based on specified Level.
 */
UBOOL SetCompatibilityLevelWindows( FCompatibilityLevelInfo Level, UBOOL bWriteToIni )
{
#if UE3_RETAIL_TD
	GSystemSettings.ApplyCompatibilityLevel(Level, bWriteToIni);
#endif
	return TRUE;
}

#if UE3_RETAIL_TD
namespace
{
const TCHAR* const AppCompat = TEXT("AppCompat");
UBOOL GRetailEnhancedPhysXSupported;

template<auto ReadThreshold, typename T>
void ReadThresholds(const TCHAR* Pattern, T (&Thresholds)[FSystemSettings::CompatibilityPresetCount])
{
	for (INT Level = 1; Level <= FSystemSettings::CompatibilityPresetCount; ++Level)
	{
		(GConfig->*ReadThreshold)(AppCompat, *FString::Printf(Pattern, Level), Thresholds[Level - 1], GCompatIni);
	}
}

template<typename T, SIZE_T Num>
INT AscendingBucket(const T (&Thresholds)[Num], T Value)
{
	return static_cast<INT>(std::upper_bound(Thresholds, Thresholds + Num, Value) - Thresholds);
}

FLOAT MeasureCpuScore()
{
	constexpr INT WarmupPasses = 4;
	constexpr DOUBLE WarmupSeconds = 0.05;
	for (INT Pass = 0; Pass < WarmupPasses; ++Pass)
	{
		const DOUBLE Start = appSeconds();
		while (appSeconds() - Start < WarmupSeconds)
		{
		}
		::Sleep(0);
	}

	const DOUBLE Start = appSeconds();
	constexpr INT Size = 256;
	TArray<FLinearColor> Pixels;
	Pixels.Add(Size * Size);
	FRandomStream Random(Size);
	for (INT Index = 0; Index < Pixels.Num(); ++Index)
	{
		FLinearColor& Pixel = Pixels(Index);
		Pixel.R = Random.GetFraction();
		Pixel.G = Random.GetFraction();
		Pixel.B = Random.GetFraction();
		Pixel.A = Random.GetFraction();
	}

	TArray<BYTE> Encoded;
	Encoded.Reserve(Size * Size);
	UE3::RetailTextureCompression::EncodeCompatibilityTexture(Pixels.GetData(), Size, Size, Encoded);
	constexpr DOUBLE MillisecondsPerSecond = 1000.0;
	return static_cast<FLOAT>((appSeconds() - Start) * MillisecondsPerSecond);
}

INT GetCpuPerformanceBucket(HardwareID& CPU, FLOAT MeasuredScore)
{
	FLOAT MultiProcessorMultiplier = 1.0f;
	FLOAT HyperThreadMultiplier = 1.0f;
	if (CPU.GetNumPhysicalProcessors() > 1)
	{
		GConfig->GetFloat(AppCompat, TEXT("CPUMultiCoreMult"), MultiProcessorMultiplier, GEngineIni);
		MultiProcessorMultiplier = Max(1.0f, MultiProcessorMultiplier);
	}
	else if (CPU.IsHyperThreaded())
	{
		GConfig->GetFloat(AppCompat, TEXT("CPUHyperThreadMult"), HyperThreadMultiplier, GEngineIni);
		HyperThreadMultiplier = Max(1.0f, HyperThreadMultiplier);
	}

	FLOAT FirstScoreThreshold;
	if (GConfig->GetFloat(AppCompat, TEXT("CPUScore1"), FirstScoreThreshold, GCompatIni) && MeasuredScore > 0.0f)
	{
		FLOAT Thresholds[FSystemSettings::CompatibilityPresetCount] = {1000.0f};
		ReadThresholds<&FConfigCacheIni::GetFloat>(TEXT("CPUScore%d"), Thresholds);
		const FLOAT AdjustedScore = MeasuredScore / MultiProcessorMultiplier / HyperThreadMultiplier;
		return static_cast<INT>(std::upper_bound(Thresholds, Thresholds + ARRAY_COUNT(Thresholds),
			AdjustedScore, std::greater<FLOAT>()) - Thresholds);
	}

	FLOAT Thresholds[FSystemSettings::CompatibilityPresetCount] = {1.0f};
	ReadThresholds<&FConfigCacheIni::GetFloat>(TEXT("CPUSpeed%d"), Thresholds);
	constexpr FLOAT MHzPerGHz = 1024.0f;
	for (FLOAT& Threshold : Thresholds)
	{
		Threshold *= MHzPerGHz;
	}
	const FLOAT AdjustedSpeed = CPU.GetMaxSpeed() * HyperThreadMultiplier * MultiProcessorMultiplier;
	return AscendingBucket(Thresholds, AdjustedSpeed);
}

INT GetGraphicsDeviceBucket(VideoDevice& GPU)
{
	const FString VendorSection = FString::Printf(TEXT("AppCompatGPU-0x%04X"), GPU.GetVendorID());
	FString VendorName;
	UBOOL bMobile = FALSE;
	if (GConfig->GetString(*VendorSection, TEXT("VendorName"), VendorName, GCompatIni))
	{
		const FString DeviceKey = FString::Printf(TEXT("0x%04X"), GPU.GetDeviceID());
		const FString DeviceEntry = GConfig->GetStr(*VendorSection, *DeviceKey, GCompatIni);
		if (DeviceEntry.Len() > 2)
		{
			const INT Bucket = appAtoi(*DeviceEntry.Left(1));
			if (static_cast<UINT>(Bucket) <= FSystemSettings::CompatibilityPresetCount)
				return Bucket;
		}

		const FString MobileTag = GConfig->GetStr(*VendorSection, TEXT("VendorMobileTag"), GCompatIni);
		bMobile = !MobileTag.IsEmpty() && appStristr(GPU.GetDeviceName(), *MobileTag) != NULL;
	}

	const UINT DedicatedMemory = GPU.GetDedicatedVRAM();
	if (DedicatedMemory >= 512 && GPU.GetPixelShaderVersion() >= 3 && !bMobile)
		return 4;
	if (DedicatedMemory >= 256)
		return 3;
	return DedicatedMemory >= 128 ? 2 : 1;
}
}

UBOOL IsRetailEnhancedPhysXSupported()
{
	return GRetailEnhancedPhysXSupported;
}

FCompatibilityLevelInfo GetCompatibilityLevelWindows()
{
	MEMORYSTATUS Memory{};
	Memory.dwLength = sizeof(Memory);
	::GlobalMemoryStatus(&Memory);
	constexpr DWORD MiBShift = 20;
	constexpr DWORD MemoryStep = 32;
	const DWORD TotalMemory = ((Memory.dwTotalPhys >> MiBShift) + MemoryStep - 1) & ~(MemoryStep - 1);

	OSVERSIONINFOEXW Version{};
	Version.dwOSVersionInfoSize = sizeof(Version);
	::GetVersionExW(reinterpret_cast<OSVERSIONINFOW*>(&Version));
	const UBOOL bSupportedVersion = Version.dwMajorVersion >= 6
		|| (Version.dwMajorVersion >= 5 && Version.dwMinorVersion >= 1);
	const INT OsBucket = bSupportedVersion ? FSystemSettings::CompatibilityPresetCount : 0;

	HardwareID CPU;
	CPU.DoDeviceDetection();
	FLOAT MeasuredScore = -1.0f;
	if (!GConfig->GetFloat(AppCompat, TEXT("MeasuredCPUScore"), MeasuredScore, GEngineIni))
	{
		MeasuredScore = MeasureCpuScore();
		GConfig->SetFloat(AppCompat, TEXT("MeasuredCPUScore"), MeasuredScore, GEngineIni);
		GConfig->Flush(FALSE, GEngineIni);
	}

	VideoDevice GPU;
	GPU.DoDeviceDetection();

	const INT CpuPerformance = GetCpuPerformanceBucket(CPU, MeasuredScore);
	FLOAT CpuMemoryThresholds[FSystemSettings::CompatibilityPresetCount] = {1.0f};
	ReadThresholds<&FConfigCacheIni::GetFloat>(TEXT("CPUMemory%d"), CpuMemoryThresholds);
	const INT CpuMemory = AscendingBucket(CpuMemoryThresholds, static_cast<FLOAT>(TotalMemory));

	INT GpuMemoryThresholds[FSystemSettings::CompatibilityPresetCount] = {128};
	ReadThresholds<&FConfigCacheIni::GetInt>(TEXT("GPUMemory%d"), GpuMemoryThresholds);
	const INT GpuMemory = AscendingBucket(GpuMemoryThresholds, static_cast<INT>(GPU.GetVRAMQuantity()));

	INT GpuShaderThresholds[FSystemSettings::CompatibilityPresetCount] = {2};
	ReadThresholds<&FConfigCacheIni::GetInt>(TEXT("GPUShader%d"), GpuShaderThresholds);
	const INT GpuShader = AscendingBucket(GpuShaderThresholds, static_cast<INT>(GPU.GetPixelShaderVersion()));
	const INT GpuDevice = GetGraphicsDeviceBucket(GPU);

	const INT CpuLevel = Max(1, Min(Min(CpuPerformance, CpuMemory), OsBucket));
	const INT GpuLevel = Max(1, Min(GpuMemory, GpuDevice));
	const INT Composite = Max(1, Min(Min(CpuLevel, GpuLevel), GpuShader));

	constexpr DWORD NvidiaVendor = 0x10de;
	constexpr INT EnhancedPhysXMinGpuLevel = 4;
	GRetailEnhancedPhysXSupported = GPU.GetVendorID() == NvidiaVendor && GpuLevel >= EnhancedPhysXMinGpuLevel;
	return FCompatibilityLevelInfo(Composite, CpuLevel, GpuLevel);
}

#else
/**
 * Determine the default compatibility level for the machine.
 */
FCompatibilityLevelInfo GetCompatibilityLevelWindows()
{
	UINT CompositeCompatLevel = 5;
	UINT CPUCompatLevel = 5;
	UINT GPUCompatLevel = 5;

	return FCompatibilityLevelInfo(CompositeCompatLevel, CPUCompatLevel, GPUCompatLevel);
}
#endif

#endif