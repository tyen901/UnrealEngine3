#pragma once

// Windows SDK declarations use their default packing, even under UBT /Zp4.
#pragma pack(push, 8)
#include <d3dcompiler.h>
#pragma pack(pop)
#include <string.h>

struct FD3D9ConstantDesc
{
	enum { MaxNameLength = 256 };
	char Name[MaxNameLength];
	int bIsSampler;
	unsigned int RegisterIndex;
	unsigned int RegisterCount;
};
static_assert(sizeof(FD3D9ConstantDesc) == 268, "D3D9 shader worker wire format");

typedef void (*FD3D9AppendConstant)(void*, const FD3D9ConstantDesc&);

HRESULT ReadD3D9ShaderBytecode(const unsigned char* Bytes, unsigned int Size, const char* Entry,
	void* Constants, FD3D9AppendConstant Append, ID3DBlob** Errors, ID3DBlob** Disassembly);

HRESULT CompileD3D9ShaderBytecode(const char* Source, SIZE_T Length, const D3D_SHADER_MACRO* Macros,
	ID3DInclude* Includes, const char* Entry, const char* Profile, UINT Flags, void* Constants,
	FD3D9AppendConstant Append, ID3DBlob** Shader, ID3DBlob** Errors, ID3DBlob** Disassembly);
