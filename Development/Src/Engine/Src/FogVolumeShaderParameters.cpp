/*=============================================================================
	FogVolumeShaderParameters.cpp: Fog volume shader bindings.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ScenePrivate.h"

/*-----------------------------------------------------------------------------
FFogVolumeShaderParameters
-----------------------------------------------------------------------------*/

/** Binds the parameters */
void FFogVolumeShaderParameters::Bind(const FShaderParameterMap& ParameterMap)
{
	FirstDensityFunctionParameter.Bind(ParameterMap,TEXT("FirstDensityFunctionParameters"),TRUE);
	SecondDensityFunctionParameter.Bind(ParameterMap,TEXT("SecondDensityFunctionParameters"),TRUE);
	StartDistanceParameter.Bind(ParameterMap,TEXT("StartDistance"),TRUE);
	FogVolumeBoxMinParameter.Bind(ParameterMap,TEXT("FogVolumeBoxMin"),TRUE);
	FogVolumeBoxMaxParameter.Bind(ParameterMap,TEXT("FogVolumeBoxMax"),TRUE);
	ApproxFogColorParameter.Bind(ParameterMap,TEXT("ApproxFogColor"),TRUE);
}

/** Sets the parameters on the input VertexShader, using fog volume data from the input DensitySceneInfo. */
void FFogVolumeShaderParameters::SetVertexShader(
	const FSceneView& View,
	const FMaterialRenderProxy* MaterialRenderProxy, 
	FShader* VertexShader, 
	const FFogVolumeDensitySceneInfo* FogVolumeSceneInfo
	) const
{
	Set(View, MaterialRenderProxy, VertexShader->GetVertexShader(), FogVolumeSceneInfo);
}

#if WITH_D3D11_TESSELLATION && !UE3_RETAIL_NATIVE_LOOKUP
/** Sets the parameters on the input DomainShader, using fog volume data from the input DensitySceneInfo. */
void FFogVolumeShaderParameters::SetDomainShader(
	const FSceneView& View,
	const FMaterialRenderProxy* MaterialRenderProxy, 
	FShader* DomainShader, 
	const FFogVolumeDensitySceneInfo* FogVolumeSceneInfo
	) const
{
	Set(View, MaterialRenderProxy, DomainShader->GetDomainShader(), FogVolumeSceneInfo);
}
#endif

/** Sets the parameters on the input Shader, using fog volume data from the input DensitySceneInfo. */
template<typename ShaderRHIParamRef>
void FFogVolumeShaderParameters::Set(
	const FSceneView& View,
	const FMaterialRenderProxy* MaterialRenderProxy, 
	ShaderRHIParamRef Shader, 
	const FFogVolumeDensitySceneInfo* FogVolumeSceneInfo
	) const
{
	if (FogVolumeSceneInfo)
	{
		SetShaderValue( Shader, FirstDensityFunctionParameter, FogVolumeSceneInfo->GetFirstDensityFunctionParameters(View));
		SetShaderValue( Shader, SecondDensityFunctionParameter, FogVolumeSceneInfo->GetSecondDensityFunctionParameters(View));
		SetShaderValue( Shader, StartDistanceParameter, FogVolumeSceneInfo->StartDistance);
		SetShaderValue( Shader, ApproxFogColorParameter, FogVolumeSceneInfo->ApproxFogColor);
#if UE3_RETAIL_NATIVE_LOOKUP
		SetShaderValue( Shader, FogVolumeBoxMinParameter, FogVolumeSceneInfo->VolumeBounds.Min);
		SetShaderValue( Shader, FogVolumeBoxMaxParameter, FogVolumeSceneInfo->VolumeBounds.Max);
#else
		SetShaderValue( Shader, FogVolumeBoxMinParameter, FogVolumeSceneInfo->VolumeBounds.Min + View.PreViewTranslation);
		SetShaderValue( Shader, FogVolumeBoxMaxParameter, FogVolumeSceneInfo->VolumeBounds.Max + View.PreViewTranslation);
#endif
	}
	else
	{
		SetShaderValue( Shader, FirstDensityFunctionParameter, FVector4(0.0f, 0.0f, 0.0f, 0.0f));
		SetShaderValue( Shader, SecondDensityFunctionParameter, FVector4(0.0f, 0.0f, 0.0f, 0.0f));
		SetShaderValue( Shader, StartDistanceParameter, 0.0f);
		SetShaderValue( Shader, ApproxFogColorParameter, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
		SetShaderValue( Shader, FogVolumeBoxMinParameter, FVector(0.0f, 0.0f, 0.0f));
		SetShaderValue( Shader, FogVolumeBoxMaxParameter, FVector(0.0f, 0.0f, 0.0f));
	}
}

/** Serializer */
FArchive& operator<<(FArchive& Ar,FFogVolumeShaderParameters& Parameters)
{
	Ar << Parameters.FirstDensityFunctionParameter;
	Ar << Parameters.SecondDensityFunctionParameter;
	Ar << Parameters.StartDistanceParameter;
	Ar << Parameters.FogVolumeBoxMinParameter;
	Ar << Parameters.FogVolumeBoxMaxParameter;
	Ar << Parameters.ApproxFogColorParameter;
	return Ar;
}
