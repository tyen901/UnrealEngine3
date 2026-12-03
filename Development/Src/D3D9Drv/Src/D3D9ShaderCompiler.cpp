/*=============================================================================
	D3D9ShaderCompiler.cpp: D3D shader compiler implementation.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "Engine.h"
#include "D3D9Debug.h"
#include "D3D9ShaderBytecode.h"

#if !UE3_LEAN_AND_MEAN

/**
 * An implementation of the HLSL include interface to access a FShaderCompilerEnvironment.
 */
class FD3DIncludeEnvironment : public ID3DInclude
{
public:

	STDMETHOD(Open)(D3D_INCLUDE_TYPE Type,LPCSTR Name,LPCVOID ParentData,LPCVOID* Data,UINT* Bytes)
	{
		FString Filename(ANSI_TO_TCHAR(Name));

		if (appStrcmp(*Filename, TEXT("Material.usf")) == 0)
		{
			check(Environment.MaterialShaderCode);
			const INT Length = strlen(Environment.MaterialShaderCode) + 1;
			ANSICHAR* AnsiFileContents = new ANSICHAR[Length];
			appStrncpyANSI(AnsiFileContents, Environment.MaterialShaderCode, Length);
			*Data = (LPCVOID)AnsiFileContents;
			check(Length > 1);
			*Bytes = Length - 1;
		}
		else
		{
			FString FileContents;

			FString* OverrideContents = Environment.IncludeFiles.Find(*Filename);
			if(OverrideContents)
			{
				FileContents = *OverrideContents;
			}
			else if (appStrcmp(*Filename, TEXT("VertexFactory.usf")) == 0)
			{
				check(Environment.VFFileName);
				FileContents = LoadShaderSourceFile(Environment.VFFileName);
			}
			else
			{
				FileContents = LoadShaderSourceFile(*Filename);
			}

			// Convert the file contents to ANSI.
			FTCHARToANSI ConvertToAnsiFileContents(*FileContents);
			ANSICHAR* AnsiFileContents = new ANSICHAR[ConvertToAnsiFileContents.Length() + 1];
			appStrncpyANSI( AnsiFileContents, (ANSICHAR*)ConvertToAnsiFileContents, ConvertToAnsiFileContents.Length() + 1 );

			// Write the result to the output parameters.
			*Data = (LPCVOID)AnsiFileContents;
			*Bytes = ConvertToAnsiFileContents.Length();
		}

		return S_OK;
	}

	STDMETHOD(Close)(LPCVOID Data)
	{
		delete [] static_cast<const ANSICHAR*>(Data);
		return S_OK;
	}

	FD3DIncludeEnvironment(const FShaderCompilerEnvironment& InEnvironment):
		Environment(InEnvironment)
	{}

private:

	FShaderCompilerEnvironment Environment;
};

/**
 * TranslateCompilerFlag - translates the platform-independent compiler flags into HLSL compiler flags
 * @param CompilerFlag - the platform-independent compiler flag to translate
 * @return DWORD - the value of the appropriate HLSL compiler flag
 */
static DWORD TranslateCompilerFlag(ECompilerFlags CompilerFlag)
{
	switch(CompilerFlag)
	{
	case CFLAG_PreferFlowControl: return D3DCOMPILE_PREFER_FLOW_CONTROL;
	case CFLAG_Debug: return D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
	case CFLAG_AvoidFlowControl: return D3DCOMPILE_AVOID_FLOW_CONTROL;
	case CFLAG_SkipValidation: return D3DCOMPILE_SKIP_VALIDATION;
	default: return 0;
	};
}

/**
 * D3D9CreateShaderCompileCommandLine - takes shader parameters used to compile with the DX9
 * compiler and returns a fxc command to compile from the command line
 */
