#pragma once

#include "ShaderCompiler.h"

namespace UE3::RetailShaderArchive
{
DWORD GetShaderFileCRC(const TCHAR* Filename);

inline constexpr EShaderPlatform Platforms[] = {
	SP_PCD3D_SM3, SP_PS3, SP_XBOXD3D, SP_PCD3D_SM2, SP_PCD3D_SM4
};

// Compile the shared high material slot for SM3 last: SM4 uses the same resource.
inline constexpr EShaderPlatform PCProfiles[] = { SP_PCD3D_SM2, SP_PCD3D_SM4, SP_PCD3D_SM3 };

inline constexpr EShaderFrequency Frequencies[] = {
	SF_Vertex, SF_Pixel
};

template<typename E, SIZE_T N>
constexpr E Decode(DWORD Value, const E (&Values)[N], E Invalid)
{
	return Value < N ? Values[Value] : Invalid;
}

template<typename E, SIZE_T N>
constexpr BYTE Encode(E Value, const E (&Values)[N])
{
	for (BYTE Index = 0; Index < N; ++Index)
	{
		if (Values[Index] == Value)
		{
			return Index;
		}
	}
	return MAXBYTE;
}

static_assert(Decode(3, Platforms, SP_NumPlatforms) == SP_PCD3D_SM2);
static_assert(Decode(0x103, Platforms, SP_NumPlatforms) == SP_NumPlatforms);
static_assert(Decode(4, Platforms, SP_NumPlatforms) == SP_PCD3D_SM4);
static_assert(Encode(SF_Pixel, Frequencies) == 1);
}
