/*=============================================================================
	HeightFogShaderParameters.cpp: Height fog shader bindings.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ScenePrivate.h"

/** Binds the parameters. */
void FExponentialHeightFogShaderParameters::Bind(const FShaderParameterMap& ParameterMap)
{
	ExponentialFogParameters.Bind(ParameterMap,TEXT("SharedFogParameter0"), TRUE);
	ExponentialFogColorParameter.Bind(ParameterMap,TEXT("SharedFogParameter1"), TRUE);
	LightInscatteringColorParameter.Bind(ParameterMap,TEXT("SharedFogParameter2"), TRUE);
	LightVectorParameter.Bind(ParameterMap,TEXT("SharedFogParameter3"), TRUE);
}

/** Serializer. */
FArchive& operator<<(FArchive& Ar,FExponentialHeightFogShaderParameters& Parameters)
{
	Ar << Parameters.ExponentialFogParameters;
	Ar << Parameters.ExponentialFogColorParameter;
	Ar << Parameters.LightInscatteringColorParameter;
	Ar << Parameters.LightVectorParameter;
	return Ar;
}

/** Binds the parameters. */
void FHeightFogShaderParameters::Bind(const FShaderParameterMap& ParameterMap)
{
#if UE3_RETAIL_NATIVE_LOOKUP
	FogMinHeightParameter.Bind(ParameterMap,TEXT("FogMinHeight"), TRUE);
	FogMaxHeightParameter.Bind(ParameterMap,TEXT("FogMaxHeight"), TRUE);
	FogDistanceScaleParameter.Bind(ParameterMap,TEXT("FogDistanceScale"), TRUE);
	FogExtinctionDistanceParameter.Bind(ParameterMap,TEXT("FogExtinctionDistance"), TRUE);
	FogInScatteringParameter.Bind(ParameterMap,TEXT("FogInScattering"), TRUE);
	FogStartDistanceParameter.Bind(ParameterMap,TEXT("FogStartDistance"), TRUE);
#else
	bUseExponentialHeightFogParameter.Bind(ParameterMap,TEXT("bUseExponentialHeightFog"), TRUE);
	FogMinHeightParameter.Bind(ParameterMap,TEXT("SharedFogParameter3"), TRUE);
	FogMaxHeightParameter.Bind(ParameterMap,TEXT("FogMaxHeight"), TRUE);
	FogDistanceScaleParameter.Bind(ParameterMap,TEXT("SharedFogParameter0"), TRUE);
	FogExtinctionDistanceParameter.Bind(ParameterMap,TEXT("SharedFogParameter1"), TRUE);
	FogInScatteringParameter.Bind(ParameterMap,TEXT("FogInScattering"), TRUE);
	FogStartDistanceParameter.Bind(ParameterMap,TEXT("SharedFogParameter2"), TRUE);
	ExponentialParameters.Bind(ParameterMap);
#endif
}

static const FLOAT DefaultFogParameters[4] = { 0.f, 0.f, 0.f, 0.f };
static const FLOAT DefaultFogExtinctionDistance[4] = { FLT_MAX, FLT_MAX, FLT_MAX, FLT_MAX };
static const FLinearColor DefaultFogInScattering[4] = { FLinearColor::Black, FLinearColor::Black, FLinearColor::Black, FLinearColor::Black };