static FString D3D9CreateShaderCompileCommandLine(
	const FString& ShaderPath, 
	const FString& IncludePath, 
	const TCHAR* EntryFunction, 
	const TCHAR* ShaderProfile, 
	D3D_SHADER_MACRO *Macros,
	DWORD CompileFlags,
	UBOOL bPreprocessedCommandLine
	)
{
	FString FXCCommandline = FString(TEXT("fxc ")) + ShaderPath;

	if (!bPreprocessedCommandLine)
	{
		// add definitions
		if(Macros != NULL)
		{
			for (int i = 0; Macros[i].Name != NULL; i++)
			{
				FXCCommandline += FString(TEXT(" /D ")) + ANSI_TO_TCHAR(Macros[i].Name) + TEXT("=") + ANSI_TO_TCHAR(Macros[i].Definition);
			}
		}
	}

	// add the entry point reference
	FXCCommandline += FString(TEXT(" /E ")) + EntryFunction;

	if (!bPreprocessedCommandLine)
	{
		// add the include path
		FXCCommandline += FString(TEXT(" /I ")) + IncludePath;
	}

	// go through and add other switches
	if(CompileFlags & D3DCOMPILE_PREFER_FLOW_CONTROL)
	{
		CompileFlags &= ~D3DCOMPILE_PREFER_FLOW_CONTROL;
		FXCCommandline += FString(TEXT(" /Gfp"));
	}
	if(CompileFlags & D3DCOMPILE_DEBUG)
	{
		CompileFlags &= ~D3DCOMPILE_DEBUG;
		FXCCommandline += FString(TEXT(" /Zi"));
	}
	if(CompileFlags & D3DCOMPILE_SKIP_OPTIMIZATION)
	{
		CompileFlags &= ~D3DCOMPILE_SKIP_OPTIMIZATION;
		FXCCommandline += FString(TEXT(" /Od"));
	}
	if(CompileFlags & D3DCOMPILE_AVOID_FLOW_CONTROL)
	{
		CompileFlags &= ~D3DCOMPILE_AVOID_FLOW_CONTROL;
		FXCCommandline += FString(TEXT(" /Gfa"));
	}
	if(CompileFlags & D3DCOMPILE_SKIP_VALIDATION)
	{
		CompileFlags &= ~D3DCOMPILE_SKIP_VALIDATION;
		FXCCommandline += FString(TEXT(" /Vd"));
	}
	if(CompileFlags & D3DCOMPILE_ENABLE_BACKWARDS_COMPATIBILITY)
	{
		CompileFlags &= ~D3DCOMPILE_ENABLE_BACKWARDS_COMPATIBILITY;
		FXCCommandline += FString(TEXT(" /Gec"));
	}
	checkf(CompileFlags == 0, TEXT("Unhandled d3d9 shader compiler flag!"));

	// add the target instruction set
	FXCCommandline += FString(TEXT(" /T ")) + ShaderProfile;

	// add a pause on a newline
	FXCCommandline += FString(TEXT(" \r\n pause"));
	return FXCCommandline;
}

/**
 * Preprocesses a shader (resolve all #includes and #defines) and dumps it out for debugging
 */
static void D3D9PreProcessShader(
	const TCHAR* SourceFilename,
	const FString& SourceFile,
	const TArray<D3D_SHADER_MACRO>& Macros,
	FD3DIncludeEnvironment& IncludeEnvironment,
	const TCHAR* ShaderPath
	)
{
	TRefCountPtr<ID3DBlob> ShaderText;
	TRefCountPtr<ID3DBlob> PreProcessErrors;

	FTCHARToANSI AnsiSourceFile(*SourceFile);
	HRESULT PreProcessHR = D3DPreprocess(
		(ANSICHAR*)AnsiSourceFile,
		AnsiSourceFile.Length(),
		TCHAR_TO_ANSI(SourceFilename),
		&Macros(0),
		&IncludeEnvironment,
		ShaderText.GetInitReference(),
		PreProcessErrors.GetInitReference());

	if(FAILED(PreProcessHR))
	{
		warnf( NAME_Warning, TEXT("Preprocess failed for shader %s: %s"), SourceFilename, ANSI_TO_TCHAR(PreProcessErrors->GetBufferPointer()) );
	}
	else
	{
		appSaveStringToFile(
			FString(ANSI_TO_TCHAR(ShaderText->GetBufferPointer())), 
			*(FString(ShaderPath) * FString(SourceFilename) + TEXT(".pre")));
	}
}

/**
 * Filters out unwanted shader compile warnings
 */
// Not static as currently OpenGL RHI also uses this function
/*static*/ void D3D9FilterShaderCompileWarnings(const FString& CompileWarnings, TArray<FString>& FilteredWarnings)
{
	TArray<FString> WarningArray;
	FString OutWarningString = TEXT("");
	CompileWarnings.ParseIntoArray(&WarningArray, TEXT("\n"), TRUE);
	
	//go through each warning line
	for (INT WarningIndex = 0; WarningIndex < WarningArray.Num(); WarningIndex++)
	{
		//suppress "warning X3557: Loop only executes for 1 iteration(s), forcing loop to unroll"
		if (WarningArray(WarningIndex).InStr(TEXT("X3557")) == INDEX_NONE
			// "warning X3205: conversion from larger type to smaller, possible loss of data"
			// Gets spammed when converting from float to half
			&& WarningArray(WarningIndex).InStr(TEXT("X3205")) == INDEX_NONE)
		{
			FilteredWarnings.AddUniqueItem(WarningArray(WarningIndex));
		}
	}
}

