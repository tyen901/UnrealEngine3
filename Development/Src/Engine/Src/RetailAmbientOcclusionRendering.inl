#include "SystemSettings.h"

IMPLEMENT_CLASS(UAmbientOcclusionEffect);

namespace
{
UBOOL GRenderAmbientOcclusion = TRUE;
UBOOL GRenderSceneWithAmbientOcclusion = TRUE;

constexpr INT AOShaderVersion = 502;
constexpr INT AOShaderLicenseeVersion = 40;
constexpr INT MinFilterSamples = 2;
constexpr INT MaxFilterSamples = 30;

UBOOL SupportsAmbientOcclusion(EShaderPlatform Platform)
{
	return Platform != SP_PCD3D_SM2 && Platform != SP_PS3;
}

struct FDownsampleDimensions
{
	const INT Factor;
	const INT TargetX;
	const INT TargetY;
	const INT TargetWidth;
	const INT TargetHeight;
	const FLOAT ViewWidth;
	const FLOAT ViewHeight;

	explicit FDownsampleDimensions(const FViewInfo& View)
		: Factor(GSceneRenderTargets.GetAODownsampleFactor())
		, TargetX(View.RenderTargetX / Factor)
		, TargetY(View.RenderTargetY / Factor)
		, TargetWidth(View.RenderTargetSizeX / Factor)
		, TargetHeight(View.RenderTargetSizeY / Factor)
		, ViewWidth(appFloor(View.SizeX / Factor))
		, ViewHeight(appFloor(View.SizeY / Factor))
	{}

	FResolveRect Rect() const
	{
		return FResolveRect(TargetX, TargetY, TargetX + TargetWidth, TargetY + TargetHeight);
	}

	void SetViewport() const
	{
		RHISetViewport(TargetX, TargetY, 0.0f, TargetX + TargetWidth, TargetY + TargetHeight, 1.0f);
	}

	void Draw() const
	{
		DrawDenormalizedQuad(0, 0, TargetWidth, TargetHeight, TargetX, TargetY, TargetWidth, TargetHeight,
			TargetWidth, TargetHeight, GSceneRenderTargets.GetAOBufferSizeX(), GSceneRenderTargets.GetAOBufferSizeY());
	}

	FVector4 ScreenPositionScaleBias() const
	{
		return FVector4(
			ViewWidth / (2.0f * GSceneRenderTargets.GetAOBufferSizeX()),
			-ViewHeight / (2.0f * GSceneRenderTargets.GetAOBufferSizeY()),
			(ViewWidth * 0.5f + GPixelCenterOffset + TargetX) / GSceneRenderTargets.GetAOBufferSizeX(),
			(ViewHeight * 0.5f + GPixelCenterOffset + TargetY) / GSceneRenderTargets.GetAOBufferSizeY());
	}
};

struct FAmbientOcclusionSettings
{
	FLinearColor Color;
	FLOAT Power;
	FLOAT Scale;
	FLOAT Bias;
	FLOAT MinOcclusion;
	FLOAT Radius;
	FLOAT Attenuation;
	FLOAT HaloDistanceThreshold;
	FLOAT HaloOcclusion;
	EAmbientOcclusionQuality Quality;
	FLOAT FadeoutMinDistance;
	FLOAT FadeoutMaxDistance;
	FLOAT EdgeDistanceThreshold;
	FLOAT EdgeDistanceScale;
	FLOAT FilterDistanceScale;
	INT FilterSize;
	FLOAT HistoryDistanceThreshold;
	FLOAT HistoryConvergenceTime;

	explicit FAmbientOcclusionSettings(const UAmbientOcclusionEffect& Effect)
		: Color(Effect.OcclusionColor)
		, Power(Effect.OcclusionPower)
		, Scale(Effect.OcclusionScale)
		, Bias(Effect.OcclusionBias)
		, MinOcclusion(Effect.MinOcclusion)
		, Radius(Effect.OcclusionRadius)
		, Attenuation(Effect.OcclusionAttenuation)
		, HaloDistanceThreshold(Effect.HaloDistanceThreshold)
		, HaloOcclusion(Effect.HaloOcclusion)
		, Quality(static_cast<EAmbientOcclusionQuality>(Effect.OcclusionQuality))
		, FadeoutMinDistance(Effect.OcclusionFadeoutMinDistance)
		, FadeoutMaxDistance(Effect.OcclusionFadeoutMaxDistance)
		, EdgeDistanceThreshold(Effect.EdgeDistanceThreshold)
		, EdgeDistanceScale(Effect.EdgeDistanceScale)
		, FilterDistanceScale(Effect.FilterDistanceScale)
		, FilterSize(Effect.FilterSize)
		, HistoryDistanceThreshold(Effect.HistoryDistanceThreshold)
		, HistoryConvergenceTime(Effect.HistoryConvergenceTime)
	{}
};

class FAmbientOcclusionParameters
{
public:
	void Bind(const FShaderParameterMap& Map)
	{
		OcclusionTexture.Bind(Map, TEXT("AmbientOcclusionTexture"), TRUE);
		PositionScaleBias.Bind(Map, TEXT("AOScreenPositionScaleBias"), TRUE);
	}

