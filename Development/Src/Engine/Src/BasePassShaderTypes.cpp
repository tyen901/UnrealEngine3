/*=============================================================================
	BasePassShaderTypes.cpp: Base pass shader type registration.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ScenePrivate.h"

#if UE3_RETAIL_NATIVE_LOOKUP
namespace
{
constexpr INT RetailBasePassVertexShaderMinLicenseeVersion = 40;
constexpr INT RetailBasePassPixelShaderMinLicenseeVersion = 43;
}

#define IMPLEMENT_RETAIL_BASEPASS_SHADER_TYPE(ShaderClass, Source, Frequency, LicenseeVersion) \
	template<> FMeshMaterialShaderType ShaderClass::StaticType( \
		TEXT(#ShaderClass), Source, TEXT("Main"), Frequency, \
		VER_DIFFUSEPOWER_DEFAULT, LicenseeVersion, \
		ShaderClass::ConstructSerializedInstance, ShaderClass::ConstructCompiledInstance, \
		ShaderClass::ModifyCompilationEnvironment, ShaderClass::ShouldCache);

#define IMPLEMENT_RETAIL_BASEPASS_VERTEX_SHADER(LightMapPolicy, FogPolicy) \
	typedef TBasePassVertexShader<LightMapPolicy,FogPolicy> TBasePassVertexShader##LightMapPolicy##FogPolicy; \
	IMPLEMENT_RETAIL_BASEPASS_SHADER_TYPE(TBasePassVertexShader##LightMapPolicy##FogPolicy, \
		TEXT("BasePassVertexShader"), SF_Vertex, RetailBasePassVertexShaderMinLicenseeVersion)

#define IMPLEMENT_RETAIL_BASEPASS_VERTEX_SHADERS(LightMapPolicy) \
	IMPLEMENT_RETAIL_BASEPASS_VERTEX_SHADER(LightMapPolicy, FNoDensityPolicy) \
	IMPLEMENT_RETAIL_BASEPASS_VERTEX_SHADER(LightMapPolicy, FConstantDensityPolicy) \
	IMPLEMENT_RETAIL_BASEPASS_VERTEX_SHADER(LightMapPolicy, FLinearHalfspaceDensityPolicy) \
	IMPLEMENT_RETAIL_BASEPASS_VERTEX_SHADER(LightMapPolicy, FSphereDensityPolicy) \
	IMPLEMENT_RETAIL_BASEPASS_VERTEX_SHADER(LightMapPolicy, FConeDensityPolicy)

#define IMPLEMENT_RETAIL_BASEPASS_PIXEL_SHADER(LightMapPolicy, Suffix, Sky, Bicubic) \
	typedef TBasePassPixelShader<LightMapPolicy,Sky,Bicubic> TBasePassPixelShader##LightMapPolicy##Suffix; \
	IMPLEMENT_RETAIL_BASEPASS_SHADER_TYPE(TBasePassPixelShader##LightMapPolicy##Suffix, \
		TEXT("BasePassPixelShader"), SF_Pixel, RetailBasePassPixelShaderMinLicenseeVersion)

#define IMPLEMENT_RETAIL_BASEPASS_PIXEL_SHADERS(LightMapPolicy) \
	IMPLEMENT_RETAIL_BASEPASS_PIXEL_SHADER(LightMapPolicy, NoSkyLightBicubic, FALSE, TRUE) \
	IMPLEMENT_RETAIL_BASEPASS_PIXEL_SHADER(LightMapPolicy, SkyLightBicubic, TRUE, TRUE) \
	IMPLEMENT_RETAIL_BASEPASS_PIXEL_SHADER(LightMapPolicy, NoSkyLightNoBicubic, FALSE, FALSE) \
	IMPLEMENT_RETAIL_BASEPASS_PIXEL_SHADER(LightMapPolicy, SkyLightNoBicubic, TRUE, FALSE)

IMPLEMENT_RETAIL_BASEPASS_VERTEX_SHADERS(FNoLightMapPolicy)
IMPLEMENT_RETAIL_BASEPASS_PIXEL_SHADERS(FNoLightMapPolicy)
IMPLEMENT_RETAIL_BASEPASS_VERTEX_SHADERS(FDirectionalVertexLightMapPolicy)
IMPLEMENT_RETAIL_BASEPASS_PIXEL_SHADERS(FDirectionalVertexLightMapPolicy)
IMPLEMENT_RETAIL_BASEPASS_VERTEX_SHADERS(FSimpleVertexLightMapPolicy)
IMPLEMENT_RETAIL_BASEPASS_PIXEL_SHADERS(FSimpleVertexLightMapPolicy)
IMPLEMENT_RETAIL_BASEPASS_VERTEX_SHADERS(FDirectionalLightMapTexturePolicy)
IMPLEMENT_RETAIL_BASEPASS_PIXEL_SHADERS(FDirectionalLightMapTexturePolicy)
IMPLEMENT_RETAIL_BASEPASS_VERTEX_SHADERS(FSimpleLightMapTexturePolicy)
IMPLEMENT_RETAIL_BASEPASS_PIXEL_SHADERS(FSimpleLightMapTexturePolicy)

#undef IMPLEMENT_RETAIL_BASEPASS_PIXEL_SHADERS
#undef IMPLEMENT_RETAIL_BASEPASS_PIXEL_SHADER
#undef IMPLEMENT_RETAIL_BASEPASS_VERTEX_SHADERS
#undef IMPLEMENT_RETAIL_BASEPASS_VERTEX_SHADER
#undef IMPLEMENT_RETAIL_BASEPASS_SHADER_TYPE
#else
#if WITH_D3D11_TESSELLATION
// Typedef is necessary because the C preprocessor thinks the comma in the template parameter list is a comma in the macro parameter list.
// BasePass Vertex Shader needs to include hull and domain shaders for tessellation, these only compile for D3D11
#define IMPLEMENT_BASEPASS_VERTEXSHADER_TYPE(LightMapPolicyType,FogDensityPolicyType) \
	typedef TBasePassVertexShader<LightMapPolicyType,FogDensityPolicyType> TBasePassVertexShader##LightMapPolicyType##FogDensityPolicyType; \
	IMPLEMENT_MATERIAL_SHADER_TYPE(template<>,TBasePassVertexShader##LightMapPolicyType##FogDensityPolicyType,TEXT("BasePassVertexShader"),TEXT("Main"),SF_Vertex,0,0); \
	typedef TBasePassHullShader<LightMapPolicyType,FogDensityPolicyType> TBasePassHullShader##LightMapPolicyType##FogDensityPolicyType; \
	IMPLEMENT_MATERIAL_SHADER_TYPE(template<>,TBasePassHullShader##LightMapPolicyType##FogDensityPolicyType,TEXT("BasePassTessellationShaders"),TEXT("MainHull"),SF_Hull,0,0); \
	typedef TBasePassDomainShader<LightMapPolicyType,FogDensityPolicyType> TBasePassDomainShader##LightMapPolicyType##FogDensityPolicyType; \
	IMPLEMENT_MATERIAL_SHADER_TYPE(template<>,TBasePassDomainShader##LightMapPolicyType##FogDensityPolicyType,TEXT("BasePassTessellationShaders"),TEXT("MainDomain"),SF_Domain,0,0); 
#else

#define IMPLEMENT_BASEPASS_VERTEXSHADER_TYPE(LightMapPolicyType,FogDensityPolicyType) \
	typedef TBasePassVertexShader<LightMapPolicyType,FogDensityPolicyType> TBasePassVertexShader##LightMapPolicyType##FogDensityPolicyType; \
	IMPLEMENT_MATERIAL_SHADER_TYPE(template<>,TBasePassVertexShader##LightMapPolicyType##FogDensityPolicyType,TEXT("BasePassVertexShader"),TEXT("Main"),SF_Vertex,0,0); 
#endif

#define IMPLEMENT_BASEPASS_PIXELSHADER_TYPE(LightMapPolicyType,bEnableSkyLight,SkyLightShaderName) \
	typedef TBasePassPixelShader<LightMapPolicyType,bEnableSkyLight> TBasePassPixelShader##LightMapPolicyType##SkyLightShaderName; \
	IMPLEMENT_MATERIAL_SHADER_TYPE(template<>,TBasePassPixelShader##LightMapPolicyType##SkyLightShaderName,TEXT("BasePassPixelShader"),TEXT("Main"),SF_Pixel,VER_FIXED_TRANSLUCENT_SHADOW_FILTERING,0);

// Implement a vertex shader for each supported combination of affecting fog primitives
// These are for forward per-vertex fogging of translucency, opaque materials will always use FNoDensityPolicy
#define IMPLEMENT_BASEPASS_LIGHTMAPPED_VERTEXONLY_TYPE(LightMapPolicyType) \
	IMPLEMENT_BASEPASS_VERTEXSHADER_TYPE(LightMapPolicyType,FNoDensityPolicy); \
	IMPLEMENT_BASEPASS_VERTEXSHADER_TYPE(LightMapPolicyType,FConstantDensityPolicy); \
	IMPLEMENT_BASEPASS_VERTEXSHADER_TYPE(LightMapPolicyType,FLinearHalfspaceDensityPolicy); \
	IMPLEMENT_BASEPASS_VERTEXSHADER_TYPE(LightMapPolicyType,FSphereDensityPolicy); \
	IMPLEMENT_BASEPASS_VERTEXSHADER_TYPE(LightMapPolicyType,FConeDensityPolicy);

// Implement a pixel shader type for skylights and one without, and one vertex shader that will be shared between them
#define IMPLEMENT_BASEPASS_LIGHTMAPPED_SHADER_TYPE(LightMapPolicyType) \
	IMPLEMENT_BASEPASS_LIGHTMAPPED_VERTEXONLY_TYPE(LightMapPolicyType) \
	IMPLEMENT_BASEPASS_PIXELSHADER_TYPE(LightMapPolicyType,FALSE,NoSkyLight); \
	IMPLEMENT_BASEPASS_PIXELSHADER_TYPE(LightMapPolicyType,TRUE,SkyLight);

// Implement shader types per lightmap policy
IMPLEMENT_BASEPASS_LIGHTMAPPED_SHADER_TYPE(FNoLightMapPolicy); 
IMPLEMENT_BASEPASS_LIGHTMAPPED_SHADER_TYPE(FDirectionalVertexLightMapPolicy); 
IMPLEMENT_BASEPASS_LIGHTMAPPED_SHADER_TYPE(FSimpleVertexLightMapPolicy); 
IMPLEMENT_BASEPASS_LIGHTMAPPED_SHADER_TYPE(FDirectionalLightMapTexturePolicy); 
IMPLEMENT_BASEPASS_LIGHTMAPPED_SHADER_TYPE(FSimpleLightMapTexturePolicy); 
IMPLEMENT_BASEPASS_LIGHTMAPPED_SHADER_TYPE(FDirectionalLightLightMapPolicy); 
IMPLEMENT_BASEPASS_LIGHTMAPPED_SHADER_TYPE(FDynamicallyShadowedMultiTypeLightLightMapPolicy); 
IMPLEMENT_BASEPASS_LIGHTMAPPED_SHADER_TYPE(FSHLightAndMultiTypeLightMapPolicy); 
IMPLEMENT_BASEPASS_LIGHTMAPPED_SHADER_TYPE(FSHLightLightMapPolicy); 
#if !UE3_RETAIL_TD
IMPLEMENT_BASEPASS_LIGHTMAPPED_SHADER_TYPE(FShadowedDynamicLightDirectionalVertexLightMapPolicy);
#endif
IMPLEMENT_BASEPASS_LIGHTMAPPED_SHADER_TYPE(FShadowedDynamicLightDirectionalLightMapTexturePolicy); 
IMPLEMENT_BASEPASS_LIGHTMAPPED_SHADER_TYPE(FDistanceFieldShadowedDynamicLightDirectionalLightMapTexturePolicy);
#endif
