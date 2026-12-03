#include "EnginePrivate.h"
#include "ScenePrivate.h"

#if UE3_RETAIL_TD

static_assert(offsetof(UEngine, ShadowFilterRadius) == 0x34c);

const UINT SHADOW_BORDER = 5;

FMatrix FProjectedShadowInfo::GetScreenToShadowMatrix(const FSceneView& View) const
{
	const FLOAT InvAtlasSize = 1.0f / GSceneRenderTargets.GetShadowDepthTextureResolution(FALSE).X;
	const FLOAT HalfTile = 0.5f * ResolutionX * InvAtlasSize;

	const FMatrix ToPostProjection(
		FPlane(1, 0, 0, 0),
		FPlane(0, 1, 0, 0),
		FPlane(0, 0, View.ProjectionMatrix.M[2][2], 1),
		FPlane(0, 0, View.ProjectionMatrix.M[3][2], 0));

	const FMatrix ToShadowAtlas(
		FPlane(HalfTile, 0, 0, 0),
		FPlane(0, -HalfTile, 0, 0),
		FPlane(0, 0, 1.0f / MaxSubjectDepth, 0),
		FPlane(
			(X + SHADOW_BORDER + GPixelCenterOffset) * InvAtlasSize + HalfTile,
			(Y + SHADOW_BORDER + GPixelCenterOffset) * InvAtlasSize + HalfTile,
			0, 1));

	return ToPostProjection * View.InvViewProjectionMatrix * SubjectAndReceiverMatrix * ToShadowAtlas;
}

namespace
{
	const UINT ProjectedShadowMinPackageVersion = 502;
	const UINT ProjectedShadowMinLicenseeVersion = 40;

	enum EShadowDepthSampling
	{
		SDS_Manual,
		SDS_HardwarePCF,
		SDS_Fetch4
	};

	template<UINT NumSamplesIn, EShadowDepthSampling SamplingIn>
	struct TUniformShadowSampling
	{
		static const UINT NumSamples = NumSamplesIn;
		static const EShadowDepthSampling Sampling = SamplingIn;
	};

	typedef TUniformShadowSampling<4, SDS_HardwarePCF> F4SampleHwPCF;
	typedef TUniformShadowSampling<4, SDS_Manual> F4SampleManualPCF;
	typedef TUniformShadowSampling<16, SDS_HardwarePCF> F16SampleHwPCF;
	typedef TUniformShadowSampling<16, SDS_Fetch4> F16SampleFetch4PCF;
	typedef TUniformShadowSampling<16, SDS_Manual> F16SampleManualPCF;
}


FShadowProjectionVertexShader::FShadowProjectionVertexShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
	: FGlobalShader(Initializer)
{
}

UBOOL FShadowProjectionVertexShader::ShouldCache(EShaderPlatform Platform)
{
	return Platform == SP_PCD3D_SM2 || Platform == SP_PCD3D_SM3;
}

FGlobalShaderType FShadowProjectionVertexShader::StaticType(
	TEXT("FShadowProjectionVertexShader"), TEXT("ShadowProjectionVertexShader"), TEXT("Main"),
	SF_Vertex, ProjectedShadowMinPackageVersion, ProjectedShadowMinLicenseeVersion,
	FShadowProjectionVertexShader::ConstructSerializedInstance,
	FShadowProjectionVertexShader::ConstructCompiledInstance,
	FShadowProjectionVertexShader::ModifyCompilationEnvironment,
	FShadowProjectionVertexShader::ShouldCache);

template<class SamplePolicy>
class TShadowProjectionPixelShader : public FShadowProjectionPixelShaderInterface
{
	DECLARE_SHADER_TYPE(TShadowProjectionPixelShader, Global);

public:
	TShadowProjectionPixelShader() {}

	TShadowProjectionPixelShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FShadowProjectionPixelShaderInterface(Initializer)
	{
		SceneTextures.BindRetail(Initializer.ParameterMap);
		ScreenToShadowMatrix.Bind(Initializer.ParameterMap, TEXT("ScreenToShadowMatrix"));
		ShadowDepthTexture.Bind(Initializer.ParameterMap, TEXT("ShadowDepthTexture"));
		SampleOffsets.Bind(Initializer.ParameterMap, TEXT("SampleOffsets"), TRUE);
		ShadowBufferSize.Bind(Initializer.ParameterMap, TEXT("ShadowBufferSize"), TRUE);
	}

	static UBOOL ShouldCache(EShaderPlatform Platform)
	{
		return Platform == SP_PCD3D_SM2 || Platform == SP_PCD3D_SM3;
	}

	static void ModifyCompilationEnvironment(EShaderPlatform Platform, FShaderCompilerEnvironment& Environment)
	{
		Environment.Definitions.Set(TEXT("NUM_SAMPLE_CHUNKS"), *FString::Printf(TEXT("%u"), SamplePolicy::NumSamples / 4));
	}

