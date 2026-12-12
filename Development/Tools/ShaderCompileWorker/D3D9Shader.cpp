/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

#include "ShaderCompileWorker.h"
#include "D3D9ShaderBytecode.h"
#include <d3dcompiler.h>
#include <d3dx9shader.h>

const BYTE D3D9ShaderCompileWorkerInputVersion = 0;
const BYTE D3D9ShaderCompileWorkerOutputVersion = 1;

/**
 * A worker include resolver for HLSL
 */
class FD3D9IncludeEnvironment : public ID3DInclude
{
public:
	vector<FInclude> Includes;

	STDMETHOD(Open)(D3D_INCLUDE_TYPE Type,LPCSTR Name,LPCVOID ParentData,LPCVOID* Data,UINT* Bytes)
	{
		bool bFoundInclude = false;
		for (UINT IncludeIndex = 0; IncludeIndex < Includes.size(); IncludeIndex++)
		{
			if (Includes[IncludeIndex].IncludeName == Name)
			{
				bFoundInclude = true;
				const UINT DataLength = ( UINT )Includes[IncludeIndex].IncludeFile.size();
				BYTE* OutData = new BYTE[DataLength];
				memcpy(OutData, Includes[IncludeIndex].IncludeFile.c_str(), DataLength);
				*Data = OutData;
				*Bytes = DataLength;
				break;
			}
		}

		if (!bFoundInclude)
		{
			BYTE* FileContents = NULL;
			UINT FileSize = 0;
			bFoundInclude = LoadShaderSourceFile( IncludePath, Name, &FileContents, &FileSize );
			if ( bFoundInclude )
			{
				*Data = FileContents;
				*Bytes = FileSize;
			}
		}

		return bFoundInclude ? S_OK : HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
	}

	STDMETHOD(Close)(LPCVOID Data)
	{
		delete [] static_cast<const BYTE*>(Data);
		return S_OK;
	}


	FD3D9IncludeEnvironment(const string& InIncludePath) :
		IncludePath(InIncludePath)
	{}


private:

	string IncludePath;
};

static HRESULT ReflectShaderConstants(ID3DBlob& ByteCode, vector<FD3D9ConstantDesc>& Constants)
{
	ID3DXConstantTable* Table = NULL;
	HRESULT Result = D3DXGetShaderConstantTableEx(static_cast<const DWORD*>(ByteCode.GetBufferPointer()),
		D3DXCONSTTABLE_LARGEADDRESSAWARE, &Table);
	if (FAILED(Result))
		return Result;

	D3DXCONSTANTTABLE_DESC TableDesc;
	Result = Table->GetDesc(&TableDesc);
	if (SUCCEEDED(Result))
	{
		Constants.reserve(TableDesc.Constants);
		for (UINT Index = 0; Index < TableDesc.Constants; ++Index)
		{
			D3DXCONSTANT_DESC Desc;
			UINT Count = 1;
			Result = Table->GetConstantDesc(Table->GetConstant(NULL, Index), &Desc, &Count);
			if (FAILED(Result))
				break;

			FD3D9ConstantDesc Constant = {};
			const size_t NameLength = strlen(Desc.Name);
			if (NameLength >= sizeof(Constant.Name))
			{
				Result = D3DXERR_INVALIDDATA;
				break;
			}
			memcpy(Constant.Name, Desc.Name, NameLength + 1);
			Constant.bIsSampler = Desc.RegisterSet == D3DXRS_SAMPLER;
			Constant.RegisterIndex = Desc.RegisterIndex;
			Constant.RegisterCount = Desc.RegisterCount;
			Constants.push_back(Constant);
		}
	}
	Table->Release();
	return Result;
}

