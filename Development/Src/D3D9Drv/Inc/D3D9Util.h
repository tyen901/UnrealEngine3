/*=============================================================================
	D3D9Util.h: D3D RHI utility definitions.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

/** Returns the string equivalent of the input ErrorCode. */
extern FString GetD3D9ErrorString(HRESULT ErrorCode);

/**
 * Checks that the given result isn't a failure.  If it is, the application exits with an appropriate error message.
 * @param	Result - The result code to check
 * @param	Code - The code which yielded the result.
 * @param	Filename - The filename of the source file containing Code.
 * @param	Line - The line number of Code within Filename.
 */
extern void VerifyD3D9Result(HRESULT Result,const ANSICHAR* Code,const ANSICHAR* Filename,UINT Line);

/**
* Checks that the given result isn't a failure.  If it is, the application exits with an appropriate error message.
* @param	Result - The result code to check
* @param	Code - The code which yielded the result.
* @param	Filename - The filename of the source file containing Code.
* @param	Line - The line number of Code within Filename.	
*/
extern void VerifyD3D9CreateTextureResult(HRESULT D3DResult,const ANSICHAR* Code,const ANSICHAR* Filename,UINT Line,
										 UINT SizeX,UINT SizeY,BYTE D3DFormat,UINT NumMips,DWORD Flags);

/**
 * A macro for using VERIFYD3D9RESULT that automatically passes in the code and filename/line.
 */
#define VERIFYD3D9RESULT(x) VerifyD3D9Result(x,#x,__FILE__,__LINE__);
#define VERIFYD3D9CREATETEXTURERESULT(x,SizeX,SizeY,Format,NumMips,Flags) VerifyD3D9CreateTextureResult(x,#x,__FILE__,__LINE__,SizeX,SizeY,Format,NumMips,Flags);

extern FString GetD3DTextureFormatString(D3DFORMAT TextureFormat);
/**
* Convert from ECubeFace to D3DCUBEMAP_FACES type
* @param Face - ECubeFace type to convert
* @return D3D cube face enum value
*/
FORCEINLINE D3DCUBEMAP_FACES GetD3D9CubeFace(ECubeFace Face)
{
	switch(Face)
	{
	case CubeFace_PosX:
	default:
		return D3DCUBEMAP_FACE_POSITIVE_X;
	case CubeFace_NegX:
		return D3DCUBEMAP_FACE_NEGATIVE_X;
	case CubeFace_PosY:
		return D3DCUBEMAP_FACE_POSITIVE_Y;
	case CubeFace_NegY:
		return D3DCUBEMAP_FACE_NEGATIVE_Y;
	case CubeFace_PosZ:
		return D3DCUBEMAP_FACE_POSITIVE_Z;
	case CubeFace_NegZ:
		return D3DCUBEMAP_FACE_NEGATIVE_Z;
	};
}

enum ED3D9MultisampleMode
{
    D3D9MSAA_8x = 8,
    D3D9CSAA_8x = 9,
    D3D9CSAA_8xQ = 10,
    D3D9CSAA_16x = 11,
    D3D9CSAA_16xQ = 12,
    D3D9MSAA_16x = 16,
};

FORCEINLINE void GetMultisampleCountAndQuality(UINT Mode, UINT& MultiSampleCount, UINT& MultiSampleQuality)
{
    switch (Mode)
    {
    case D3D9CSAA_8x:
        MultiSampleCount = 4;
        MultiSampleQuality = 2;
        break;
    case D3D9CSAA_8xQ:
        MultiSampleCount = 8;
        MultiSampleQuality = 0;
        break;
    case D3D9CSAA_16x:
        MultiSampleCount = 4;
        MultiSampleQuality = 4;
        break;
    case D3D9CSAA_16xQ:
        MultiSampleCount = 8;
        MultiSampleQuality = 2;
        break;
    default:
        MultiSampleCount = Mode;
        MultiSampleQuality = 0;
        break;
    }
}