// Not static as currently OpenGL RHI also uses this function
/*static*/ UBOOL D3D9CompileShaderThroughDll(
	const TCHAR* SourceFilename,
	const TCHAR* FunctionName,
	const TCHAR* ShaderProfile,
	DWORD CompileFlags,
	const FShaderCompilerEnvironment& Environment,
	FShaderCompilerOutput& Output,
	TArray<D3D_SHADER_MACRO>& Macros,
	TArray<FD3D9ConstantDesc>& Constants,
	FString& DisassemblyString,
	TArray<FString>& FilteredErrors
	)
{
	const FString SourceFile = LoadShaderSourceFile(SourceFilename);

	TRefCountPtr<ID3DBlob> Shader;
	TRefCountPtr<ID3DBlob> Errors;
	FD3DIncludeEnvironment IncludeEnvironment(Environment);

	TRefCountPtr<ID3DBlob> Disassembly;
	FTCHARToANSI AnsiSourceFile(*SourceFile);
	HRESULT Result = CompileD3D9ShaderBytecode((ANSICHAR*)AnsiSourceFile, AnsiSourceFile.Length(),
		&Macros(0), &IncludeEnvironment, TCHAR_TO_ANSI(FunctionName), TCHAR_TO_ANSI(ShaderProfile),
		CompileFlags, &Constants, [](void* Context, const FD3D9ConstantDesc& Constant)
		{
			static_cast<TArray<FD3D9ConstantDesc>*>(Context)->AddItem(Constant);
		}, Shader.GetInitReference(), Errors.GetInitReference(), Disassembly.GetInitReference());

	if(FAILED(Result))
	{
		// Copy the error text to the output.
		void* ErrorBuffer = Errors ? Errors->GetBufferPointer() : NULL;
		if (ErrorBuffer)
		{
			D3D9FilterShaderCompileWarnings(ANSI_TO_TCHAR(ErrorBuffer), FilteredErrors);
		}
		else
		{
			FilteredErrors.AddItem(TEXT("Compile Failed without warnings!"));
		}
		return FALSE;
	}
	else
	{
		UINT NumShaderBytes = Shader->GetBufferSize();
		Output.Code.Empty(NumShaderBytes);
		Output.Code.Add(NumShaderBytes);
		appMemcpy(&Output.Code(0),Shader->GetBufferPointer(),NumShaderBytes);

		DisassemblyString = ANSI_TO_TCHAR((ANSICHAR*)Disassembly->GetBufferPointer());

		return TRUE;
	}
}

#if !UE3_RETAIL_NATIVE_LOOKUP
/** Enqueues compilation of a D3D9 shader through a worker process */
// Not static as currently OpenGL RHI also uses this function
/*static*/ void D3D9BeginCompileShaderThroughWorker(
	INT JobId,
	UINT ThreadId,
	const TCHAR* SourceFilename,
	LPCSTR FunctionName,
	LPCSTR ShaderProfile,
	LPCSTR IncludePath,
	DWORD CompileFlags,
	const FShaderCompilerEnvironment& Environment,
	TArray<D3D_SHADER_MACRO>& Macros
	)
{
	EWorkerJobType JobType = WJT_D3D9Shader;
	TRefCountPtr<FBatchedShaderCompileJob> BatchedJob = new FBatchedShaderCompileJob(JobId, ThreadId, JobType);
	TArray<BYTE>& WorkerInput = BatchedJob->WorkerInput;
	// Presize to avoid lots of allocations
	WorkerInput.Empty(1000);
	// Setup the input for the worker app, everything that is needed to compile the shader.
	// Note that any format changes here also need to be done in the worker
	// Write a job type so the worker app can know which compiler to invoke
	WorkerInputAppendValue(JobType, WorkerInput);
	// Version number so we can detect stale data
	const BYTE D3D9ShaderCompileWorkerInputVersion = 0;
	WorkerInputAppendValue(D3D9ShaderCompileWorkerInputVersion, WorkerInput);
	const FString SourceFile = LoadShaderSourceFile(SourceFilename);
	FTCHARToANSI AnsiSourceFile(*SourceFile);
	WorkerInputAppendMemory((ANSICHAR*)AnsiSourceFile, AnsiSourceFile.Length(), WorkerInput);
	WorkerInputAppendMemory(FunctionName, appStrlen(FunctionName) * sizeof(CHAR), WorkerInput);
	WorkerInputAppendMemory(ShaderProfile, appStrlen(ShaderProfile) * sizeof(CHAR), WorkerInput);
	WorkerInputAppendValue(CompileFlags, WorkerInput);
	WorkerInputAppendMemory(IncludePath, appStrlen(IncludePath) * sizeof(CHAR), WorkerInput);

	Environment.AddIncludesForWorker(WorkerInput);

	INT NumMacros = Macros.Num() - 1;
	WorkerInputAppendValue(NumMacros, WorkerInput);

	for (INT MacroIndex = 0; MacroIndex < Macros.Num() - 1; MacroIndex++)
	{
		D3D_SHADER_MACRO CurrentMacro = Macros(MacroIndex);
		check( CurrentMacro.Name);
		WorkerInputAppendMemory(CurrentMacro.Name, appStrlen(CurrentMacro.Name), WorkerInput);
		WorkerInputAppendMemory(CurrentMacro.Definition, appStrlen(CurrentMacro.Definition), WorkerInput);
	}

	// Invoke the worker
	GShaderCompilingThreadManager->BeginWorkerCompile(BatchedJob);
}