	template<ESamplerFilter Filter>
	void Set(FPixelShaderRHIParamRef Shader, const FDownsampleDimensions& Dimensions, const FTexture2DRHIRef& Texture) const
	{
		SetTextureParameter(Shader, OcclusionTexture, TStaticSamplerState<Filter, AM_Clamp, AM_Clamp, AM_Clamp>::GetRHI(), Texture);
		SetPixelShaderValue(Shader, PositionScaleBias, Dimensions.ScreenPositionScaleBias());
	}

	friend FArchive& operator<<(FArchive& Ar, FAmbientOcclusionParameters& P)
	{
		return Ar << P.OcclusionTexture << P.PositionScaleBias;
	}

private:
	FShaderResourceParameter OcclusionTexture;
	FShaderParameter PositionScaleBias;
};

class FDownsampleDepthVertexShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(FDownsampleDepthVertexShader, Global);
public:
	FDownsampleDepthVertexShader() {}
	explicit FDownsampleDepthVertexShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer)
	{
		HalfSceneColorTexelSize.Bind(Initializer.ParameterMap, TEXT("HalfSceneColorTexelSize"), TRUE);
	}
	static UBOOL ShouldCache(EShaderPlatform Platform) { return SupportsAmbientOcclusion(Platform); }
	UBOOL Serialize(FArchive& Ar) override
	{
		const UBOOL bOutdated = FGlobalShader::Serialize(Ar);
		Ar << HalfSceneColorTexelSize;
		return bOutdated;
	}
	void SetParameters()
	{
		SetVertexShaderValue(GetVertexShader(), HalfSceneColorTexelSize,
			FVector2D(0.5f / GSceneRenderTargets.GetBufferSizeX(), 0.5f / GSceneRenderTargets.GetBufferSizeY()));
	}
private:
	FShaderParameter HalfSceneColorTexelSize;
};

class FDownsampleDepthPixelShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(FDownsampleDepthPixelShader, Global);
public:
	FDownsampleDepthPixelShader() {}
	explicit FDownsampleDepthPixelShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer)
	{
		SceneTextures.Bind(Initializer.ParameterMap);
	}
	static UBOOL ShouldCache(EShaderPlatform Platform) { return SupportsAmbientOcclusion(Platform); }
	UBOOL Serialize(FArchive& Ar) override
	{
		const UBOOL bOutdated = FGlobalShader::Serialize(Ar);
		Ar << SceneTextures;
		return bOutdated;
	}
	void SetParameters(const FViewInfo& View) { SceneTextures.Set(&View, this); }
private:
	FSceneTextureShaderParameters SceneTextures;
};

FMatrix ClipToViewDepth()
{
	return FMatrix(FPlane(1, 0, 0, 0), FPlane(0, 1, 0, 0),
		FPlane(0, 0, 1.0f - Z_PRECISION, 1), FPlane(0, 0, 0, 0));
}

class FAmbientOcclusionVertexShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(FAmbientOcclusionVertexShader, Global);
public:
	FAmbientOcclusionVertexShader() {}
	explicit FAmbientOcclusionVertexShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer)
	{
		ScreenToView.Bind(Initializer.ParameterMap, TEXT("ScreenToView"), TRUE);
	}
	static UBOOL ShouldCache(EShaderPlatform Platform) { return SupportsAmbientOcclusion(Platform); }
	UBOOL Serialize(FArchive& Ar) override
	{
		const UBOOL bOutdated = FGlobalShader::Serialize(Ar);
		Ar << ScreenToView;
		return bOutdated;
	}
	void SetParameters(const FViewInfo& View)
	{
		FMatrix Depth = ClipToViewDepth();
		Depth.M[3][2] = -View.NearClippingDistance * (1.0f - Z_PRECISION);
		const FMatrix Transform = Depth * View.InvProjectionMatrix * FTranslationMatrix(-static_cast<FVector>(View.ViewOrigin));
		SetVertexShaderValue(GetVertexShader(), ScreenToView, Transform);
	}
private:
	FShaderParameter ScreenToView;
};

struct FLowQualityAO { static constexpr INT Index = 0, NumSamples = 8; };
struct FHighQualityAO { static constexpr INT Index = 1, NumSamples = 16; };

const FVector4* GetAOSampleOffsets()
{
	constexpr FLOAT Unit = 0.57735026f;
	constexpr FLOAT Half = Unit * 0.5f;
	static const FVector4 Offsets[] = {
		FVector4( Unit,  Unit,  Unit, 1), FVector4( Unit,  Unit, -Unit, 1),
		FVector4( Unit, -Unit,  Unit, 1), FVector4(-Unit,  Unit,  Unit, 1),
		FVector4( Unit, -Unit, -Unit, 1), FVector4(-Unit, -Unit,  Unit, 1),
		FVector4(-Unit,  Unit, -Unit, 1), FVector4(-Unit, -Unit, -Unit, 1),
		FVector4( Half,  Half,  Half, 1), FVector4( Half,  Half, -Half, 1),
		FVector4( Half, -Half,  Half, 1), FVector4(-Half,  Half,  Half, 1),
		FVector4( Half, -Half, -Half, 1), FVector4(-Half, -Half,  Half, 1),
		FVector4(-Half,  Half, -Half, 1), FVector4(-Half, -Half, -Half, 1)
	};
	return Offsets;
}

