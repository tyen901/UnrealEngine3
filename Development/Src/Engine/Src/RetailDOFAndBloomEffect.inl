namespace
{
constexpr UINT NumFPFilterSamples = 4;
constexpr INT RetailDOFShaderVersion = 502;
constexpr INT RetailDOFShaderLicenseeVersion = 40;
using ESceneColorFilter = FSceneTextureShaderParameters::ERetailSceneColorFilter;

void SetGatherSampleCount(FShaderCompilerEnvironment& Environment, UINT NumSamples)
{
	Environment.Definitions.Set(TEXT("NUM_SAMPLES"), *FString::Printf(TEXT("%u"), NumSamples));
}

class FDOFAndBloomGatherShader : public FGlobalShader
{
public:
	FDOFAndBloomGatherShader() {}

	explicit FDOFAndBloomGatherShader(const FGlobalShaderType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer), DepthOfField(Initializer.ParameterMap)
	{
		SceneTextures.BindRetail(Initializer.ParameterMap);
		BloomScale.Bind(Initializer.ParameterMap, TEXT("BloomScale"), TRUE);
	}

	virtual UBOOL Serialize(FArchive& Ar)
	{
		const UBOOL bOutdated = FShader::Serialize(Ar);
		Ar << DepthOfField;
		SceneTextures.SerializeRetail(Ar);
		Ar << BloomScale;
		return bOutdated;
	}

	void Set(const FViewInfo& View, const FDepthOfFieldParams& DOF, FLOAT Scale, ESceneColorFilter Filter)
	{
		DepthOfField.SetPS(this, DOF);
		SceneTextures.SetRetail(&View, this, Filter);
		SetPixelShaderValue(GetPixelShader(), BloomScale, Scale);
	}

private:
	FDOFShaderParameters DepthOfField;
	FSceneTextureShaderParameters SceneTextures;
	FShaderParameter BloomScale;
};

template<UINT NumSamples>
class TDOFAndBloomGatherPixelShader : public FDOFAndBloomGatherShader
{
	DECLARE_SHADER_TYPE(TDOFAndBloomGatherPixelShader, Global);
public:
	TDOFAndBloomGatherPixelShader() {}
	explicit TDOFAndBloomGatherPixelShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FDOFAndBloomGatherShader(Initializer) {}
	static UBOOL ShouldCache(EShaderPlatform Platform) { return Platform != SP_PCD3D_SM2; }
	static void ModifyCompilationEnvironment(EShaderPlatform Platform, FShaderCompilerEnvironment& Environment)
	{
		SetGatherSampleCount(Environment, NumSamples);
	}
};

template<UINT NumSamples>
class TDOFAndBloomGatherVertexShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(TDOFAndBloomGatherVertexShader, Global);
public:
	TDOFAndBloomGatherVertexShader() {}
	explicit TDOFAndBloomGatherVertexShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer)
	{
		SampleOffsets.Bind(Initializer.ParameterMap, TEXT("SampleOffsets"));
	}
	static UBOOL ShouldCache(EShaderPlatform Platform) { return TRUE; }
	static void ModifyCompilationEnvironment(EShaderPlatform Platform, FShaderCompilerEnvironment& Environment)
	{
		SetGatherSampleCount(Environment, NumSamples);
	}
	virtual UBOOL Serialize(FArchive& Ar)
	{
		const UBOOL bOutdated = FShader::Serialize(Ar);
		Ar << SampleOffsets;
		return bOutdated;
	}

	void Set(UINT BufferSizeX, UINT BufferSizeY)
	{
		constexpr UINT SampleAxisCount = NumSamples == NumFPFilterSamples ? 2 : 4;
		constexpr FLOAT Step = NumSamples == NumFPFilterSamples ? 2.0f : 1.0f;
		constexpr FLOAT Center = NumSamples == NumFPFilterSamples ? 1.0f : 2.0f;
		FVector4 Offsets[NumSamples / 2];
		for (UINT Y = 0; Y < SampleAxisCount; ++Y)
		{
			const FLOAT OffsetY = (Step * Y - Center) / BufferSizeY;
			for (UINT X = 0; X < SampleAxisCount; X += 2)
			{
				Offsets[(Y * SampleAxisCount + X) / 2] = FVector4(
					(Step * X - Center) / BufferSizeX, OffsetY,
					OffsetY, (Step * (X + 1) - Center) / BufferSizeX);
			}
		}
		SetVertexShaderValues(GetVertexShader(), SampleOffsets, Offsets, ARRAY_COUNT(Offsets));
	}

