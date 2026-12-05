#include "Engine.h"

#if UE3_RETAIL_NATIVE_LOOKUP && _WINDOWS && !UE3_LEAN_AND_MEAN

#include "PreWindowsApi.h"
#include <d3d10.h>
#include "PostWindowsApi.h"

struct ID3DX10ThreadPump;

// The original D3DX10 export reflects SM4 with ID3D10ShaderReflection, before the 10.1 interface.
extern "C" HRESULT WINAPI D3DX10ReflectShader(const void* Bytecode, SIZE_T BytecodeSize,
	ID3D10ShaderReflection** Reflection);
extern "C" HRESULT WINAPI D3DX10CompileFromMemory(LPCSTR Source, SIZE_T SourceSize, LPCSTR SourceName,
	const D3D10_SHADER_MACRO* Defines, LPD3D10INCLUDE Includes, LPCSTR EntryPoint, LPCSTR Profile,
	UINT ShaderFlags, UINT EffectFlags, ID3DX10ThreadPump* ThreadPump, ID3D10Blob** Bytecode,
	ID3D10Blob** Errors, HRESULT* AsyncResult);

namespace
{
FString CompilerInputPath(const TCHAR* Filename)
{
	return FString(appShaderDir()) * (FString(TEXT("CompilingShader-")) + Filename);
}

class FD3D10IncludeEnvironment : public ID3DInclude
{
public:
	explicit FD3D10IncludeEnvironment(const FShaderCompilerEnvironment& InEnvironment)
		: Environment(InEnvironment)
	{}

	UBOOL bDumpIncludes = FALSE;

	STDMETHOD(Open)(D3D_INCLUDE_TYPE, LPCSTR Name, LPCVOID, LPCVOID* Data, UINT* Bytes) override
	{
		const FString Filename(ANSI_TO_TCHAR(Name));
		const FString* Override = Environment.IncludeFiles.Find(Filename);
		FString Source;
		if (Filename == TEXT("Material.usf"))
		{
			check(Environment.MaterialShaderCode);
			Source = ANSI_TO_TCHAR(Environment.MaterialShaderCode);
		}
		else if (Override)
		{
			Source = *Override;
		}
		else if (Filename == TEXT("VertexFactory.usf"))
		{
			check(Environment.VFFileName);
			Source = LoadShaderSourceFile(Environment.VFFileName);
		}
		else
		{
			Source = LoadShaderSourceFile(*Filename);
		}

		if (bDumpIncludes)
		{
			appSaveStringToFile(Source, *CompilerInputPath(*Filename));
		}

		FTCHARToANSI SourceAnsi(*Source);
		const INT Length = SourceAnsi.Length();
		ANSICHAR* Copy = new ANSICHAR[Length + 1];
		appMemcpy(Copy, (const ANSICHAR*)SourceAnsi, Length + 1);
		*Data = Copy;
		*Bytes = Length;
		return S_OK;
	}

	STDMETHOD(Close)(LPCVOID Data) override
	{
		delete[] static_cast<const ANSICHAR*>(Data);
		return S_OK;
	}

private:
	const FShaderCompilerEnvironment& Environment;
};

UINT D3D10ShaderFlags(const TArray<ECompilerFlags>& CompilerFlags)
{
	UINT Flags = D3D10_SHADER_ENABLE_BACKWARDS_COMPATIBILITY | D3D10_SHADER_OPTIMIZATION_LEVEL3;
	for (INT Index = 0; Index < CompilerFlags.Num(); ++Index)
	{
		switch (CompilerFlags(Index))
		{
		case CFLAG_PreferFlowControl: Flags |= D3D10_SHADER_PREFER_FLOW_CONTROL; break;
		case CFLAG_Debug: Flags |= D3D10_SHADER_DEBUG | D3D10_SHADER_SKIP_OPTIMIZATION; break;
		case CFLAG_AvoidFlowControl: Flags |= D3D10_SHADER_AVOID_FLOW_CONTROL; break;
		default: break;
		}
	}
	return Flags;
}

UBOOL BindD3D10ShaderParameters(ID3D10ShaderReflection& Reflection, FShaderCompilerOutput& Output)
{
	D3D10_SHADER_DESC Shader;
	if (FAILED(Reflection.GetDesc(&Shader)))
	{
		return FALSE;
	}

	TArray<D3D10_SHADER_INPUT_BIND_DESC> Resources;
	Resources.Add(Shader.BoundResources);
	for (INT Index = 0; Index < Resources.Num(); ++Index)
	{
		if (FAILED(Reflection.GetResourceBindingDesc(Index, &Resources(Index))))
		{
			return FALSE;
		}
	}

	for (INT Index = 0; Index < Resources.Num(); ++Index)
	{
		const D3D10_SHADER_INPUT_BIND_DESC& Resource = Resources(Index);
		if (Resource.Type == D3D10_SIT_CBUFFER || Resource.Type == D3D10_SIT_TBUFFER)
		{
			ID3D10ShaderReflectionConstantBuffer* Buffer = Reflection.GetConstantBufferByName(Resource.Name);
			D3D10_SHADER_BUFFER_DESC BufferDesc;
			if (!Buffer || FAILED(Buffer->GetDesc(&BufferDesc)))
			{
				return FALSE;
			}
			for (UINT VariableIndex = 0; VariableIndex < BufferDesc.Variables; ++VariableIndex)
			{
				ID3D10ShaderReflectionVariable* Variable = Buffer->GetVariableByIndex(VariableIndex);
				D3D10_SHADER_VARIABLE_DESC Desc;
				if (!Variable || FAILED(Variable->GetDesc(&Desc)))
				{
					return FALSE;
				}
				if (Desc.uFlags & D3D10_SVF_USED)
				{
					Output.ParameterMap.AddParameterAllocation(
						ANSI_TO_TCHAR(Desc.Name), Resource.BindPoint, Desc.StartOffset, Desc.Size, 0);
				}
			}
		}
		else if (Resource.Type == D3D10_SIT_SAMPLER)
		{
			for (INT TextureIndex = 0; TextureIndex < Resources.Num(); ++TextureIndex)
			{
				const D3D10_SHADER_INPUT_BIND_DESC& Texture = Resources(TextureIndex);
				if (Texture.Type == D3D10_SIT_TEXTURE && strcmp(Texture.Name, Resource.Name) == 0)
				{
					Output.ParameterMap.AddParameterAllocation(
						ANSI_TO_TCHAR(Resource.Name), 0, Texture.BindPoint, Texture.BindCount, Resource.BindPoint);
					break;
				}
			}
		}
	}
	Output.NumInstructions = Shader.InstructionCount;
	return TRUE;
}
}