bool D3D9CompileShader(BYTE InputVersion, const vector<BYTE>& WorkerInput, UINT& Offset, vector<BYTE>& OutputData)
{
	CHECKF(InputVersion == D3D9ShaderCompileWorkerInputVersion, TEXT("Wrong job version for D3D9 shader"));


	// Read the input from UE3
	string SourceFile;
	ParseAnsiString(WorkerInput, Offset, SourceFile);

	string FunctionName;
	ParseAnsiString(WorkerInput, Offset, FunctionName);

	string ShaderProfile;
	ParseAnsiString(WorkerInput, Offset, ShaderProfile);

	DWORD CompileFlags;
	ReadValue(WorkerInput, Offset, CompileFlags);

	string IncludePath;
	ParseAnsiString(WorkerInput, Offset, IncludePath);
	FD3D9IncludeEnvironment IncludeEnvironment(IncludePath);

	UINT NumIncludes;
	ReadValue(WorkerInput, Offset, NumIncludes);

	for (UINT IncludeIndex = 0; IncludeIndex < NumIncludes; IncludeIndex++)
	{
		FInclude NewInclude;
		ParseAnsiString(WorkerInput, Offset, NewInclude.IncludeName);
		ParseAnsiString(WorkerInput, Offset, NewInclude.IncludeFile);
		IncludeEnvironment.Includes.push_back(NewInclude);
	}

	UINT NumMacros;
	ReadValue(WorkerInput, Offset, NumMacros);

	vector<D3D_SHADER_MACRO> Macros;
	for (UINT MacroIndex = 0; MacroIndex < NumMacros; MacroIndex++)
	{
		D3D_SHADER_MACRO NewMacro;
		UINT NameLen;
		ParseAnsiString(WorkerInput, Offset, NewMacro.Name, NameLen);
		UINT DefinitionLen;
		ParseAnsiString(WorkerInput, Offset, NewMacro.Definition, DefinitionLen);
		Macros.push_back(NewMacro);
	}

	D3D_SHADER_MACRO TerminatorMacro;
	TerminatorMacro.Name = NULL;
	TerminatorMacro.Definition = NULL;
	Macros.push_back(TerminatorMacro);

	ID3DBlob* ShaderByteCode = NULL;
	ID3DBlob* Errors = NULL;

	vector<FD3D9ConstantDesc> Constants;
	ID3DBlob* DisassemblyBuffer = NULL;
	HRESULT hr = D3DCompile(SourceFile.c_str(), SourceFile.size(), NULL, &Macros.front(),
		&IncludeEnvironment, FunctionName.c_str(), ShaderProfile.c_str(), CompileFlags, 0, &ShaderByteCode, &Errors);
	const char* FailedOperation = NULL;
	if (SUCCEEDED(hr))
	{
		hr = ReflectShaderConstants(*ShaderByteCode, Constants);
		if (FAILED(hr))
			FailedOperation = "reflect constants in";
		else
		{
			hr = D3DDisassemble(ShaderByteCode->GetBufferPointer(), ShaderByteCode->GetBufferSize(),
				0, NULL, &DisassemblyBuffer);
			if (FAILED(hr))
				FailedOperation = "disassemble";
		}
	}

	for (UINT MacroIndex = 0; MacroIndex < Macros.size(); MacroIndex++)
	{
		delete [] Macros[MacroIndex].Name;
		delete [] Macros[MacroIndex].Definition;
	}

	const EWorkerJobType JobType = WJT_D3D9Shader;
	const UINT ByteCodeLength = SUCCEEDED(hr) ? ShaderByteCode->GetBufferSize() : 0;
	char WorkerError[128];
	const void* ErrorText = Errors ? Errors->GetBufferPointer() : NULL;
	UINT ErrorStringLength = Errors ? (UINT)Errors->GetBufferSize() : 0;
	if (FailedOperation)
	{
		sprintf_s(WorkerError, "Could not %s compiled D3D9 shader bytecode (0x%08lX).", FailedOperation, (unsigned long)hr);
		ErrorText = WorkerError;
		ErrorStringLength = (UINT)strlen(WorkerError) + 1;
	}
	const UINT ConstantArrayLength = SUCCEEDED(hr) ? (UINT)(Constants.size() * sizeof(FD3D9ConstantDesc)) : 0;
	const UINT DisassemblyLength = DisassemblyBuffer ? DisassemblyBuffer->GetBufferSize() : 0;

	// Write the output for UE3
	WriteValue(OutputData, D3D9ShaderCompileWorkerOutputVersion);
	WriteValue(OutputData, JobType);
	WriteValue(OutputData, hr);
	WriteValue(OutputData, ByteCodeLength);
	if (ByteCodeLength > 0)
	{
		WriteArray(OutputData, ShaderByteCode->GetBufferPointer(), ByteCodeLength);
	}
	WriteValue(OutputData, ErrorStringLength);
	if (ErrorStringLength > 0)
	{
		WriteArray(OutputData, ErrorText, ErrorStringLength);
	}

	WriteValue(OutputData, ConstantArrayLength );
	if(ConstantArrayLength > 0)
	{
		WriteArray(OutputData, &Constants[0], ConstantArrayLength );
	}

	WriteValue(OutputData, DisassemblyLength );
	if(DisassemblyLength > 0)
	{
		WriteArray(OutputData,DisassemblyBuffer->GetBufferPointer(),DisassemblyLength);
	}

	// Cleanup
	if (ShaderByteCode != NULL)
	{
		ShaderByteCode->Release();
	}

	if (Errors != NULL)
	{
		Errors->Release();
	}

	if(DisassemblyBuffer)
	{
		DisassemblyBuffer->Release();
	}

	return true;
}