private:
	FShaderParameter SampleOffsets;
};

class FDOFAndBloomGatherFallbackPixelShader : public FDOFAndBloomGatherShader
{
	DECLARE_SHADER_TYPE(FDOFAndBloomGatherFallbackPixelShader, Global);
public:
	FDOFAndBloomGatherFallbackPixelShader() {}
	explicit FDOFAndBloomGatherFallbackPixelShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FDOFAndBloomGatherShader(Initializer) {}
	static UBOOL ShouldCache(EShaderPlatform Platform) { return Platform == SP_PCD3D_SM2; }
	static void ModifyCompilationEnvironment(EShaderPlatform Platform, FShaderCompilerEnvironment& Environment)
	{
		SetGatherSampleCount(Environment, NumFPFilterSamples);
	}
};

}

FDOFAndBloomBlendShader::FDOFAndBloomBlendShader(const FGlobalShaderType::CompiledShaderInitializerType& Initializer)
	: FGlobalShader(Initializer), DepthOfField(Initializer.ParameterMap)
{
	SceneTextures.BindRetail(Initializer.ParameterMap);
	BlurredImage.Bind(Initializer.ParameterMap, TEXT("BlurredImage"), TRUE);
}

UBOOL FDOFAndBloomBlendShader::Serialize(FArchive& Ar)
{
	const UBOOL bOutdated = FShader::Serialize(Ar);
	Ar << DepthOfField;
	SceneTextures.SerializeRetail(Ar);
	Ar << BlurredImage;
	return bOutdated;
}

void FDOFAndBloomBlendShader::SetSceneTextures(const FViewInfo& View)
{
	SceneTextures.SetRetail(&View, this, FSceneTextureShaderParameters::ERetailSceneColorFilter::Point);
	SetTextureParameterDirectly(GetPixelShader(), BlurredImage,
		TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp, AM_Clamp>::GetRHI(),
		GSceneRenderTargets.GetFilterColorTexture(SRTI_FilterColor0));
}

namespace
{
class FDOFAndBloomBlendPixelShader : public FDOFAndBloomBlendShader
{
	DECLARE_SHADER_TYPE(FDOFAndBloomBlendPixelShader, Global);
public:
	FDOFAndBloomBlendPixelShader() {}
	explicit FDOFAndBloomBlendPixelShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FDOFAndBloomBlendShader(Initializer) {}
	static UBOOL ShouldCache(EShaderPlatform Platform) { return TRUE; }
	static void ModifyCompilationEnvironment(EShaderPlatform Platform, FShaderCompilerEnvironment& Environment) {}

	void Set(const FViewInfo& View, const FDepthOfFieldParams& DOF)
	{
		DepthOfField.SetPS(this, DOF);
		SetSceneTextures(View);
	}
};

class FDOFAndBloomBlendVertexShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(FDOFAndBloomBlendVertexShader, Global);
public:
	FDOFAndBloomBlendVertexShader() {}
	explicit FDOFAndBloomBlendVertexShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer)
	{
		SceneCoordinateScaleBias.Bind(Initializer.ParameterMap, TEXT("SceneCoordinateScaleBias"), TRUE);
	}
	static UBOOL ShouldCache(EShaderPlatform Platform) { return TRUE; }
	static void ModifyCompilationEnvironment(EShaderPlatform Platform, FShaderCompilerEnvironment& Environment) {}

	virtual UBOOL Serialize(FArchive& Ar)
	{
		const UBOOL bOutdated = FShader::Serialize(Ar);
		Ar << SceneCoordinateScaleBias;
		return bOutdated;
	}

	void Set(UINT BufferSizeX, UINT BufferSizeY)
	{
		SetScaleBias(FVector4(
			0.5f, -0.5f, 0.5f + GPixelCenterOffset / BufferSizeY, 0.5f + GPixelCenterOffset / BufferSizeX));
	}

	void SetScaleBias(const FVector4& ScaleBias)
	{
		SetVertexShaderValue(GetVertexShader(), SceneCoordinateScaleBias, ScaleBias);
	}