template<class Quality>
class TAmbientOcclusionPixelShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(TAmbientOcclusionPixelShader, Global);
public:
	TAmbientOcclusionPixelShader() {}
	explicit TAmbientOcclusionPixelShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer)
	{
		const FShaderParameterMap& Map = Initializer.ParameterMap;
		SampleOffsets.Bind(Map, TEXT("OcclusionSampleOffsets"), TRUE);
		RandomNormalTexture.Bind(Map, TEXT("RandomNormalTexture"), TRUE);
		ProjectionScale.Bind(Map, TEXT("ProjectionScale"), TRUE);
		NoiseScale.Bind(Map, TEXT("NoiseScale"), TRUE);
		AO.Bind(Map);
		OcclusionCalc.Bind(Map, TEXT("OcclusionCalcParameters"), TRUE);
		OcclusionRemap.Bind(Map, TEXT("OcclusionRemapParameters"), TRUE);
		OcclusionFadeout.Bind(Map, TEXT("OcclusionFadeoutParameters"), TRUE);
		MaxRadiusTransform.Bind(Map, TEXT("MaxRadiusTransform"), TRUE);
	}
	static UBOOL ShouldCache(EShaderPlatform Platform) { return SupportsAmbientOcclusion(Platform); }
	static void ModifyCompilationEnvironment(EShaderPlatform, FShaderCompilerEnvironment& Env)
	{
		Env.Definitions.Set(TEXT("NUM_OCCLUSION_SAMPLES"), *FString::Printf(TEXT("%d"), Quality::NumSamples));
		Env.Definitions.Set(TEXT("AO_QUALITY"), *FString::Printf(TEXT("%d"), Quality::Index));
	}
	UBOOL Serialize(FArchive& Ar) override
	{
		const UBOOL bOutdated = FGlobalShader::Serialize(Ar);
		Ar << SampleOffsets << RandomNormalTexture << ProjectionScale << NoiseScale << AO
			<< OcclusionCalc << OcclusionRemap << OcclusionFadeout << MaxRadiusTransform;
		return bOutdated;
	}
	void SetParameters(const FViewInfo& View, const FDownsampleDimensions& Dims, const FAmbientOcclusionSettings& Settings)
	{
		const FPixelShaderRHIParamRef Shader = GetPixelShader();
		AO.Set<SF_Point>(Shader, Dims, GSceneRenderTargets.GetAOInputTexture());
		SetPixelShaderValues(Shader, SampleOffsets, GetAOSampleOffsets(), Quality::NumSamples);
		const UTexture2D* Noise = GEngine->RandomNormalTexture;
		SetTextureParameter(Shader, RandomNormalTexture, TStaticSamplerState<SF_Point, AM_Wrap, AM_Wrap, AM_Wrap>::GetRHI(),
			Noise->Resource->TextureRHI);
		const FVector4 ScaleBias = Dims.ScreenPositionScaleBias();
		const FVector2D Project(View.ProjectionMatrix.M[0][0] * ScaleBias.X, View.ProjectionMatrix.M[1][1] * ScaleBias.Y);
		SetPixelShaderValue(Shader, ProjectionScale, Project);
		SetPixelShaderValue(Shader, NoiseScale, FVector4(
			GSceneRenderTargets.GetAOBufferSizeX() / static_cast<FLOAT>(Noise->SizeX),
			GSceneRenderTargets.GetAOBufferSizeY() / static_cast<FLOAT>(Noise->SizeY), 0.0f, 0.0f));
		SetPixelShaderValue(Shader, OcclusionCalc, FVector4(Settings.Radius, Settings.Attenuation, Settings.HaloDistanceThreshold, Settings.HaloOcclusion));
		SetPixelShaderValue(Shader, OcclusionRemap, FVector4(Settings.Power, Settings.Scale, Settings.Bias, Settings.MinOcclusion));
		SetPixelShaderValue(Shader, OcclusionFadeout,
			FVector2D(Settings.FadeoutMinDistance, 1.0f / (Settings.FadeoutMaxDistance - Settings.FadeoutMinDistance)));
		constexpr FLOAT MaxScreenRadiusInPixels = 70.0f;
		SetPixelShaderValue(Shader, MaxRadiusTransform, (MaxScreenRadiusInPixels / GSceneRenderTargets.GetBufferSizeX()) / Project.X);
	}
private:
	FShaderParameter SampleOffsets;
	FShaderResourceParameter RandomNormalTexture;
	FShaderParameter ProjectionScale;
	FShaderParameter NoiseScale;
	FAmbientOcclusionParameters AO;
	FShaderParameter OcclusionCalc;
	FShaderParameter OcclusionRemap;
	FShaderParameter OcclusionFadeout;
	FShaderParameter MaxRadiusTransform;
};

class FEdgePreservingFilterVertexShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(FEdgePreservingFilterVertexShader, Global);
public:
	FEdgePreservingFilterVertexShader() {}
	explicit FEdgePreservingFilterVertexShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer)
	{}
	static UBOOL ShouldCache(EShaderPlatform Platform) { return SupportsAmbientOcclusion(Platform); }
};