UBOOL D3D10CompileShader(const TCHAR* SourceFilename, const TCHAR* FunctionName, FShaderTarget Target,
	const FShaderCompilerEnvironment& Environment, FShaderCompilerOutput& Output, UBOOL bSilent)
{
	check(Target.Platform == SP_PCD3D_SM4);
	check(Target.Frequency == SF_Vertex || Target.Frequency == SF_Pixel);
	const ANSICHAR* Profile = Target.Frequency == SF_Pixel ? "ps_4_0" : "vs_4_0";

	TIndirectArray<FTCHARToANSI> MacroText;
	TArray<D3D10_SHADER_MACRO> Defines;
	for (TMap<FName, FString>::TConstIterator It(Environment.Definitions); It; ++It)
	{
		const FString Key = It.Key().ToString();
		const FTCHARToANSI& Name = *new(MacroText) FTCHARToANSI(*Key);
		const FTCHARToANSI& Value = *new(MacroText) FTCHARToANSI(*It.Value());
		Defines.AddItem(D3D10_SHADER_MACRO{ (const ANSICHAR*)Name, (const ANSICHAR*)Value });
	}
	Defines.AddItem(D3D10_SHADER_MACRO{ "COMPILER_HLSL", "1" });
	Defines.AddItem(D3D10_SHADER_MACRO{ "SM4_PROFILE", "1" });
	Defines.AddItem(D3D10_SHADER_MACRO{ "SUPPORTS_DEPTH_TEXTURES", "1" });
	Defines.AddItem(D3D10_SHADER_MACRO{ NULL, NULL });

	const FString Source = LoadShaderSourceFile(SourceFilename);
	FTCHARToANSI SourceAnsi(*Source);
	FTCHARToANSI FilenameAnsi(SourceFilename);
	FTCHARToANSI FunctionAnsi(FunctionName);
	FD3D10IncludeEnvironment Includes(Environment);
	const UINT Flags = D3D10ShaderFlags(Environment.CompilerFlags);
	TRefCountPtr<ID3D10Blob> Shader;
	TRefCountPtr<ID3D10Blob> Errors;

	const HRESULT CompileResult = D3DX10CompileFromMemory((const ANSICHAR*)SourceAnsi, SourceAnsi.Length(),
		(const ANSICHAR*)FilenameAnsi, Defines.GetData(), &Includes, (const ANSICHAR*)FunctionAnsi, Profile,
		Flags, 0, NULL, Shader.GetInitReference(), Errors.GetInitReference(), NULL);
	if (FAILED(CompileResult))
	{
		if (!bSilent && Errors)
		{
			FShaderCompilerError Error;
			Error.StrippedErrorMessage = ANSI_TO_TCHAR(static_cast<const ANSICHAR*>(Errors->GetBufferPointer()));
			Output.Errors.AddItem(Error);

			appSaveStringToFile(Source, *CompilerInputPath(*(FString(SourceFilename) + TEXT(".usf"))));
			Includes.bDumpIncludes = TRUE;
			TRefCountPtr<ID3D10Blob> DiagnosticShader;
			TRefCountPtr<ID3D10Blob> DiagnosticErrors;
			D3DX10CompileFromMemory((const ANSICHAR*)SourceAnsi, SourceAnsi.Length(), "Irrelevant",
				Defines.GetData(), &Includes, (const ANSICHAR*)FunctionAnsi, Profile, Flags, 0, NULL,
				DiagnosticShader.GetInitReference(), DiagnosticErrors.GetInitReference(), NULL);
		}
		return FALSE;
	}

	TRefCountPtr<ID3D10ShaderReflection> Reflection;
	if (!Shader || FAILED(D3DX10ReflectShader(Shader->GetBufferPointer(), Shader->GetBufferSize(),
		Reflection.GetInitReference())) || !Reflection || !BindD3D10ShaderParameters(*Reflection, Output))
	{
		if (!bSilent)
		{
			FShaderCompilerError Error;
			Error.StrippedErrorMessage = TEXT("Could not reflect Shader Model 4 bytecode.");
			Output.Errors.AddItem(Error);
		}
		return FALSE;
	}

	const UINT CodeSize = Shader->GetBufferSize();
	Output.Code.Empty(CodeSize);
	Output.Code.Add(CodeSize);
	appMemcpy(Output.Code.GetData(), Shader->GetBufferPointer(), CodeSize);
	Output.Target = Target;
	return TRUE;
}

#endif
