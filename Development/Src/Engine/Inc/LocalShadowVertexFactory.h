/*=============================================================================
	LocalShadowVertexFactory.h: Local shadow-volume vertex streams.
=============================================================================*/

#ifndef _LOCALSHADOWVERTEXFACTORY_H_
#define _LOCALSHADOWVERTEXFACTORY_H_

class FLocalShadowVertexFactory : public FVertexFactory
{
	DECLARE_VERTEX_FACTORY_TYPE(FLocalShadowVertexFactory);

public:
	struct DataType
	{
		FVertexStreamComponent PositionComponent;
		FVertexStreamComponent ExtrusionComponent;
	};

	FLocalShadowVertexFactory()
		: BaseExtrusion(0.0f)
	{}

	void SetData(const DataType& InData)
	{
		Data = InData;
		UpdateRHI();
	}

	void SetBaseExtrusion(FLOAT InBaseExtrusion) { BaseExtrusion = InBaseExtrusion; }
	FLOAT GetBaseExtrusion() const { return BaseExtrusion; }

	virtual void InitRHI();

	static UBOOL ShouldCache(EShaderPlatform Platform, const FMaterial* Material, const FShaderType* ShaderType);
	static FVertexFactoryShaderParameters* ConstructShaderParameters(EShaderFrequency ShaderFrequency);

private:
	DataType Data;
	FLOAT BaseExtrusion;
};

#endif
