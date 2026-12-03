extern INT GMotionBlurFullMotionBlur;

namespace
{
using ESceneColorFilter = FSceneTextureShaderParameters::ERetailSceneColorFilter;

class FMotionBlurVertexShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(FMotionBlurVertexShader, Global);
public:
	FMotionBlurVertexShader() {}
	explicit FMotionBlurVertexShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer) {}
	static UBOOL ShouldCache(EShaderPlatform) { return TRUE; }
	static void ModifyCompilationEnvironment(EShaderPlatform, FShaderCompilerEnvironment&) {}
};

class FMotionBlurPixelShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(FMotionBlurPixelShader, Global);
public:
	FMotionBlurPixelShader() {}
	explicit FMotionBlurPixelShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer)
	{
		SceneTextures.BindRetail(Initializer.ParameterMap);
		VelocityBuffer.Bind(Initializer.ParameterMap, TEXT("VelocityBuffer"), TRUE);
		ScreenToWorld.Bind(Initializer.ParameterMap, TEXT("ScreenToWorld"), TRUE);
		PrevViewProjMatrix.Bind(Initializer.ParameterMap, TEXT("PrevViewProjMatrix"), TRUE);
		StaticVelocityParameters.Bind(Initializer.ParameterMap, TEXT("StaticVelocityParameters"), TRUE);
		DynamicVelocityParameters.Bind(Initializer.ParameterMap, TEXT("DynamicVelocityParameters"), TRUE);
		RenderTargetClampParameter.Bind(Initializer.ParameterMap, TEXT("RenderTargetClampParameter"), TRUE);
	}
	static UBOOL ShouldCache(EShaderPlatform) { return TRUE; }
	static void ModifyCompilationEnvironment(EShaderPlatform, FShaderCompilerEnvironment&) {}

	virtual UBOOL Serialize(FArchive& Ar)
	{
		const UBOOL bOutdated = FShader::Serialize(Ar);
		SceneTextures.SerializeRetail(Ar);
		Ar << VelocityBuffer << ScreenToWorld << PrevViewProjMatrix
			<< StaticVelocityParameters << DynamicVelocityParameters << RenderTargetClampParameter;
		return bOutdated;
	}

	void Set(const FViewInfo& View, FLOAT Amount, FLOAT MaxVelocity)
	{
		SceneTextures.SetRetail(&View, this, ESceneColorFilter::Bilinear);
		SetTextureParameterDirectly(GetPixelShader(), VelocityBuffer,
			TStaticSamplerState<SF_Trilinear, AM_Clamp, AM_Clamp, AM_Clamp>::GetRHI(),
			GSceneRenderTargets.GetVelocityTexture());
		const FLOAT MaxVelocityX = MaxVelocity * (16.0f / 1280.0f);
		const FLOAT MaxVelocityY = MaxVelocityX * (View.SizeY / View.SizeX);
		const FLOAT CameraAmount = static_cast<const FSceneViewState*>(View.State)->MotionBlurTimeScale * Amount;
		SetPixelShaderValue(GetPixelShader(), StaticVelocityParameters,
			FVector4(CameraAmount * 0.5f, CameraAmount * -0.5f, MaxVelocityX, MaxVelocityY));
		SetPixelShaderValue(GetPixelShader(), DynamicVelocityParameters,
			FVector4(MaxVelocityX, -MaxVelocityY, 0.f, 0.f));

		const FLOAT DepthScale = 1.f - Z_PRECISION;
		FMatrix ScreenToPrevious = FMatrix(FPlane(1, 0, 0, 0), FPlane(0, 1, 0, 0),
			FPlane(0, 0, DepthScale, 1), FPlane(0, 0, -View.NearClippingDistance * DepthScale, 0))
			* View.InvViewProjectionMatrix;
		ScreenToPrevious.M[0][3] = ScreenToPrevious.M[1][3] = ScreenToPrevious.M[2][3] = 0.f;
		ScreenToPrevious.M[3][3] = 1.f;
		SetPixelShaderValue(GetPixelShader(), PrevViewProjMatrix, ScreenToPrevious * View.PrevViewProjMatrix);

		const FLOAT InvWidth = 1.f / GSceneRenderTargets.GetBufferSizeX();
		const FLOAT InvHeight = 1.f / GSceneRenderTargets.GetBufferSizeY();
		SetPixelShaderValue(GetPixelShader(), RenderTargetClampParameter, FVector4(
			(View.RenderTargetX - GPixelCenterOffset) * InvWidth,
			(View.RenderTargetY - GPixelCenterOffset) * InvHeight,
			(View.RenderTargetX + View.RenderTargetSizeX - GPixelCenterOffset) * InvWidth,
			(View.RenderTargetY + View.RenderTargetSizeY - GPixelCenterOffset) * InvHeight));
	}