#endif

/** Processes the results of a D3D9 shader compilation. */
static UBOOL FinishCompilingD3D9Shader(
	UBOOL bShaderCompileSucceeded,
	FShaderTarget Target,
	const TArray<FD3D9ConstantDesc>& Constants,
	const FString& DisassemblyString,
	const TArray<FString>& FilteredErrors,
	FShaderCompilerOutput& Output)
{
	for (INT ErrorIndex = 0; ErrorIndex < FilteredErrors.Num(); ErrorIndex++)
	{
		const FString& CurrentError = FilteredErrors(ErrorIndex);
		FShaderCompilerError NewError;
		// Extract the filename and line number from the shader compiler error message for PC whose format is:
		// "d:\UnrealEngine3\Binaries\memory(210,5): error X3004: undeclared identifier 'LightTransfer'"
		INT FirstParenIndex = CurrentError.InStr(TEXT("("));
		INT LastParenIndex = CurrentError.InStr(TEXT("):"));
		if (FirstParenIndex != INDEX_NONE 
			&& LastParenIndex != INDEX_NONE
			&& LastParenIndex > FirstParenIndex)
		{
			NewError.ErrorFile = CurrentError.Left(FirstParenIndex);
			NewError.ErrorLineString = CurrentError.Mid(FirstParenIndex + 1, LastParenIndex - FirstParenIndex - appStrlen(TEXT("(")));
			NewError.StrippedErrorMessage = CurrentError.Right(CurrentError.Len() - LastParenIndex - appStrlen(TEXT("):")));
		}
		else
		{
			NewError.StrippedErrorMessage = CurrentError;
		}
		Output.Errors.AddItem(NewError);
	}

	UINT NumInstructions = 0;
	if (bShaderCompileSucceeded)
	{
		// Extract the instruction count from the disassembly text.
		if (Parse(
			*DisassemblyString,
			TEXT("// approximately "),
			(DWORD&)NumInstructions
			))
		{
			// Fail compilation if the shader used more than the minimum number of instructions available in Shader Model 3.0 for both pixel and vertex shaders.
			// Instruction count for SM 3.0 is only validated at runtime (CreateVertex/PixelShader), this check catches the incompatibility early,
			// Since some older SM3.0 cards only support 544 instructions (Geforce 7900 GT, others) and we only compile one version for all SM3 targets.
			if (NumInstructions > 512 && Target.Platform == SP_PCD3D_SM3)
			{
				bShaderCompileSucceeded = FALSE;
				FShaderCompilerError NewError;
				NewError.StrippedErrorMessage = FString::Printf(TEXT("Shader uses too many instructions for Shader Model 3.0! (Used %u, Minimum guaranteed in SM3.0 is 512)"), NumInstructions);
				Output.Errors.AddItem(NewError);
			}
		}

		const TCHAR* ConstantIdentifier = TEXT(" c");
		INT ConstantRegisterIndex = DisassemblyString.InStr(ConstantIdentifier);
		INT LargestConstantRegister = 0;
		// Search through the asm text for the largest referenced constant register
		while (ConstantRegisterIndex != INDEX_NONE)
		{
			INT ConstantRegisterEndIndex = ConstantRegisterIndex + appStrlen(ConstantIdentifier);
			// Find the index just after the last digit
			while (ConstantRegisterEndIndex <= DisassemblyString.Len() && appIsDigit(DisassemblyString[ConstantRegisterEndIndex]))
			{
				ConstantRegisterEndIndex++;
			}
			if (ConstantRegisterEndIndex != ConstantRegisterIndex + appStrlen(ConstantIdentifier))
			{
				// Extract the constant number string
				const FString RegisterNumString = DisassemblyString.Mid(ConstantRegisterIndex + appStrlen(ConstantIdentifier), ConstantRegisterEndIndex - (ConstantRegisterIndex + appStrlen(ConstantIdentifier)));
				const INT RegisterIndex = appAtoi(*RegisterNumString);
				// Keep track of the largest register index
				LargestConstantRegister = Max(LargestConstantRegister, RegisterIndex);
			}
			// Find the next register reference
			ConstantRegisterIndex = DisassemblyString.InStr(ConstantIdentifier, FALSE, FALSE, ConstantRegisterIndex + appStrlen(ConstantIdentifier));
		}
		if (Target.Frequency == SF_Vertex && Target.Platform == SP_PCD3D_SM3 && LargestConstantRegister > 255)
		{
			// Fail compilation if the vertex shader used more than the minimum number of float constant registers available in Shader Model 3.0.
			// Vertex shader constant count for SM 3.0 is only validated at runtime (CreateVertex/PixelShader) based on the value of D3DCAPS9.MaxVertexShaderConst.
			// This check catches the incompatibility early.
			bShaderCompileSucceeded = FALSE;
			FShaderCompilerError NewError;
			NewError.StrippedErrorMessage = FString::Printf(TEXT("Vertex shader uses too many constant registers for Shader Model 3.0! (Used %u, Minimum guaranteed in VS3.0 is 256)"), LargestConstantRegister + 1);
			Output.Errors.AddItem(NewError);
		}
	}

	if (bShaderCompileSucceeded)
	{
		// If the shader compile succeeded then this should contain the bytecode
		check(Output.Code.Num() > 0);

		// Map each constant in the table.
		for(INT ConstantIndex = 0;ConstantIndex < Constants.Num();ConstantIndex++)
		{
			// Read the constant description.
			const FD3D9ConstantDesc& Constant = Constants(ConstantIndex);

			if(Constant.bIsSampler)
			{
				Output.ParameterMap.AddParameterAllocation(
					ANSI_TO_TCHAR(Constant.Name),
					0,
					Constant.RegisterIndex,
					Constant.RegisterCount,
					Constant.RegisterIndex
					);
			}
			else
			{
				Output.ParameterMap.AddParameterAllocation(
					ANSI_TO_TCHAR(Constant.Name),
					0,
					Constant.RegisterIndex * sizeof(FLOAT) * 4,
					Constant.RegisterCount * sizeof(FLOAT) * 4,
					0
					);
			}
		}

		// Pass the target through to the output.
		Output.Target = Target;
		Output.NumInstructions = NumInstructions;
	}
	return bShaderCompileSucceeded;
}

