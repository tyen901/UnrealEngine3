#include "CorePrivate.h"

#if _WINDOWS && !CONSOLE

/**
 * Get a compatibility level for the app
 */
FCompatibilityLevelInfo appGetCompatibilityLevel()
{
#if DEDICATED_SERVER
	static FCompatibilityLevelInfo DummyStruct(0,0,0);
	return DummyStruct;
#else
	// extern the function in from D3D9Drv. Shady, but better than calling a D3D9Drv function directly from where we shouldn't.
	extern FCompatibilityLevelInfo GetCompatibilityLevelWindows();

	return GetCompatibilityLevelWindows();
#endif
}

/**
 * Set compatibility level for the app.
 * 
 * @param	Level		compatibility level to set
 * @praram  bWriteToIni whether to write the new settings to the ini file
 * 
 * @return	UBOOL		TRUE if setting was successful
 */
UBOOL appSetCompatibilityLevel(FCompatibilityLevelInfo Level, UBOOL bWriteToIni)
{
#if DEDICATED_SERVER
	return TRUE;
#else
	// extern the function in from D3D9Drv. Shady, but better than calling a D3D9Drv function directly from where we shouldn't.
	extern UBOOL SetCompatibilityLevelWindows(FCompatibilityLevelInfo, UBOOL);

	return SetCompatibilityLevelWindows(Level, bWriteToIni);
#endif
}

/**
 * Clamps each level to a 1..5 range. 0 normally means unsupported,
 * but gets clamped to 1 if the user chooses to continue anyway.
 */
FCompatibilityLevelInfo FCompatibilityLevelInfo::ClampToValidRange() const
{
	return FCompatibilityLevelInfo(
		Clamp(CompositeLevel, 1u, 5u),
		Clamp(CPULevel, 1u, 5u),
		Clamp(GPULevel, 1u, 5u));
}

#endif
