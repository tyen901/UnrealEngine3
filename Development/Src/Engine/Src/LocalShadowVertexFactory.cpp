/*=============================================================================
	LocalShadowVertexFactory.cpp: Local shadow-volume vertex streams and binding.
=============================================================================*/

#include "EnginePrivate.h"
#include "LocalShadowVertexFactory.h"

#if PLATFORM_32BITS
static_assert(sizeof(FLocalShadowVertexFactory) == 0x1dc, "Retail local shadow vertex factory");
#endif

class FLocalShadowVertexFactoryShaderParameters : public FVertexFactoryShaderParameters
{
public:
	virtual void Bind(const FShaderParameterMap& ParameterMap)
	{
		LocalToWorldParameter.Bind(ParameterMap,TEXT("LocalToWorld"));
		WorldToLocalParameter.Bind(ParameterMap,TEXT("WorldToLocal"),TRUE);
	}

	virtual void Serialize(FArchive& Ar)
	{
		Ar << LocalToWorldParameter << WorldToLocalParameter;
	}

	virtual void Set(FShader* Shader, const FVertexFactory* VertexFactory, const FSceneView& View) const
	{
	}

	virtual void SetMesh(FShader* Shader, const FMeshBatch& Mesh, INT BatchElementIndex, const FSceneView& View) const
	{
		const FMeshBatchElement& BatchElement = Mesh.Elements(BatchElementIndex);
		const FVertexShaderRHIParamRef VertexShader = Shader->GetVertexShader();
		SetVertexShaderValue(VertexShader,LocalToWorldParameter,BatchElement.LocalToWorld);
		SetVertexShaderValue(VertexShader,WorldToLocalParameter,BatchElement.WorldToLocal);
	}

private:
	FShaderParameter LocalToWorldParameter;
	FShaderParameter WorldToLocalParameter;
};

FVertexFactoryShaderParameters* FLocalShadowVertexFactory::ConstructShaderParameters(EShaderFrequency ShaderFrequency)
{
	return new FLocalShadowVertexFactoryShaderParameters();
}

UBOOL FLocalShadowVertexFactory::ShouldCache(EShaderPlatform Platform, const FMaterial* Material, const FShaderType* ShaderType)
{
	return appStrcmp(ShaderType->GetName(),TEXT("FShadowVolumeVertexShader")) == 0;
}

void FLocalShadowVertexFactory::InitRHI()
{
	FVertexDeclarationElementList Elements;
	Elements.AddItem(AccessStreamComponent(Data.PositionComponent,VEU_Position));
	Elements.AddItem(AccessStreamComponent(Data.ExtrusionComponent,VEU_TextureCoordinate));
	InitDeclaration(Elements,FVertexFactory::DataType());
}

IMPLEMENT_VERTEX_FACTORY_TYPE(FLocalShadowVertexFactory,"LocalVertexFactory",FALSE,FALSE,FALSE,FALSE,TRUE,VER_CONTENT_RESAVE_AUGUST_2007_QA_BUILD,0);
