#include "D3D9ShaderBytecode.h"

#define D3DXFX_LARGEADDRESS_HANDLE
#pragma pack(push, 8)
#include "../../../External/DirectX9/Include/d3dx9.h"
#pragma pack(pop)
#include <stdio.h>

namespace
{
	struct FD3D9Reflection
	{
		HMODULE Module = LoadLibraryExW(L"d3dx9_43.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
		decltype(&D3DXGetShaderConstantTableEx) GetTable = Module
			? reinterpret_cast<decltype(GetTable)>(GetProcAddress(Module, "D3DXGetShaderConstantTableEx")) : NULL;
		decltype(&D3DXFindShaderComment) FindComment = Module
			? reinterpret_cast<decltype(FindComment)>(GetProcAddress(Module, "D3DXFindShaderComment")) : NULL;
		~FD3D9Reflection() { if (Module) FreeLibrary(Module); }
	};

	HRESULT SetReflectionError(ID3DBlob** Errors, const char* Message)
	{
		if (*Errors)
		{
			(*Errors)->Release();
			*Errors = NULL;
		}
		const size_t Length = strlen(Message) + 1;
		HRESULT Result = D3DCreateBlob(Length, Errors);
		if (FAILED(Result))
			return Result;
		memcpy((*Errors)->GetBufferPointer(), Message, Length);
		return E_FAIL;
	}
}

HRESULT CompileD3D9ShaderBytecode(const char* Source, SIZE_T Length, const D3D_SHADER_MACRO* Macros,
	ID3DInclude* Includes, const char* Entry, const char* Profile, UINT Flags, void* Constants,
	FD3D9AppendConstant Append, ID3DBlob** Shader, ID3DBlob** Errors, ID3DBlob** Disassembly)
{
	HRESULT Result = D3DCompile(Source, Length, NULL, Macros, Includes, Entry, Profile, Flags, 0, Shader, Errors);
	if (FAILED(Result))
		return Result;

	const unsigned char* Bytes = static_cast<const unsigned char*>((*Shader)->GetBufferPointer());
	const unsigned int Size = static_cast<unsigned int>((*Shader)->GetBufferSize());
	return ReadD3D9ShaderBytecode(Bytes, Size, Constants, Append, Errors, Disassembly);
}

HRESULT ReadD3D9ShaderBytecode(const unsigned char* Bytes, unsigned int Size,
	void* Constants, FD3D9AppendConstant Append, ID3DBlob** Errors, ID3DBlob** Disassembly)
{
	// Reflect the CTAB emitted by the actual compiler. Translating the instruction
	// stream here can reject legal shader models (e.g. relative ps_3_0 inputs).
	static const FD3D9Reflection Reflection;
	if (!Reflection.GetTable || !Reflection.FindComment)
		return SetReflectionError(Errors, "D3D9 reflection requires d3dx9_43.dll from the Microsoft DirectX End-User Runtimes (June 2010).");

	HRESULT Result = D3DDisassemble(Bytes, Size, 0, NULL, Disassembly);
	if (FAILED(Result))
		return SetReflectionError(Errors, "Could not disassemble compiled D3D9 shader bytecode.");

	const DWORD* Tokens = reinterpret_cast<const DWORD*>(Bytes);
	ID3DXConstantTable* Table = NULL;
	Result = Reflection.GetTable(Tokens, D3DXCONSTTABLE_LARGEADDRESSAWARE, &Table);
	if (FAILED(Result) || !Table)
	{
		// A compiler can omit CTAB entirely when no constants are used.
		if ((Result == D3DXERR_INVALIDDATA || SUCCEEDED(Result)) &&
			Reflection.FindComment(Tokens, MAKEFOURCC('C','T','A','B'), NULL, NULL) == S_FALSE)
			return S_OK;
		char Message[128];
		snprintf(Message, sizeof(Message), "Could not read the compiled D3D9 constant table (0x%08lx).", (unsigned long)Result);
		return SetReflectionError(Errors, Message);
	}

	D3DXCONSTANTTABLE_DESC Description = {};
	Result = Table->GetDesc(&Description);
	for (UINT Index = 0; SUCCEEDED(Result) && Index < Description.Constants; ++Index)
	{
		D3DXCONSTANT_DESC Symbol = {};
		UINT Count = 1;
		D3DXHANDLE Handle = Table->GetConstant(0, Index);
		Result = Handle ? Table->GetConstantDesc(Handle, &Symbol, &Count) : E_FAIL;
		if (FAILED(Result) || Count != 1 || !Symbol.Name)
		{
			Result = E_FAIL;
			break;
		}
		const size_t Length = strlen(Symbol.Name);
		if (Length >= FD3D9ConstantDesc::MaxNameLength)
		{
			Table->Release();
			return SetReflectionError(Errors, "D3D9 shader constant name exceeds the worker record.");
		}
		FD3D9ConstantDesc Constant = {};
		memcpy(Constant.Name, Symbol.Name, Length + 1);
		Constant.bIsSampler = Symbol.RegisterSet == D3DXRS_SAMPLER;
		Constant.RegisterIndex = Symbol.RegisterIndex;
		Constant.RegisterCount = Symbol.RegisterCount;
		Append(Constants, Constant);
	}
	Table->Release();
	if (FAILED(Result))
		return SetReflectionError(Errors, "Could not read a compiled D3D9 constant description.");
	return S_OK;
}
