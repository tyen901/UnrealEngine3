/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

#include "ShaderCompileWorker.h"
#include "D3D9ShaderBytecode.h"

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
	HRESULT hr = CompileD3D9ShaderBytecode(SourceFile.c_str(), SourceFile.size(), &Macros.front(),
		&IncludeEnvironment, FunctionName.c_str(), ShaderProfile.c_str(), CompileFlags, &Constants,
		[](void* Context, const FD3D9ConstantDesc& Constant)
		{
			static_cast<vector<FD3D9ConstantDesc>*>(Context)->push_back(Constant);
		}, &ShaderByteCode, &Errors, &DisassemblyBuffer);

	for (UINT MacroIndex = 0; MacroIndex < Macros.size(); MacroIndex++)
	{
		delete [] Macros[MacroIndex].Name;
		delete [] Macros[MacroIndex].Definition;
	}

	const EWorkerJobType JobType = WJT_D3D9Shader;
	const UINT ByteCodeLength = SUCCEEDED(hr) ? ShaderByteCode->GetBufferSize() : 0;
	const UINT ErrorStringLength = Errors == NULL ? 0 : Errors->GetBufferSize();
	const UINT ConstantArrayLength = (UINT)(Constants.size() * sizeof(FD3D9ConstantDesc));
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
		WriteArray(OutputData, Errors->GetBufferPointer(), ErrorStringLength);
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