private:
	FShaderParameter SceneCoordinateScaleBias;
};

IMPLEMENT_SHADER_TYPE(template<>, TDOFAndBloomGatherPixelShader<NumFPFilterSamples>, TEXT("DOFAndBloomGatherPixelShader"), TEXT("Main"), SF_Pixel, RetailDOFShaderVersion, RetailDOFShaderLicenseeVersion);
IMPLEMENT_SHADER_TYPE(template<>, TDOFAndBloomGatherVertexShader<NumFPFilterSamples>, TEXT("DOFAndBloomGatherVertexShader"), TEXT("Main"), SF_Vertex, RetailDOFShaderVersion, RetailDOFShaderLicenseeVersion);
IMPLEMENT_SHADER_TYPE(template<>, TDOFAndBloomGatherPixelShader<MAX_FILTER_SAMPLES>, TEXT("DOFAndBloomGatherPixelShader"), TEXT("Main"), SF_Pixel, RetailDOFShaderVersion, RetailDOFShaderLicenseeVersion);
IMPLEMENT_SHADER_TYPE(template<>, TDOFAndBloomGatherVertexShader<MAX_FILTER_SAMPLES>, TEXT("DOFAndBloomGatherVertexShader"), TEXT("Main"), SF_Vertex, RetailDOFShaderVersion, RetailDOFShaderLicenseeVersion);
IMPLEMENT_SHADER_TYPE(, FDOFAndBloomGatherFallbackPixelShader, TEXT("DOFAndBloomGatherPixelShader"), TEXT("SM2Main"), SF_Pixel, RetailDOFShaderVersion, RetailDOFShaderLicenseeVersion);
IMPLEMENT_SHADER_TYPE(, FDOFAndBloomBlendPixelShader, TEXT("DOFAndBloomBlendPixelShader"), TEXT("Main"), SF_Pixel, RetailDOFShaderVersion, RetailDOFShaderLicenseeVersion);
IMPLEMENT_SHADER_TYPE(, FDOFAndBloomBlendVertexShader, TEXT("DOFAndBloomBlendVertexShader"), TEXT("Main"), SF_Vertex, RetailDOFShaderVersion, RetailDOFShaderLicenseeVersion);

template<UINT NumSamples, typename TPixelShader>
void BindGather(const FViewInfo& View, UINT BufferSizeX, UINT BufferSizeY,
	const FDepthOfFieldParams& DOF, FLOAT BloomScale, ESceneColorFilter Filter)
{
	TShaderMapRef<TDOFAndBloomGatherVertexShader<NumSamples> > VertexShader(GetGlobalShaderMap());
	TShaderMapRef<TPixelShader> PixelShader(GetGlobalShaderMap());
	VertexShader->Set(BufferSizeX, BufferSizeY);
	PixelShader->Set(View, DOF, BloomScale, Filter);
	static FGlobalBoundShaderState GatherState;
	SetGlobalBoundShaderState(GatherState, GFilterVertexDeclaration.VertexDeclarationRHI, *VertexShader, *PixelShader, sizeof(FFilterVertex));
}

}