template<INT NumSamples>
class TEdgePreservingFilterPixelShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(TEdgePreservingFilterPixelShader, Global);
public:
	TEdgePreservingFilterPixelShader() {}
	explicit TEdgePreservingFilterPixelShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer)
	{
		const FShaderParameterMap& Map = Initializer.ParameterMap;
		AO.Bind(Map);
		SampleOffsets.Bind(Map, TEXT("FilterSampleOffsets"), TRUE);
		FilterParameters.Bind(Map, TEXT("FilterParameters"), TRUE);
	}
	static UBOOL ShouldCache(EShaderPlatform Platform) { return SupportsAmbientOcclusion(Platform); }
	static void ModifyCompilationEnvironment(EShaderPlatform, FShaderCompilerEnvironment& Env)
	{
		Env.Definitions.Set(TEXT("NUM_FILTER_SAMPLES"), *FString::Printf(TEXT("%d"), NumSamples));
	}
	UBOOL Serialize(FArchive& Ar) override
	{
		const UBOOL bOutdated = FGlobalShader::Serialize(Ar);
		Ar << AO << SampleOffsets << FilterParameters;
		return bOutdated;
	}
	void SetParameters(const FViewInfo& View, const FDownsampleDimensions& Dims,
		const FAmbientOcclusionSettings& Settings, UBOOL bHorizontal)
	{
		const FPixelShaderRHIParamRef Shader = GetPixelShader();
		AO.Set<SF_Point>(Shader, Dims, GSceneRenderTargets.GetAOOutputTexture());
		FVector4 PackedOffsets[NumSamples / 2];
		const FLOAT TexelSizeX = 1.0f / GSceneRenderTargets.GetAOBufferSizeX();
		const FLOAT TexelSizeY = 1.0f / GSceneRenderTargets.GetAOBufferSizeY();
		for (INT Pair = 0; Pair < NumSamples / 2; ++Pair)
		{
			const INT Tap = Pair * 2 - NumSamples / 2;
			const FLOAT First = Tap < 0 ? Tap : Tap + 1;
			const FLOAT Second = Tap + 1 < 0 ? Tap + 1 : Tap + 2;
			PackedOffsets[Pair] = bHorizontal
				? FVector4(First * TexelSizeX, 0, Second * TexelSizeX, 0)
				: FVector4(0, First * TexelSizeY, 0, Second * TexelSizeY);
		}
		SetPixelShaderValues(Shader, SampleOffsets, PackedOffsets, ARRAY_COUNT(PackedOffsets));
		const FLOAT ProjectedRadius = Settings.FilterDistanceScale * (bHorizontal
			? View.ScreenPositionScaleBias.X * View.ProjectionMatrix.M[0][0] * GSceneRenderTargets.GetBufferSizeX()
			: Abs(View.ScreenPositionScaleBias.Y) * View.ProjectionMatrix.M[1][1] * GSceneRenderTargets.GetBufferSizeY());
		SetPixelShaderValue(Shader, FilterParameters, FVector4(Settings.EdgeDistanceThreshold, Settings.EdgeDistanceScale, ProjectedRadius, 0.0f));
	}
private:
	FAmbientOcclusionParameters AO;
	FShaderParameter SampleOffsets;
	FShaderParameter FilterParameters;
};

class FHistoryUpdateVertexShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(FHistoryUpdateVertexShader, Global);
public:
	FHistoryUpdateVertexShader() {}
	explicit FHistoryUpdateVertexShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer)
	{
		ScreenToWorldOffset.Bind(Initializer.ParameterMap, TEXT("ScreenToWorldOffset"), TRUE);
	}
	static UBOOL ShouldCache(EShaderPlatform Platform) { return SupportsAmbientOcclusion(Platform); }
	UBOOL Serialize(FArchive& Ar) override
	{
		const UBOOL bOutdated = FGlobalShader::Serialize(Ar);
		Ar << ScreenToWorldOffset;
		return bOutdated;
	}
	void SetParameters(const FViewInfo& View)
	{
		FMatrix Depth = ClipToViewDepth();
		Depth.M[3][2] = -View.NearClippingDistance * (1.0f - Z_PRECISION);
		const FMatrix Transform = Depth * View.InvProjectionMatrix * View.ViewMatrix.RemoveTranslation().Inverse();
		SetVertexShaderValue(GetVertexShader(), ScreenToWorldOffset, Transform);
	}
private:
	FShaderParameter ScreenToWorldOffset;
};

class FHistoryUpdatePixelShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(FHistoryUpdatePixelShader, Global);
public:
	FHistoryUpdatePixelShader() {}
	explicit FHistoryUpdatePixelShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer)
	{
		const FShaderParameterMap& Map = Initializer.ParameterMap;
		AO.Bind(Map);
		HistoryTexture.Bind(Map, TEXT("AOHistoryTexture"), TRUE);
		PrevViewProj.Bind(Map, TEXT("PrevViewProjMatrix"), TRUE);
		HistoryDistanceThreshold.Bind(Map, TEXT("HistoryDistanceThreshold"), TRUE);
		HistoryConvergenceRate.Bind(Map, TEXT("HistoryConvergenceRate"), TRUE);
		ScreenEdgeLimits.Bind(Map, TEXT("ScreenEdgeLimits"), TRUE);
	}
	static UBOOL ShouldCache(EShaderPlatform Platform) { return SupportsAmbientOcclusion(Platform); }
	UBOOL Serialize(FArchive& Ar) override
	{
		const UBOOL bOutdated = FGlobalShader::Serialize(Ar);
		Ar << AO << HistoryTexture << PrevViewProj << HistoryDistanceThreshold << HistoryConvergenceRate << ScreenEdgeLimits;
		return bOutdated;
	}
	void SetParameters(const FViewInfo& View, const FDownsampleDimensions& Dims, const FAmbientOcclusionSettings& Settings)
	{
		const FPixelShaderRHIParamRef Shader = GetPixelShader();
		AO.Set<SF_Bilinear>(Shader, Dims, GSceneRenderTargets.GetAOOutputTexture());
		SetTextureParameter(Shader, HistoryTexture, TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp, AM_Clamp>::GetRHI(),
			GSceneRenderTargets.GetAOHistoryTexture());
		const FVector ViewOriginDelta = static_cast<FVector>(View.ViewOrigin) - View.PrevViewOrigin;
		SetPixelShaderValue(Shader, PrevViewProj, FTranslationMatrix(ViewOriginDelta) * View.PrevViewRotationProjMatrix);
		SetPixelShaderValue(Shader, HistoryDistanceThreshold, Settings.HistoryDistanceThreshold);
		const FLOAT CurrentFPS = 1.0f / Max(View.Family->DeltaWorldTime, 0.0001f);
		const FLOAT Convergence = View.bPrevTransformsReset ? 0.0f
			: Clamp(1.0f - 1.0f / (CurrentFPS * Settings.HistoryConvergenceTime), 0.0f, 0.9999f);
		SetPixelShaderValue(Shader, HistoryConvergenceRate, Convergence);
		const FVector4 SB = Dims.ScreenPositionScaleBias();
		SetPixelShaderValue(Shader, ScreenEdgeLimits, FVector4(SB.Z - SB.X, SB.W + SB.Y, SB.Z + SB.X, SB.W - SB.Y));
	}
private:
	FAmbientOcclusionParameters AO;
	FShaderResourceParameter HistoryTexture;
	FShaderParameter PrevViewProj;
	FShaderParameter HistoryDistanceThreshold;
	FShaderParameter HistoryConvergenceRate;
	FShaderParameter ScreenEdgeLimits;
};

template<UBOOL bFromHistory>
class TAOApplyPixelShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(TAOApplyPixelShader, Global);
public:
	TAOApplyPixelShader() {}
	explicit TAOApplyPixelShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer)
	{
		AO.Bind(Initializer.ParameterMap);
		HistoryTexture.Bind(Initializer.ParameterMap, TEXT("AOHistoryTexture"), TRUE);
		OcclusionColor.Bind(Initializer.ParameterMap, TEXT("OcclusionColor"), TRUE);
	}
	static UBOOL ShouldCache(EShaderPlatform Platform) { return SupportsAmbientOcclusion(Platform); }
	static void ModifyCompilationEnvironment(EShaderPlatform, FShaderCompilerEnvironment& Env)
	{
		Env.Definitions.Set(TEXT("APPLY_FROM_AOHISTORY"), bFromHistory ? TEXT("1") : TEXT("0"));
	}
	UBOOL Serialize(FArchive& Ar) override
	{
		const UBOOL bOutdated = FGlobalShader::Serialize(Ar);
		Ar << AO << HistoryTexture << OcclusionColor;
		return bOutdated;
	}
	void SetParameters(const FDownsampleDimensions& Dims, const FLinearColor& Color)
	{
		const FPixelShaderRHIParamRef Shader = GetPixelShader();
		AO.Set<SF_Bilinear>(Shader, Dims, GSceneRenderTargets.GetAOOutputTexture());
		if (bFromHistory)
		{
			SetTextureParameter(Shader, HistoryTexture, TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp, AM_Clamp>::GetRHI(),
				GSceneRenderTargets.GetAOHistoryTexture());
		}
		SetPixelShaderValue(Shader, OcclusionColor, Color);
	}
private:
	FAmbientOcclusionParameters AO;
	FShaderResourceParameter HistoryTexture;
	FShaderParameter OcclusionColor;
};

#define IMPLEMENT_AO_SHADER(Prefix, Type, Entry, Frequency) \
	IMPLEMENT_SHADER_TYPE(Prefix, Type, TEXT("AmbientOcclusionShader"), TEXT(Entry), Frequency, AOShaderVersion, AOShaderLicenseeVersion);

IMPLEMENT_AO_SHADER(, FDownsampleDepthVertexShader, "DownsampleDepthVertexMain", SF_Vertex)
IMPLEMENT_AO_SHADER(, FDownsampleDepthPixelShader, "DownsampleDepthPixelMain", SF_Pixel)
IMPLEMENT_AO_SHADER(template<>, TAmbientOcclusionPixelShader<FLowQualityAO>, "OcclusionPixelMain", SF_Pixel)
IMPLEMENT_AO_SHADER(template<>, TAmbientOcclusionPixelShader<FHighQualityAO>, "OcclusionPixelMain", SF_Pixel)
IMPLEMENT_AO_SHADER(, FAmbientOcclusionVertexShader, "OcclusionVertexMain", SF_Vertex)
IMPLEMENT_AO_SHADER(, FEdgePreservingFilterVertexShader, "FilterVertexMain", SF_Vertex)