/** Reads the worker outputs and forwards them to FinishCompilingD3D9Shader. */
UBOOL D3D9FinishCompilingShaderThroughWorker(
	FShaderTarget Target,
	INT& CurrentPosition,
	const TArray<BYTE>& WorkerOutput,
	FShaderCompilerOutput& Output)
{
	const BYTE D3D9ShaderCompileWorkerOutputVersion = 1;
	// Read the worker output in the same format that it was written
	BYTE ReadVersion;
	WorkerOutputReadValue(ReadVersion, CurrentPosition, WorkerOutput);
	check(ReadVersion == D3D9ShaderCompileWorkerOutputVersion);
	EWorkerJobType OutJobType;
	WorkerOutputReadValue(OutJobType, CurrentPosition, WorkerOutput);
	check(OutJobType == WJT_D3D9Shader);
	HRESULT CompileResult;
	WorkerOutputReadValue(CompileResult, CurrentPosition, WorkerOutput);
	UINT ByteCodeLength;
	WorkerOutputReadValue(ByteCodeLength, CurrentPosition, WorkerOutput);
	Output.Code.Empty(ByteCodeLength);
	Output.Code.Add(ByteCodeLength);
	if (ByteCodeLength > 0)
	{
		WorkerOutputReadMemory(&Output.Code(0), Output.Code.Num(), CurrentPosition, WorkerOutput);
	}
	UINT ErrorStringLength;
	WorkerOutputReadValue(ErrorStringLength, CurrentPosition, WorkerOutput);
	
	FString ErrorString;
	if (ErrorStringLength > 0)
	{
		ANSICHAR* ErrorBuffer = new ANSICHAR[ErrorStringLength + 1];
		WorkerOutputReadMemory(ErrorBuffer, ErrorStringLength, CurrentPosition, WorkerOutput);
		ErrorBuffer[ErrorStringLength] = 0;
		ErrorString = FString(ANSI_TO_TCHAR(ErrorBuffer));
		delete [] ErrorBuffer;
	}	

	UINT ConstantArrayLength;
	WorkerOutputReadValue(ConstantArrayLength,CurrentPosition,WorkerOutput);

	TArray<FD3D9ConstantDesc> Constants;
	if(ConstantArrayLength > 0)
	{
		const INT NumConstants = ConstantArrayLength / sizeof(FD3D9ConstantDesc);
		Constants.Empty(NumConstants);
		Constants.Add(NumConstants);
		WorkerOutputReadMemory(&Constants(0),ConstantArrayLength,CurrentPosition,WorkerOutput);
	}

	UINT DisassemblyStringLength;
	WorkerOutputReadValue(DisassemblyStringLength, CurrentPosition, WorkerOutput);

	FString DisassemblyString;
	if (DisassemblyStringLength > 0)
	{
		ANSICHAR* DisassemblyStringAnsi = new ANSICHAR[DisassemblyStringLength + 1];
		WorkerOutputReadMemory(DisassemblyStringAnsi, DisassemblyStringLength, CurrentPosition, WorkerOutput);
		DisassemblyStringAnsi[DisassemblyStringLength] = 0;
		DisassemblyString = FString(ANSI_TO_TCHAR(DisassemblyStringAnsi));
		delete [] DisassemblyStringAnsi;
	}	

	UBOOL bShaderCompileSucceeded = TRUE;
	TArray<FString> FilteredErrors;
	if (FAILED(CompileResult))
	{
		// Copy the error text to the output.
		if (ErrorString.Len() > 0)
		{
			D3D9FilterShaderCompileWarnings(ErrorString, FilteredErrors);
		}
		else
		{
			FilteredErrors.AddItem(TEXT("Compile Failed without warnings!"));
		}

		bShaderCompileSucceeded = FALSE;
	}
	else
	{
		bShaderCompileSucceeded = TRUE;
	}

	return FinishCompilingD3D9Shader(bShaderCompileSucceeded, Target, Constants, DisassemblyString, FilteredErrors, Output);
}