/** 
* Sets the parameter values, this must be called before rendering the primitive with the shader applied. 
* @param Shader - the shader to set the parameters on
*/
template<typename ShaderRHIParamRef>
void FHeightFogShaderParameters::Set(
	const FVertexFactory* VertexFactory, 
	const FMaterialRenderProxy* MaterialRenderProxy, 
	const FMaterial& Material,
	const FSceneView* View, 
	const UBOOL bAllowGlobalFog, 
	ShaderRHIParamRef Shader) const
{
	const FViewInfo* ViewInfo = static_cast<const FViewInfo*>(View);

#if UE3_RETAIL_NATIVE_LOOKUP
	if (!MaterialRenderProxy->GetMaterial()->IsDecalMaterial())
#else
	// Set the fog constants.
	//@todo - translucent decals on translucent receivers currently don't handle fog
	if ( bAllowGlobalFog && ( Material.AllowsFog() && !(VertexFactory->IsDecalFactory() && VertexFactory->IsGPUSkinned()) ))
#endif
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		SetShaderValue(Shader, bUseExponentialHeightFogParameter, ViewInfo->bRenderExponentialFog ? 1.0f : 0.0f);
		
		if (ViewInfo->bRenderExponentialFog)
		{
			SetShaderValue(Shader, ExponentialParameters.ExponentialFogParameters, ViewInfo->ExponentialFogParameters);
			SetShaderValue(Shader, ExponentialParameters.ExponentialFogColorParameter, FVector4(ViewInfo->ExponentialFogColor, 1.0f - ViewInfo->FogMaxOpacity));
			SetShaderValue(Shader, ExponentialParameters.LightInscatteringColorParameter, ViewInfo->LightInscatteringColor);
			SetShaderValue(Shader, ExponentialParameters.LightVectorParameter, ViewInfo->DominantDirectionalLightDirection);
		}
		else
#endif
		{
#if UE3_RETAIL_NATIVE_LOOKUP
			SetShaderValue(Shader,FogMinHeightParameter,ViewInfo->HeightFogParams.FogMinHeight);
			SetShaderValue(Shader,FogMaxHeightParameter,ViewInfo->HeightFogParams.FogMaxHeight);
#else
			TStaticArray<FLOAT,4> TranslatedMinHeight;
			TStaticArray<FLOAT,4> TranslatedMaxHeight;
			for(UINT LayerIndex = 0;LayerIndex < 4;++LayerIndex)
			{
				TranslatedMinHeight[LayerIndex] = ViewInfo->HeightFogParams.FogMinHeight[LayerIndex] + View->PreViewTranslation.Z;
				TranslatedMaxHeight[LayerIndex] = ViewInfo->HeightFogParams.FogMaxHeight[LayerIndex] + View->PreViewTranslation.Z;
			}

			SetShaderValue(Shader,FogMinHeightParameter,TranslatedMinHeight);
			SetShaderValue(Shader,FogMaxHeightParameter,TranslatedMaxHeight);
#endif
			SetShaderValue(Shader,FogInScatteringParameter,ViewInfo->HeightFogParams.FogInScattering);
			SetShaderValue(Shader,FogDistanceScaleParameter,ViewInfo->HeightFogParams.FogDistanceScale);
			SetShaderValue(Shader,FogExtinctionDistanceParameter,ViewInfo->HeightFogParams.FogExtinctionDistance);
			SetShaderValue(Shader,FogStartDistanceParameter,ViewInfo->HeightFogParams.FogStartDistance);
		}
	}
	else
	{
		// Set the default values which effectively disable vertex fog
#if !UE3_RETAIL_NATIVE_LOOKUP
		SetShaderValue(Shader,bUseExponentialHeightFogParameter, 0.0f);
#endif
		SetShaderValue(Shader,FogMinHeightParameter,DefaultFogParameters);
		SetShaderValue(Shader,FogMaxHeightParameter,DefaultFogParameters);
		SetShaderValue(Shader,FogInScatteringParameter,DefaultFogInScattering);
		SetShaderValue(Shader,FogDistanceScaleParameter,DefaultFogParameters);
		SetShaderValue(Shader,FogExtinctionDistanceParameter,DefaultFogExtinctionDistance);
		SetShaderValue(Shader,FogStartDistanceParameter,DefaultFogParameters);
	}
}

/** 
* Sets the parameter values, this must be called before rendering the primitive with the shader applied. 
* @param VertexShader - the vertex shader to set the parameters on
*/
void FHeightFogShaderParameters::SetVertexShader(
	const FVertexFactory* VertexFactory, 
	const FMaterialRenderProxy* MaterialRenderProxy,
	const FMaterial& Material,
	const FSceneView* View,
	const UBOOL bAllowGlobalFog,
	FShader* VertexShader) const
{
	Set(VertexFactory, MaterialRenderProxy,Material,View,bAllowGlobalFog,VertexShader->GetVertexShader());
}

#if WITH_D3D11_TESSELLATION
/** 
* Sets the parameter values, this must be called before rendering the primitive with the shader applied. 
* @param DomainShader - the vertex shader to set the parameters on
*/
void FHeightFogShaderParameters::SetDomainShader(
	const FVertexFactory* VertexFactory, 
	const FMaterialRenderProxy* MaterialRenderProxy,
	const FMaterial& Material,
	const FSceneView* View,
	FShader* DomainShader) const
{
	const UBOOL bAllowGlobalFog = FALSE;
	Set(VertexFactory, MaterialRenderProxy,Material,View,bAllowGlobalFog,DomainShader->GetDomainShader());
}
#endif

/** Serializer. */
FArchive& operator<<(FArchive& Ar,FHeightFogShaderParameters& Parameters)
{
#if UE3_RETAIL_NATIVE_LOOKUP
	if (Ar.Ver() >= VER_GLOBAL_SHADER_FILE)
#endif
	{
		Ar << Parameters.bUseExponentialHeightFogParameter;
	}
	Ar << Parameters.FogDistanceScaleParameter;
	Ar << Parameters.FogExtinctionDistanceParameter;
	Ar << Parameters.FogMinHeightParameter;
	Ar << Parameters.FogMaxHeightParameter;
	Ar << Parameters.FogInScatteringParameter;
	Ar << Parameters.FogStartDistanceParameter;
#if UE3_RETAIL_NATIVE_LOOKUP
	if (Ar.Ver() >= VER_GLOBAL_SHADER_FILE)
#endif
	{
		Ar << Parameters.ExponentialParameters;
	}
	return Ar;
}