#define IMPLEMENT_AO_FILTER(Count) IMPLEMENT_AO_SHADER(template<>, TEdgePreservingFilterPixelShader<Count>, "FilterPixelMain", SF_Pixel)
IMPLEMENT_AO_FILTER(2)
IMPLEMENT_AO_FILTER(4)
IMPLEMENT_AO_FILTER(6)
IMPLEMENT_AO_FILTER(8)
IMPLEMENT_AO_FILTER(10)
IMPLEMENT_AO_FILTER(12)
IMPLEMENT_AO_FILTER(14)
IMPLEMENT_AO_FILTER(16)
IMPLEMENT_AO_FILTER(18)
IMPLEMENT_AO_FILTER(20)
IMPLEMENT_AO_FILTER(22)
IMPLEMENT_AO_FILTER(24)
IMPLEMENT_AO_FILTER(26)
IMPLEMENT_AO_FILTER(28)
IMPLEMENT_AO_FILTER(30)
#undef IMPLEMENT_AO_FILTER

IMPLEMENT_AO_SHADER(, FHistoryUpdateVertexShader, "HistoryUpdateVertexMain", SF_Vertex)
IMPLEMENT_AO_SHADER(, FHistoryUpdatePixelShader, "HistoryUpdatePixelMain", SF_Pixel)
IMPLEMENT_SHADER_TYPE(template<>, TAOApplyPixelShader<FALSE>, TEXT("AmbientOcclusionShader"), TEXT("AOApplyMain"), SF_Pixel, AOShaderVersion, AOShaderLicenseeVersion);
IMPLEMENT_SHADER_TYPE(template<>, TAOApplyPixelShader<TRUE>, TEXT("AmbientOcclusionShader"), TEXT("AOApplyMain"), SF_Pixel, AOShaderVersion, AOShaderLicenseeVersion);
#undef IMPLEMENT_AO_SHADER

