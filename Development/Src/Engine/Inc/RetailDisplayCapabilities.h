#pragma once

enum ED3D9MultisampleMode
{
	D3D9MSAA_Off = 1,
	D3D9MSAA_2x = 2,
	D3D9MSAA_4x = 4,
	D3D9MSAA_8x = 8,
	D3D9CSAA_8x = 9,
	D3D9CSAA_8xQ = 10,
	D3D9CSAA_16x = 11,
	D3D9CSAA_16xQ = 12,
	D3D9MSAA_16x = 16,
};

#if UE3_RETAIL_TD
UBOOL IsRetailMultisampleModeSupported(ED3D9MultisampleMode Mode);
#endif