FDOFAndBloomPostProcessSceneProxy::FDOFAndBloomPostProcessSceneProxy(const UDOFAndBloomEffect* Effect, const FPostProcessSettings* WorldSettings)
	: FPostProcessSceneProxy(Effect)
	, BlurKernelSize(WorldSettings ? WorldSettings->DOF_BlurKernelSize : Effect->BlurKernelSize)
	, BloomScale(WorldSettings ? WorldSettings->Bloom_Scale : Effect->BloomScale)
{
	DOF.FocusDistance = WorldSettings ? WorldSettings->DOF_FocusDistance : Effect->FocusDistance;
	DOF.FocusInnerRadius = WorldSettings ? WorldSettings->DOF_FocusInnerRadius : Effect->FocusInnerRadius;
	DOF.FalloffExponent = WorldSettings ? WorldSettings->DOF_FalloffExponent : Effect->FalloffExponent;
	DOF.MaxNearBlurAmount = WorldSettings ? WorldSettings->DOF_MaxNearBlurAmount : Effect->MaxNearBlurAmount;
	DOF.MaxFarBlurAmount = WorldSettings ? WorldSettings->DOF_MaxFarBlurAmount : Effect->MaxFarBlurAmount;
	if (WorldSettings && !WorldSettings->bEnableDOF)
	{
		DOF.MaxNearBlurAmount = DOF.MaxFarBlurAmount = 0.0f;
	}
	if (WorldSettings && !WorldSettings->bEnableBloom)
	{
		BloomScale = 0.0f;
	}
}

