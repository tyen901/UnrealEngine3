#include "D3D9ShaderBytecode.h"

#pragma push_macro("DECLSPEC")
#undef DECLSPEC
#define DECLSPEC
#define MOJOSHADER_NO_VERSION_INCLUDE
#include <mojoshader.h>
#undef MOJOSHADER_NO_VERSION_INCLUDE
#pragma pop_macro("DECLSPEC")

namespace
{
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
	return ReadD3D9ShaderBytecode(Bytes, Size, Entry, Constants, Append, Errors, Disassembly);
}

HRESULT ReadD3D9ShaderBytecode(const unsigned char* Bytes, unsigned int Size, const char* Entry,
	void* Constants, FD3D9AppendConstant Append, ID3DBlob** Errors, ID3DBlob** Disassembly)
{
	HRESULT Result = S_OK;
	const MOJOSHADER_parseData* Table = MOJOSHADER_parse(MOJOSHADER_PROFILE_BYTECODE, Entry, Bytes, Size,
		NULL, 0, NULL, 0, NULL, NULL, NULL);
	if (Table->error_count)
		Result = SetReflectionError(Errors, Table->errors[0].error);
	else
	{
		for (int Index = 0; Index < Table->symbol_count; ++Index)
		{
			const MOJOSHADER_symbol& Symbol = Table->symbols[Index];
			const size_t NameLength = strlen(Symbol.name);
			if (NameLength >= FD3D9ConstantDesc::MaxNameLength)
			{
				Result = SetReflectionError(Errors, "D3D9 shader constant name exceeds the worker record.");
				break;
			}
			FD3D9ConstantDesc Constant = {};
			memcpy(Constant.Name, Symbol.name, NameLength + 1);
			Constant.bIsSampler = Symbol.register_set == MOJOSHADER_SYMREGSET_SAMPLER;
			Constant.RegisterIndex = Symbol.register_index;
			Constant.RegisterCount = Symbol.register_count;
			Append(Constants, Constant);
		}
	}
	MOJOSHADER_freeParseData(Table);

	if (FAILED(Result))
		return Result;
	Result = D3DDisassemble(Bytes, Size, 0, NULL, Disassembly);
	if (FAILED(Result))
		return SetReflectionError(Errors, "Could not disassemble compiled D3D9 shader bytecode.");
	return S_OK;
}
