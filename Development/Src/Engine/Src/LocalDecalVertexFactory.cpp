/*=============================================================================
	LocalDecalVertexFactory.cpp: Local vertex factory bound to a shader that computes decal texture coordinates.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "LocalVertexFactoryShaderParms.h"
#include "LocalDecalVertexFactory.h"

/**
 * Shader parameters for use with FLocalDecalVertexFactory.
 */
class FLocalDecalVertexFactoryShaderParameters : public FLocalVertexFactoryShaderParameters
{
public:
	typedef FLocalVertexFactoryShaderParameters Super;

	/**
	 * Bind shader constants by name
	 * @param	ParameterMap - mapping of named shader constants to indices
	 */
	virtual void Bind(const FShaderParameterMap& ParameterMap)
	{
		Super::Bind( ParameterMap );
#if UE3_RETAIL_NATIVE_LOOKUP
		DecalMatrixParameter.Bind( ParameterMap, TEXT("BoneToDecal"), TRUE );
#else
		DecalMatrixParameter.Bind( ParameterMap, TEXT("DecalMatrix"), TRUE );
#endif
		DecalLocationParameter.Bind( ParameterMap, TEXT("DecalLocation"), TRUE );
		DecalOffsetParameter.Bind( ParameterMap, TEXT("DecalOffset"), TRUE );
#if !UE3_RETAIL_NATIVE_LOOKUP
		DecalLocalBinormalParameter.Bind( ParameterMap, TEXT("DecalLocalBinormal"), TRUE );
		DecalLocalTangentParameter.Bind( ParameterMap, TEXT("DecalLocalTangent"), TRUE );
		DecalLocalNormalParameter.Bind( ParameterMap, TEXT("DecalLocalNormal"), TRUE );
		DecalBlendIntervalParameter.Bind( ParameterMap, TEXT("DecalBlendInterval"), TRUE );
#endif
	}

	/**
	 * Serialize shader params to an archive
	 * @param	Ar - archive to serialize to
	 */
	virtual void Serialize(FArchive& Ar)
	{
		Super::Serialize( Ar );
		Ar << DecalMatrixParameter;
		Ar << DecalLocationParameter;
		Ar << DecalOffsetParameter;
#if !UE3_RETAIL_NATIVE_LOOKUP
		Ar << DecalLocalBinormalParameter;
		Ar << DecalLocalTangentParameter;
		Ar << DecalLocalNormalParameter;
		Ar << DecalBlendIntervalParameter;

		DecalMatrixParameter.SetShaderParamName(TEXT("DecalMatrix"));
		DecalLocationParameter.SetShaderParamName(TEXT("DecalLocation"));
		DecalOffsetParameter.SetShaderParamName(TEXT("DecalOffset"));
		DecalLocalBinormalParameter.SetShaderParamName(TEXT("DecalLocalBinormal"));
		DecalLocalTangentParameter.SetShaderParamName(TEXT("DecalLocalTangent"));
		DecalLocalNormalParameter.SetShaderParamName(TEXT("DecalLocalNormal"));
		DecalBlendIntervalParameter.SetShaderParamName(TEXT("DecalBlendInterval"));
#endif
	}

	/**
	 * Set any shader data specific to this vertex factory
	 */
	virtual void Set(FShader* VertexShader, const FVertexFactory* VertexFactory, const FSceneView& View) const
	{
		Super::Set( VertexShader, VertexFactory, View );

		const FLocalDecalVertexFactory* DecalVF = static_cast<const FLocalDecalVertexFactory*>(VertexFactory);
		SetVertexShaderValue(  VertexShader->GetVertexShader(), DecalMatrixParameter, DecalVF->GetDecalMatrix() );
		SetVertexShaderValue(  VertexShader->GetVertexShader(), DecalLocationParameter, DecalVF->GetDecalLocation() );
		SetVertexShaderValue(  VertexShader->GetVertexShader(), DecalOffsetParameter, DecalVF->GetDecalOffset() );
#if !UE3_RETAIL_NATIVE_LOOKUP
		SetVertexShaderValue(  VertexShader->GetVertexShader(), DecalLocalBinormalParameter, DecalVF->GetDecalLocalBinormal() );
		SetVertexShaderValue(  VertexShader->GetVertexShader(), DecalLocalTangentParameter, DecalVF->GetDecalLocalTangent() );
		SetVertexShaderValue(  VertexShader->GetVertexShader(), DecalLocalNormalParameter, DecalVF->GetDecalLocalNormal() );	

		SetVertexShaderValue(  VertexShader->GetVertexShader(), DecalBlendIntervalParameter, DecalVF->GetDecalMinMaxBlend() );
#endif
	}

private:
	FShaderParameter DecalMatrixParameter;
	FShaderParameter DecalLocationParameter;
	FShaderParameter DecalOffsetParameter;
#if !UE3_RETAIL_NATIVE_LOOKUP
	FShaderParameter DecalLocalBinormalParameter;
	FShaderParameter DecalLocalTangentParameter;
	FShaderParameter DecalLocalNormalParameter;
	FShaderParameter DecalBlendIntervalParameter;
#endif
};

FVertexFactoryShaderParameters* FLocalDecalVertexFactory::ConstructShaderParameters(EShaderFrequency ShaderFrequency)
{
	return ShaderFrequency == SF_Vertex ? new FLocalDecalVertexFactoryShaderParameters() : NULL;
}

#if UE3_RETAIL_NATIVE_LOOKUP
IMPLEMENT_VERTEX_FACTORY_TYPE(FLocalDecalVertexFactory,"LocalDecalVertexFactory",TRUE,TRUE,TRUE,FALSE,TRUE,VER_CONTENT_RESAVE_AUGUST_2007_QA_BUILD,0);
#else
IMPLEMENT_VERTEX_FACTORY_TYPE(FLocalDecalVertexFactory,"LocalVertexFactory",TRUE,TRUE,TRUE,FALSE,TRUE,VER_VERTEX_FACTORY_LOCALTOWORLD_FLIP,0);
#endif