private:
	FSceneTextureShaderParameters SceneTextures;
	FShaderResourceParameter VelocityBuffer;
	FShaderParameter ScreenToWorld;
	FShaderParameter PrevViewProjMatrix;
	FShaderParameter StaticVelocityParameters;
	FShaderParameter DynamicVelocityParameters;
	FShaderParameter RenderTargetClampParameter;
};

class FMotionBlurPixelShaderDynamicVelocitiesOnly : public FMotionBlurPixelShader
{
	DECLARE_SHADER_TYPE(FMotionBlurPixelShaderDynamicVelocitiesOnly, Global);
public:
	FMotionBlurPixelShaderDynamicVelocitiesOnly() {}
	explicit FMotionBlurPixelShaderDynamicVelocitiesOnly(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FMotionBlurPixelShader(Initializer) {}
};

IMPLEMENT_SHADER_TYPE(, FMotionBlurVertexShader, TEXT("MotionBlurShader"), TEXT("MainVertexShader"), SF_Vertex, 502, 40);
IMPLEMENT_SHADER_TYPE(, FMotionBlurPixelShader, TEXT("MotionBlurShader"), TEXT("MainPixelShader"), SF_Pixel, 508, 40);
IMPLEMENT_SHADER_TYPE(, FMotionBlurPixelShaderDynamicVelocitiesOnly, TEXT("MotionBlurShader"), TEXT("MainPixelShaderDynamicVelocitiesOnly"), SF_Pixel, 508, 40);

class FMotionBlurPostProcessSceneProxy : public FPostProcessSceneProxy
{
public:
	FMotionBlurPostProcessSceneProxy(const UMotionBlurEffect* Effect, const FPostProcessSettings* WorldSettings)
		: FPostProcessSceneProxy(Effect)
		, MaxVelocity(WorldSettings ? WorldSettings->MotionBlur_MaxVelocity : Effect->MaxVelocity)
		, Amount(WorldSettings ? WorldSettings->MotionBlur_Amount : Effect->MotionBlurAmount)
		, bFullMotionBlur(WorldSettings ? WorldSettings->MotionBlur_FullMotionBlur : Effect->FullMotionBlur)
		, RotationThreshold(WorldSettings ? WorldSettings->MotionBlur_CameraRotationThreshold : Effect->CameraRotationThreshold)
		, TranslationThreshold(WorldSettings ? WorldSettings->MotionBlur_CameraTranslationThreshold : Effect->CameraTranslationThreshold)
	{
		if (GMotionBlurFullMotionBlur >= 0)
			bFullMotionBlur = GMotionBlurFullMotionBlur > 0;
	}

	virtual UBOOL RequiresVelocities(FMotionBlurParams& Params) const
	{
		Params.MotionBlurAmount = Amount;
		Params.MaxVelocity = MaxVelocity;
		Params.bFullMotionBlur = bFullMotionBlur;
		Params.RotationThreshold = RotationThreshold;
		Params.TranslationThreshold = TranslationThreshold;
		return TRUE;
	}

	virtual UBOOL RequiresPreviousTransforms(const FViewInfo&) const
	{
		return TRUE;
	}