	virtual UBOOL Serialize(FArchive& Ar)
	{
		const UBOOL bOutdated = FShader::Serialize(Ar);
		SceneTextures.SerializeRetail(Ar);
		Ar << ScreenToShadowMatrix << ShadowDepthTexture << SampleOffsets << ShadowBufferSize;
		return bOutdated;
	}

	virtual void SetParameters(const FSceneView& View, const FProjectedShadowInfo& ShadowInfo)
	{
		SceneTextures.SetRetail(&View, this);
		const FPixelShaderRHIParamRef PixelShader = GetPixelShader();
		SetShaderValue(PixelShader, ScreenToShadowMatrix, ShadowInfo.GetScreenToShadowMatrix(View));

		const FLOAT AtlasSize = GSceneRenderTargets.GetShadowDepthTextureResolution(FALSE).X;
		SetShaderValue(PixelShader, ShadowBufferSize, FVector2D(AtlasSize, AtlasSize));

		FSamplerStateRHIParamRef Sampler;
		if (SamplePolicy::Sampling == SDS_HardwarePCF)
		{
			Sampler = TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp, AM_Clamp>::GetRHI();
		}
		else if (SamplePolicy::Sampling == SDS_Fetch4)
		{
			Sampler = TStaticSamplerState<SF_Point, AM_Clamp, AM_Clamp, AM_Clamp, MIPBIAS_Get4>::GetRHI();
		}
		else
		{
			Sampler = TStaticSamplerState<SF_Point, AM_Clamp, AM_Clamp, AM_Clamp>::GetRHI();
		}

		SetTextureParameterDirectly(PixelShader, ShadowDepthTexture, Sampler,
			GSupportsDepthTextures || SamplePolicy::Sampling != SDS_Manual
				? GSceneRenderTargets.GetShadowDepthZTexture(FALSE, FALSE)
				: GSceneRenderTargets.GetShadowDepthColorTexture(FALSE, FALSE));

		const FLOAT CosRotation = appCos(0.25f * (FLOAT)PI);
		const FLOAT SinRotation = appSin(0.25f * (FLOAT)PI);
		const FLOAT TexelRadius = GEngine->ShadowFilterRadius / AtlasSize * 0.5f;
		const FVector2D* Offsets = SamplePolicy::NumSamples == 4 ? FourSampleOffsets : SixteenSampleOffsets;
		for (UINT SampleIndex = 0; SampleIndex < SamplePolicy::NumSamples; SampleIndex += 2)
		{
			const FVector2D& A = Offsets[SampleIndex];
			const FVector2D& B = Offsets[SampleIndex + 1];
			SetShaderValue(PixelShader, SampleOffsets, FVector4(
				(A.X * CosRotation + A.Y * SinRotation) * TexelRadius,
				(A.Y * CosRotation - A.X * SinRotation) * TexelRadius,
				(B.X * CosRotation + B.Y * SinRotation) * TexelRadius,
				(B.Y * CosRotation - B.X * SinRotation) * TexelRadius),
				SampleIndex / 2);
		}
	}

private:
	FSceneTextureShaderParameters SceneTextures;
	FShaderParameter ScreenToShadowMatrix;
	FShaderResourceParameter ShadowDepthTexture;
	FShaderParameter SampleOffsets;
	FShaderParameter ShadowBufferSize;
};

#define IMPLEMENT_UNIFORM_SHADOW_PROJECTION(SamplePolicy, Entry) \
	template<> \
	TShadowProjectionPixelShader<SamplePolicy>::ShaderMetaType TShadowProjectionPixelShader<SamplePolicy>::StaticType( \
		TEXT("TShadowProjectionPixelShader<" #SamplePolicy ">"), TEXT("ShadowProjectionPixelShader"), TEXT(Entry), \
		SF_Pixel, ProjectedShadowMinPackageVersion, ProjectedShadowMinLicenseeVersion, \
		TShadowProjectionPixelShader<SamplePolicy>::ConstructSerializedInstance, \
		TShadowProjectionPixelShader<SamplePolicy>::ConstructCompiledInstance, \
		TShadowProjectionPixelShader<SamplePolicy>::ModifyCompilationEnvironment, \
		TShadowProjectionPixelShader<SamplePolicy>::ShouldCache);

IMPLEMENT_UNIFORM_SHADOW_PROJECTION(F4SampleHwPCF, "HardwarePCFMain");
IMPLEMENT_UNIFORM_SHADOW_PROJECTION(F4SampleManualPCF, "Main");
IMPLEMENT_UNIFORM_SHADOW_PROJECTION(F16SampleHwPCF, "HardwarePCFMain");
IMPLEMENT_UNIFORM_SHADOW_PROJECTION(F16SampleFetch4PCF, "Fetch4Main");
IMPLEMENT_UNIFORM_SHADOW_PROJECTION(F16SampleManualPCF, "Main");

#undef IMPLEMENT_UNIFORM_SHADOW_PROJECTION

#endif