void SetFullscreenAOState()
{
	RHISetRasterizerState(TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
	RHISetDepthState(TStaticDepthState<FALSE, CF_Always>::GetRHI());
	RHISetBlendState(TStaticBlendState<>::GetRHI());
}

void DownsampleDepth(const FViewInfo& View, const FDownsampleDimensions& Dims)
{
	GSceneRenderTargets.BeginRenderingAOInput();
	SetFullscreenAOState();
	Dims.SetViewport();
	TShaderMapRef<FDownsampleDepthVertexShader> VS(GetGlobalShaderMap());
	TShaderMapRef<FDownsampleDepthPixelShader> PS(GetGlobalShaderMap());
	static FGlobalBoundShaderState State;
	SetGlobalBoundShaderState(State, GFilterVertexDeclaration.VertexDeclarationRHI, *VS, *PS, sizeof(FFilterVertex));
	VS->SetParameters();
	PS->SetParameters(View);
	DrawDenormalizedQuad(0, 0, Dims.TargetWidth, Dims.TargetHeight, View.RenderTargetX, View.RenderTargetY,
		View.RenderTargetSizeX, View.RenderTargetSizeY, Dims.TargetWidth, Dims.TargetHeight,
		GSceneRenderTargets.GetBufferSizeX(), GSceneRenderTargets.GetBufferSizeY());
	GSceneRenderTargets.FinishRenderingAOInput(Dims.Rect());
}

template<class Quality>
void DrawOcclusion(const FViewInfo& View, const FDownsampleDimensions& Dims, const FAmbientOcclusionSettings& Settings,
	FAmbientOcclusionVertexShader* VS)
{
	TShaderMapRef<TAmbientOcclusionPixelShader<Quality>> PS(GetGlobalShaderMap());
	static FGlobalBoundShaderState State;
	SetGlobalBoundShaderState(State, GFilterVertexDeclaration.VertexDeclarationRHI, VS, *PS, sizeof(FFilterVertex));
	PS->SetParameters(View, Dims, Settings);
}

void RenderOcclusion(const FViewInfo& View, const FDownsampleDimensions& Dims, const FAmbientOcclusionSettings& Settings)
{
	GSceneRenderTargets.BeginRenderingAOOutput();
	SetFullscreenAOState();
	Dims.SetViewport();
	TShaderMapRef<FAmbientOcclusionVertexShader> VS(GetGlobalShaderMap());
	VS->SetParameters(View);
	if (Settings.Quality == AO_Medium || Settings.Quality == AO_Low)
	{
		DrawOcclusion<FLowQualityAO>(View, Dims, Settings, *VS);
	}
	else
	{
		DrawOcclusion<FHighQualityAO>(View, Dims, Settings, *VS);
	}
	Dims.Draw();
	GSceneRenderTargets.FinishRenderingAOOutput(Dims.Rect());
}

template<INT NumSamples>
void DrawFilter(INT Count, const FViewInfo& View, const FDownsampleDimensions& Dims,
	const FAmbientOcclusionSettings& Settings, UBOOL bHorizontal, FEdgePreservingFilterVertexShader* VS)
{
	if (Count == NumSamples)
	{
		TShaderMapRef<TEdgePreservingFilterPixelShader<NumSamples>> PS(GetGlobalShaderMap());
		static FGlobalBoundShaderState State[2];
		SetGlobalBoundShaderState(State[bHorizontal != FALSE], GFilterVertexDeclaration.VertexDeclarationRHI, VS, *PS, sizeof(FFilterVertex));
		PS->SetParameters(View, Dims, Settings, bHorizontal);
	}
	else if constexpr (NumSamples < MaxFilterSamples)
	{
		DrawFilter<NumSamples + 2>(Count, View, Dims, Settings, bHorizontal, VS);
	}
}

void EdgePreservingFilter(const FViewInfo& View, const FDownsampleDimensions& Dims,
	const FAmbientOcclusionSettings& Settings, UBOOL bHorizontal)
{
	GSceneRenderTargets.BeginRenderingAOOutput();
	SetFullscreenAOState();
	Dims.SetViewport();
	const INT ReducedSize = Settings.FilterSize / Dims.Factor;
	const INT Count = Clamp(ReducedSize - ReducedSize % 2, MinFilterSamples, MaxFilterSamples);
	TShaderMapRef<FEdgePreservingFilterVertexShader> VS(GetGlobalShaderMap());
	DrawFilter<MinFilterSamples>(Count, View, Dims, Settings, bHorizontal, *VS);
	Dims.Draw();
	GSceneRenderTargets.FinishRenderingAOOutput(Dims.Rect());
}

void HistoryUpdate(const FViewInfo& View, const FDownsampleDimensions& Dims, const FAmbientOcclusionSettings& Settings)
{
	if (GSceneRenderTargets.bAOHistoryNeedsCleared)
	{
		GSceneRenderTargets.BeginRenderingAOHistory();
		RHISetViewport(0, 0, 0.0f, GSceneRenderTargets.GetAOBufferSizeX(), GSceneRenderTargets.GetAOBufferSizeY(), 1.0f);
		RHIClear(TRUE, FLinearColor::Black, FALSE, 0, FALSE, 0);
		GSceneRenderTargets.FinishRenderingAOHistory(FResolveParams());
		GSceneRenderTargets.bAOHistoryNeedsCleared = FALSE;
	}

	GSceneRenderTargets.BeginRenderingAOHistory();
	SetFullscreenAOState();
	Dims.SetViewport();
	TShaderMapRef<FHistoryUpdateVertexShader> VS(GetGlobalShaderMap());
	TShaderMapRef<FHistoryUpdatePixelShader> PS(GetGlobalShaderMap());
	static FGlobalBoundShaderState State;
	SetGlobalBoundShaderState(State, GFilterVertexDeclaration.VertexDeclarationRHI, *VS, *PS, sizeof(FFilterVertex));
	VS->SetParameters(View);
	PS->SetParameters(View, Dims, Settings);
	Dims.Draw();
	GSceneRenderTargets.FinishRenderingAOHistory(FResolveParams(Dims.Rect()));
}

template<UBOOL bUseHistory>
void BindAOApply(const FDownsampleDimensions& Dims, const FLinearColor& Color, FAmbientOcclusionVertexShader* VS)
{
	TShaderMapRef<TAOApplyPixelShader<bUseHistory>> PS(GetGlobalShaderMap());
	static FGlobalBoundShaderState State;
	SetGlobalBoundShaderState(State, GFilterVertexDeclaration.VertexDeclarationRHI, VS, *PS, sizeof(FFilterVertex));
	PS->SetParameters(Dims, Color);
}

void ApplyOcclusion(const FViewInfo& View, const FDownsampleDimensions& Dims, FLinearColor Color, UBOOL bUseHistory)
{
	GSceneRenderTargets.BeginRenderingSceneColor();
	SetFullscreenAOState();
	if (GRenderSceneWithAmbientOcclusion)
	{
		RHISetBlendState(TStaticBlendState<BO_Add, BF_InverseSourceAlpha, BF_SourceAlpha>::GetRHI());
	}
	else
	{
		RHISetBlendState(TStaticBlendState<BO_Add, BF_SourceAlpha, BF_Zero>::GetRHI());
		Color = FLinearColor::White;
	}
	RHISetColorWriteMask(CW_RGB);
	RHISetViewport(View.RenderTargetX, View.RenderTargetY, 0.0f,
		View.RenderTargetX + View.RenderTargetSizeX, View.RenderTargetY + View.RenderTargetSizeY, 1.0f);

	TShaderMapRef<FAmbientOcclusionVertexShader> VS(GetGlobalShaderMap());
	VS->SetParameters(View);
	if (bUseHistory)
	{
		BindAOApply<TRUE>(Dims, Color, *VS);
	}
	else
	{
		BindAOApply<FALSE>(Dims, Color, *VS);
	}
	DrawDenormalizedQuad(0, 0, View.RenderTargetSizeX, View.RenderTargetSizeY,
		Dims.TargetX, Dims.TargetY, Dims.TargetWidth, Dims.TargetHeight, View.RenderTargetSizeX, View.RenderTargetSizeY,
		GSceneRenderTargets.GetAOBufferSizeX(), GSceneRenderTargets.GetAOBufferSizeY());
	RHISetColorWriteMask(CW_RGBA);
	GSceneRenderTargets.FinishRenderingSceneColor(!GRenderSceneWithAmbientOcclusion);
}

class FAmbientOcclusionSceneProxy : public FPostProcessSceneProxy
{
public:
	explicit FAmbientOcclusionSceneProxy(const UAmbientOcclusionEffect* Effect)
		: FPostProcessSceneProxy(Effect), Settings(*Effect)
	{}

	UBOOL Render(UINT, FViewInfo& View, const FMatrix&) override
	{
		if (!GRenderAmbientOcclusion || !SupportsAmbientOcclusion(GRHIShaderPlatform)
			|| !GetRetailRenderSettings().bAllowAmbientOcclusion)
		{
			return FALSE;
		}

		const FDownsampleDimensions Dims(View);
		DownsampleDepth(View, Dims);
		RenderOcclusion(View, Dims, Settings);
		EdgePreservingFilter(View, Dims, Settings, TRUE);
		EdgePreservingFilter(View, Dims, Settings, FALSE);

		const UBOOL bUseHistory = Settings.Quality != AO_Low && View.Family->bAllowMotionBlur;
		if (bUseHistory)
		{
			HistoryUpdate(View, Dims, Settings);
		}
		ApplyOcclusion(View, Dims, Settings.Color, bUseHistory);
		return TRUE;
	}

	UBOOL RequiresPreviousTransforms() const override { return TRUE; }

private:
	FAmbientOcclusionSettings Settings;
};

#if PLATFORM_32BITS
static_assert(sizeof(FAmbientOcclusionSettings) == 0x54);
static_assert(sizeof(FAmbientOcclusionSceneProxy) == 0x5c);
static_assert(sizeof(UAmbientOcclusionEffect) == 0xb8);
static_assert(offsetof(UAmbientOcclusionEffect, OcclusionColor) == 0x64);
static_assert(offsetof(UAmbientOcclusionEffect, OcclusionAttenuation) == 0x88);
static_assert(offsetof(UAmbientOcclusionEffect, OcclusionQuality) == 0x94);
static_assert(offsetof(UAmbientOcclusionEffect, HistoryConvergenceTime) == 0xb4);
#endif
}