void FDOFAndBloomPostProcessSceneProxy::RenderGatherPass(FViewInfo& View)
{
	const UINT BufferSizeX = GSceneRenderTargets.GetBufferSizeX();
	const UINT BufferSizeY = GSceneRenderTargets.GetBufferSizeY();
	const UINT FilterSizeX = GSceneRenderTargets.GetFilterBufferSizeX();
	const UINT FilterSizeY = GSceneRenderTargets.GetFilterBufferSizeY();
	const UINT Downsample = GSceneRenderTargets.GetFilterDownsampleFactor();
	const UINT Width = View.RenderTargetSizeX / Downsample;
	const UINT Height = View.RenderTargetSizeY / Downsample;

	RHISetDepthState(TStaticDepthState<FALSE, CF_Always>::GetRHI());
	RHISetRasterizerState(TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
	RHISetBlendState(TStaticBlendState<>::GetRHI());

	GSceneRenderTargets.BeginRenderingFilter(SRTI_FilterColor0);
	RHIClear(TRUE, FLinearColor(0, 0, 0, 0), FALSE, 0, FALSE, 0);
	GSceneRenderTargets.FinishRenderingFilter(SRTI_FilterColor0);
	GSceneRenderTargets.BeginRenderingFilter(SRTI_FilterColor0);
	RHIClear(TRUE, FLinearColor(0, 0, 0, 0), FALSE, 0, FALSE, 0);

	if (GRHIShaderPlatform == SP_PCD3D_SM2)
	{
		BindGather<NumFPFilterSamples, FDOFAndBloomGatherFallbackPixelShader>(View, BufferSizeX, BufferSizeY, DOF, BloomScale, ESceneColorFilter::Bilinear);
	}
	else if (!GSystemSettings.bAllowQualityBloom && GSupportsFPFiltering)
	{
		BindGather<NumFPFilterSamples, TDOFAndBloomGatherPixelShader<NumFPFilterSamples> >(View, BufferSizeX, BufferSizeY, DOF, BloomScale, ESceneColorFilter::Bilinear);
	}
	else
	{
		BindGather<MAX_FILTER_SAMPLES, TDOFAndBloomGatherPixelShader<MAX_FILTER_SAMPLES> >(View, BufferSizeX, BufferSizeY, DOF, BloomScale, ESceneColorFilter::Point);
	}

	DrawDenormalizedQuad(1, 1, Width, Height, View.RenderTargetX, View.RenderTargetY,
		View.RenderTargetSizeX, View.RenderTargetSizeY, FilterSizeX, FilterSizeY, BufferSizeX, BufferSizeY);
	GSceneRenderTargets.FinishRenderingFilter(SRTI_FilterColor0);

}

UBOOL FDOFAndBloomPostProcessSceneProxy::Render(UINT, FViewInfo& View, const FMatrix&)
{
	const UINT BufferSizeX = GSceneRenderTargets.GetBufferSizeX();
	const UINT BufferSizeY = GSceneRenderTargets.GetBufferSizeY();
	const UINT FilterSizeX = GSceneRenderTargets.GetFilterBufferSizeX();
	const UINT FilterSizeY = GSceneRenderTargets.GetFilterBufferSizeY();
	const UINT Downsample = GSceneRenderTargets.GetFilterDownsampleFactor();
	const UINT Width = View.RenderTargetSizeX / Downsample;
	const UINT Height = View.RenderTargetSizeY / Downsample;

	RenderGatherPass(View);
	GaussianBlurFilterBuffer(Width, Height, BlurKernelSize);

	GSceneRenderTargets.BeginRenderingSceneColor();
	TShaderMapRef<FDOFAndBloomBlendVertexShader> VertexShader(GetGlobalShaderMap());
	TShaderMapRef<FDOFAndBloomBlendPixelShader> PixelShader(GetGlobalShaderMap());
	VertexShader->Set(BufferSizeX, BufferSizeY);
	PixelShader->Set(View, DOF);

	static FGlobalBoundShaderState BlendState;
	SetGlobalBoundShaderState(BlendState, GFilterVertexDeclaration.VertexDeclarationRHI, *VertexShader, *PixelShader, sizeof(FFilterVertex));
	DrawDenormalizedQuad(View.RenderTargetX, View.RenderTargetY, View.RenderTargetSizeX, View.RenderTargetSizeY,
		1, 1, Width, Height, BufferSizeX, BufferSizeY, FilterSizeX, FilterSizeY);
	GSceneRenderTargets.FinishRenderingSceneColor();
	return TRUE;
}
void BindRetailFourTapGatherVertexShader(FGlobalBoundShaderState& State, FShader* PixelShader, UINT Width, UINT Height)
{
	TShaderMapRef<TDOFAndBloomGatherVertexShader<NumFPFilterSamples> > VertexShader(GetGlobalShaderMap());
	SetGlobalBoundShaderState(State, GFilterVertexDeclaration.VertexDeclarationRHI,
		*VertexShader, PixelShader, sizeof(FFilterVertex));
	VertexShader->Set(Width, Height);
}

void BindRetailDOFBlendVertexShader(FGlobalBoundShaderState& State, FShader* PixelShader, const FVector4& ScaleBias)
{
	TShaderMapRef<FDOFAndBloomBlendVertexShader> VertexShader(GetGlobalShaderMap());
	SetGlobalBoundShaderState(State, GFilterVertexDeclaration.VertexDeclarationRHI,
		*VertexShader, PixelShader, sizeof(FFilterVertex));
	VertexShader->SetScaleBias(ScaleBias);
}

FPostProcessSceneProxy* UDOFAndBloomEffect::CreateSceneProxy(const FPostProcessSettings* WorldSettings)
{
	if (WorldSettings && !WorldSettings->bEnableDOF && !WorldSettings->bEnableBloom)
	{
		return NULL;
	}
	return new FDOFAndBloomPostProcessSceneProxy(this, WorldSettings);
}

UBOOL UDOFAndBloomEffect::IsShown(const FSceneView* View) const
{
	return (GSystemSettings.bAllowBloom || GSystemSettings.bAllowDepthOfField) && Super::IsShown(View);
}

static_assert(sizeof(UDEPRECATED_BloomEffect) == 0x64);
static_assert(sizeof(UDOFAndBloomEffect) == 0xa4);
static_assert(offsetof(UDOFAndBloomEffect, BloomScale) == 0xa0);

namespace UE3::RetailEngine
{
UClass* StaticClassBloomEffect()
{
	return UDEPRECATED_BloomEffect::StaticClass();
}

UClass* StaticClassDOFAndBloomEffect()
{
	return UDOFAndBloomEffect::StaticClass();
}
}