/**
 * The HLSL shader compiler.
 * If this is a multi threaded compile, this function merely enqueues a compilation job.
 */ 
UBOOL D3D9BeginCompileShader(
	INT JobId, 
	UINT ThreadId,
	const TCHAR* SourceFilename,
	const TCHAR* FunctionName,
	FShaderTarget Target,
	const FShaderCompilerEnvironment& Environment,
	FShaderCompilerOutput& Output,
	UBOOL bDebugDump = FALSE,
	const TCHAR* ShaderSubDir = NULL
	)
{
	// ShaderSubDir must be valid if we are dumping debug shader data
	checkSlow(!bDebugDump || ShaderSubDir != NULL);
	// Must not be doing a multithreaded compile if we are dumping debug shader data
	checkSlow(!bDebugDump || !GShaderCompilingThreadManager->IsMultiThreadedCompile());

	TArray<FD3D9ConstantDesc> Constants;
	FString DisassemblyString;

	// Translate the input environment's definitions to D3D_SHADER_MACROs.
	TArray<D3D_SHADER_MACRO> Macros;
	for(TMap<FName,FString>::TConstIterator DefinitionIt(Environment.Definitions);DefinitionIt;++DefinitionIt)
	{
		FString Name = DefinitionIt.Key().ToString();
		FString Definition = DefinitionIt.Value();

		D3D_SHADER_MACRO* Macro = new(Macros) D3D_SHADER_MACRO;
		Macro->Name = new ANSICHAR[Name.Len() + 1];
		appStrncpyANSI( (ANSICHAR*)Macro->Name, TCHAR_TO_ANSI(*Name), Name.Len()+1 );
		Macro->Definition = new ANSICHAR[Definition.Len() + 1];
		appStrncpyANSI( (ANSICHAR*)Macro->Definition, TCHAR_TO_ANSI(*Definition), Definition.Len()+1 );
	}
	
	// set the COMPILER type
	D3D_SHADER_MACRO* Macro = new(Macros) D3D_SHADER_MACRO;
#define COMPILER_NAME "COMPILER_HLSL"
	Macro->Name = appStrcpyANSI(
		new ANSICHAR[strlen(COMPILER_NAME) + 1], 
		strlen(COMPILER_NAME) + 1,
		COMPILER_NAME
		);
	Macro->Definition = appStrcpyANSI(new ANSICHAR[2], 2, "1");
	
	DWORD CompileFlags = D3DCOMPILE_ENABLE_BACKWARDS_COMPATIBILITY;
	if (DEBUG_SHADERS) 
	{
		//add the debug flags
		CompileFlags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
	}

	for(INT FlagIndex = 0;FlagIndex < Environment.CompilerFlags.Num();FlagIndex++)
	{
		//accumulate flags set by the shader
		CompileFlags |= TranslateCompilerFlag(Environment.CompilerFlags(FlagIndex));
	}

	UBOOL bShaderCompileSucceeded = FALSE;
	const FString ShaderPath = appShaderDir();
	const FString PreprocessorOutputDir = ShaderPath * ShaderPlatformToText((EShaderPlatform)Target.Platform) * FString(ShaderSubDir);

	TCHAR ShaderProfile[32];
	TArray<FString> FilteredErrors;
	{
		//set defines and profiles for the appropriate shader paths
#if UE3_RETAIL_NATIVE_LOOKUP
		const UBOOL bShaderModel2 = Target.Platform == SP_PCD3D_SM2;
		check(bShaderModel2 || Target.Platform == SP_PCD3D_SM3);
		check(Target.Frequency == SF_Pixel || Target.Frequency == SF_Vertex);
		if (Target.Frequency == SF_Pixel)
		{
			appStrcpy(ShaderProfile, bShaderModel2 ? TEXT("ps_2_0") : TEXT("ps_3_0"));
		}
		else
		{
			appStrcpy(ShaderProfile, bShaderModel2 ? TEXT("vs_2_0") : TEXT("vs_3_0"));
		}
		if (bShaderModel2)
		{
			D3D_SHADER_MACRO* Blending = new(Macros) D3D_SHADER_MACRO;
			Blending->Name = appStrcpyANSI(new ANSICHAR[sizeof("SUPPORTS_FP_BLENDING")],
				sizeof("SUPPORTS_FP_BLENDING"), "SUPPORTS_FP_BLENDING");
			Blending->Definition = appStrcpyANSI(new ANSICHAR[2], 2, "0");

			D3D_SHADER_MACRO* ShaderModel = new(Macros) D3D_SHADER_MACRO;
			ShaderModel->Name = appStrcpyANSI(new ANSICHAR[sizeof("SM2_PROFILE")],
				sizeof("SM2_PROFILE"), "SM2_PROFILE");
			ShaderModel->Definition = appStrcpyANSI(new ANSICHAR[2], 2, "1");
		}
#else
		check(Target.Platform == SP_PCD3D_SM3);
		if (Target.Frequency == SF_Pixel)
		{
			appStrcpy(ShaderProfile, TEXT("ps_3_0"));
		}
		else
		{
			// ShouldCache() on DX9 should not allow other shaders than VS and PS
			check(Target.Frequency == SF_Vertex);

			appStrcpy(ShaderProfile, TEXT("vs_3_0"));
		}

		// Set SM3_PROFILE, which indicates that we are compiling for sm3.  
		D3D_SHADER_MACRO* MacroSM3Profile = new(Macros) D3D_SHADER_MACRO;
		MacroSM3Profile->Name = appStrcpyANSI(
			new ANSICHAR[strlen("SM3_PROFILE") + 1], 
			strlen("SM3_PROFILE") + 1,
			"SM3_PROFILE"
			);
		MacroSM3Profile->Definition = appStrcpyANSI(new ANSICHAR[2], 2, "1");
#endif

		// Add a define that indicates whether the compiler supports attributes such as [unroll]
		D3D_SHADER_MACRO* MacroCompilerSupportsAttributes = new(Macros) D3D_SHADER_MACRO;
		MacroCompilerSupportsAttributes->Name = appStrcpyANSI(
			new ANSICHAR[strlen("COMPILER_SUPPORTS_ATTRIBUTES") + 1], 
			strlen("COMPILER_SUPPORTS_ATTRIBUTES") + 1,
			"COMPILER_SUPPORTS_ATTRIBUTES"
			);
		MacroCompilerSupportsAttributes->Definition = appStrcpyANSI(new ANSICHAR[2], 2, "1");

		// Terminate the Macros list.
		D3D_SHADER_MACRO* TerminatorMacro = new(Macros) D3D_SHADER_MACRO;
		TerminatorMacro->Name = NULL;
		TerminatorMacro->Definition = NULL;

#if !UE3_RETAIL_NATIVE_LOOKUP
		// If this is a multi threaded compile, we must use the worker, otherwise compile the shader directly.
		if (GShaderCompilingThreadManager->IsMultiThreadedCompile())
		{
			D3D9BeginCompileShaderThroughWorker(
				JobId,
				ThreadId,
				SourceFilename,
				TCHAR_TO_ANSI(FunctionName),
				TCHAR_TO_ANSI(ShaderProfile),
				TCHAR_TO_ANSI(*ShaderPath),
				CompileFlags,
				Environment,
				Macros
				);

			// The job has been enqueued, compilation results are not known yet
			bShaderCompileSucceeded = TRUE;
		}
		else
#endif
		{
			bShaderCompileSucceeded = D3D9CompileShaderThroughDll(
				SourceFilename,
				FunctionName,
				ShaderProfile,
				CompileFlags,
				Environment,
				Output,
				Macros,
				Constants,
				DisassemblyString,
				FilteredErrors
				);

			// Process compilation results
			bShaderCompileSucceeded = FinishCompilingD3D9Shader(bShaderCompileSucceeded, Target, Constants, DisassemblyString, FilteredErrors, Output);
		}
	}

	// If we are dumping out preprocessor data
	// @todo - also dump out shader data when compilation fails
	if (bDebugDump)
	{
		// just in case the preprocessed shader dir has not been created yet
		GFileManager->MakeDirectory( *PreprocessorOutputDir, TRUE );

		// save out include files from the environment definitions
		// Note: Material.usf and VertexFactory.usf vary between materials/vertex factories
		// this is handled because fxc will search for the includes in the same directory as the main shader before searching the include path 
		// otherwise it would find a stale Material.usf and VertexFactory.usf left behind by other platforms
		for(TMap<FString,FString>::TConstIterator IncludeIt(Environment.IncludeFiles); IncludeIt; ++IncludeIt)
		{
			FString IncludePath = PreprocessorOutputDir * IncludeIt.Key();
			appSaveStringToFile(IncludeIt.Value(), *IncludePath);
		}

		const FString SourceFile = LoadShaderSourceFile(SourceFilename);
		const FString SaveFileName = PreprocessorOutputDir * SourceFilename;
		appSaveStringToFile(SourceFile, *(SaveFileName + TEXT(".usf")));

		// dump the preprocessed shader
		FD3DIncludeEnvironment IncludeEnvironment(Environment);
		D3D9PreProcessShader(SourceFilename, SourceFile, Macros, IncludeEnvironment, *PreprocessorOutputDir);

		FString AbsoluteShaderPath = FString(appBaseDir()) * PreprocessorOutputDir;
		FString AbsoluteIncludePath = FString(appBaseDir()) * ShaderPath;
		// get the fxc command line
		FString FXCCommandline = D3D9CreateShaderCompileCommandLine(
			AbsoluteShaderPath * SourceFilename + TEXT(".usf"), 
			AbsoluteIncludePath, 
			FunctionName, 
			ShaderProfile,
			&Macros(0),
			CompileFlags,
			FALSE);

		appSaveStringToFile(FXCCommandline, *(SaveFileName + TEXT(".bat")));

		// get the fxc command line
		FString PreprocessedFXCCommandline = D3D9CreateShaderCompileCommandLine(
			FString(SourceFilename) + TEXT(".pre"), 
			AbsoluteIncludePath, 
			FunctionName, 
			ShaderProfile,
			&Macros(0),
			CompileFlags,
			TRUE);

		appSaveStringToFile(PreprocessedFXCCommandline, *(SaveFileName + TEXT("PRE.bat")));

		appSaveStringToFile(DisassemblyString, *(PreprocessorOutputDir * SourceFilename + TEXT(".asm")));
	}
	
	// Free temporary strings allocated for the macros.
	for(INT MacroIndex = 0;MacroIndex < Macros.Num();MacroIndex++)
	{
		delete [] Macros(MacroIndex).Name;
		delete [] Macros(MacroIndex).Definition;
	}

	return bShaderCompileSucceeded;
}

#endif