FPostProcessSceneProxy* UAmbientOcclusionEffect::CreateSceneProxy(const FPostProcessSettings*)
{
	return new FAmbientOcclusionSceneProxy(this);
}

UBOOL UAmbientOcclusionEffect::IsShown(const FSceneView* View) const
{
	const UBOOL bAllowOcclusion = IsInGameThread()
		? GSystemSettings.bAllowAmbientOcclusion : GetRetailRenderSettings().bAllowAmbientOcclusion;
	return bAllowOcclusion && Super::IsShown(View);
}

void UAmbientOcclusionEffect::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	constexpr FLOAT MaxWorldThreshold = 5000.0f;
	SceneDPG = SDPG_World;
	OcclusionPower = Clamp(OcclusionPower, 0.0001f, 50.0f);
	MinOcclusion = Clamp(MinOcclusion, 0.0f, 1.0f);
	OcclusionRadius = Max(0.0f, OcclusionRadius);
	OcclusionAttenuation = Clamp(OcclusionAttenuation, 1.0f, MaxWorldThreshold);
	HaloDistanceThreshold = Clamp(HaloDistanceThreshold, 0.0f, MaxWorldThreshold);
	HaloOcclusion = Clamp(HaloOcclusion, 0.0f, 100.0f);
	EdgeDistanceThreshold = Clamp(EdgeDistanceThreshold, 0.0f, MaxWorldThreshold);
	EdgeDistanceScale = Clamp(EdgeDistanceScale, 0.0f, 1.0f);
	OcclusionFadeoutMinDistance = Clamp(OcclusionFadeoutMinDistance, 0.0f, static_cast<FLOAT>(HALF_WORLD_MAX));
	OcclusionFadeoutMaxDistance = Clamp(OcclusionFadeoutMaxDistance, OcclusionFadeoutMinDistance, static_cast<FLOAT>(HALF_WORLD_MAX));
	FilterDistanceScale = Clamp(FilterDistanceScale, 1.0f, MaxWorldThreshold);
	FilterSize = Clamp(FilterSize, MinFilterSamples, 2 * MaxFilterSamples);
	HistoryDistanceThreshold = Clamp(HistoryDistanceThreshold, 0.0f, MaxWorldThreshold);
	HistoryConvergenceTime = Clamp(HistoryConvergenceTime, 0.001f, 30.0f);
}

namespace UE3::RetailEngine
{
UClass* StaticClassAmbientOcclusionEffect() { return UAmbientOcclusionEffect::StaticClass(); }
}

UBOOL ExecRetailAmbientOcclusion(const TCHAR* Cmd)
{
	if (ParseCommand(&Cmd, TEXT("TOGGLEAO")))
	{
		FlushRenderingCommands();
		GRenderAmbientOcclusion = !GRenderAmbientOcclusion;
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("TOGGLESCENE")))
	{
		FlushRenderingCommands();
		GRenderSceneWithAmbientOcclusion = !GRenderSceneWithAmbientOcclusion;
		return TRUE;
	}
	return FALSE;
}