	virtual UBOOL Render(const FScene*, UINT, FViewInfo& View, const FMatrix&, FSceneColorLDRInfo&)
	{
		if (!View.State || !View.bRequiresVelocities || !GSystemSettings.bAllowMotionBlur)
			return FALSE;

		RHISetDepthState(TStaticDepthState<FALSE, CF_Always>::GetRHI());
		RHISetRasterizerState(TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
		RHISetBlendState(TStaticBlendState<>::GetRHI());

		const UBOOL bLDR = View.bUseLDRSceneColor;
		const UBOOL bDrawToView = bLDR && FinalEffectInGroup;
		UINT TargetWidth = GSceneRenderTargets.GetBufferSizeX();
		UINT TargetHeight = GSceneRenderTargets.GetBufferSizeY();
		if (bDrawToView)
		{
			RHISetRenderTarget(View.Family->RenderTarget->GetRenderTargetSurface(), FSurfaceRHIRef());
			TargetWidth = View.Family->RenderTarget->GetSizeX();
			TargetHeight = View.Family->RenderTarget->GetSizeY();
		}
		else if (bLDR)
			GSceneRenderTargets.BeginRenderingSceneColorLDR();
		else
			GSceneRenderTargets.BeginRenderingSceneColor();

		TShaderMapRef<FMotionBlurVertexShader> VertexShader(GetGlobalShaderMap());
		if (bFullMotionBlur)
			Bind<FMotionBlurPixelShader>(View, *VertexShader);
		else
			Bind<FMotionBlurPixelShaderDynamicVelocitiesOnly>(View, *VertexShader);

		RHISetColorWriteMask(CW_RGB);
		const UBOOL bUseViewRect = bLDR &&
			(View.X > 0.f || View.Y > 0.f || TargetWidth > View.SizeX || TargetHeight > View.SizeY);
		DrawDenormalizedQuad(
			bUseViewRect ? View.X : View.RenderTargetX, bUseViewRect ? View.Y : View.RenderTargetY,
			bUseViewRect ? View.SizeX : View.RenderTargetSizeX, bUseViewRect ? View.SizeY : View.RenderTargetSizeY,
			View.RenderTargetX, View.RenderTargetY, View.RenderTargetSizeX, View.RenderTargetSizeY,
			TargetWidth, TargetHeight, GSceneRenderTargets.GetBufferSizeX(), GSceneRenderTargets.GetBufferSizeY());
		RHISetColorWriteMask(CW_RGBA);

		if (!bLDR)
			GSceneRenderTargets.FinishRenderingSceneColor();
		else if (!bDrawToView)
			GSceneRenderTargets.FinishRenderingSceneColorLDR();
		return TRUE;
	}

private:
	template<typename TPixelShader>
	void Bind(const FViewInfo& View, FMotionBlurVertexShader* VertexShader)
	{
		TShaderMapRef<TPixelShader> PixelShader(GetGlobalShaderMap());
		static FGlobalBoundShaderState State;
		SetGlobalBoundShaderState(State, GFilterVertexDeclaration.VertexDeclarationRHI,
			VertexShader, *PixelShader, sizeof(FFilterVertex));
		PixelShader->Set(View, Amount, MaxVelocity);
	}

	FLOAT MaxVelocity;
	FLOAT Amount;
	UBOOL bFullMotionBlur;
	FLOAT RotationThreshold;
	FLOAT TranslationThreshold;
};
}

FPostProcessSceneProxy* UMotionBlurEffect::CreateSceneProxy(const FPostProcessSettings* WorldSettings)
{
	if (GIsTiledScreenshot || (WorldSettings && !WorldSettings->bEnableMotionBlur))
		return NULL;
	return new FMotionBlurPostProcessSceneProxy(this, WorldSettings);
}

UBOOL UMotionBlurEffect::IsShown(const FSceneView* View) const
{
	return (View->Family->ShowFlags & SHOW_MotionBlur)
		&& View->Family->bAllowMotionBlur
		&& GSystemSettings.bAllowMotionBlur
		&& Super::IsShown(View);
}

static_assert(sizeof(UMotionBlurEffect) == 0x78);
static_assert(offsetof(UMotionBlurEffect, MaxVelocity) == 0x64);
static_assert(offsetof(UMotionBlurEffect, CameraTranslationThreshold) == 0x74);

namespace UE3::RetailEngine
{
UClass* StaticClassMotionBlurEffect()
{
	return UMotionBlurEffect::StaticClass();
}
}
