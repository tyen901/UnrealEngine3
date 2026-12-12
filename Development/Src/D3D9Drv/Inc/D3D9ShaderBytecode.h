#pragma once

struct FD3D9ConstantDesc
{
	enum { MaxNameLength = 256 };
	char Name[MaxNameLength];
	int bIsSampler;
	unsigned int RegisterIndex;
	unsigned int RegisterCount;
};
static_assert(sizeof(FD3D9ConstantDesc) == 268, "D3D9 shader worker wire format");
