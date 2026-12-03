#include "EnginePrivate.h"
#include "ScenePrivate.h"
#include "DynamicPrimitiveDrawing.inl"
#include "UnTextureLayout.h"

#if UE3_RETAIL_TD

static_assert(offsetof(UEngine, ShadowFilterRadius) == 0x34c);

const UINT SHADOW_BORDER = 5;
TGlobalResource<FShadowFrustumVertexDeclaration> GShadowFrustumVertexDeclaration;

UBOOL ShouldUseBranchingPCF(BYTE ProjectionTechnique)
{
	if (GRHIShaderPlatform == SP_PCD3D_SM2)
	{
		return FALSE;
	}
	if (!GSupportsHardwarePCF)
	{
		return TRUE;
	}
	switch (ProjectionTechnique)
	{
	case ShadowProjTech_Default:
		return GEngine->bEnableBranchingPCFShadows;
	case ShadowProjTech_BPCF_Low:
	case ShadowProjTech_BPCF_Medium:
	case ShadowProjTech_BPCF_High:
		return TRUE;
	default:
		return FALSE;
	}
}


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


namespace
{
FGlobalBoundShaderState ProjectionMaskState;

template<class SamplePolicy>
void BindUniformShadowProjection(FShadowProjectionVertexShader* VertexShader, const FSceneView& View, const FProjectedShadowInfo& Shadow)
{
	TShaderMapRef<TShadowProjectionPixelShader<SamplePolicy>> PixelShader(GetGlobalShaderMap());
	PixelShader->SetParameters(View, Shadow);
	static FGlobalBoundShaderState State;
	SetGlobalBoundShaderState(State, GShadowFrustumVertexDeclaration.VertexDeclarationRHI, VertexShader, *PixelShader, sizeof(FVector));
}

void BindUniformShadowProjection(FShadowProjectionVertexShader* VertexShader, const FSceneView& View, const FProjectedShadowInfo& Shadow)
{
	const INT Quality = INT(Shadow.LightSceneInfo->ShadowFilterQuality) + GSystemSettings.ShadowFilterQualityBias;
	const UBOOL bUseFourSamples = Quality < 0 || BYTE(Quality) == 0 || GRHIShaderPlatform == SP_PCD3D_SM2;
	if (GSupportsHardwarePCF)
	{
		if (bUseFourSamples)
		{
			BindUniformShadowProjection<F4SampleHwPCF>(VertexShader, View, Shadow);
		}
		else
		{
			BindUniformShadowProjection<F16SampleHwPCF>(VertexShader, View, Shadow);
		}
	}
	else if (bUseFourSamples)
	{
		BindUniformShadowProjection<F4SampleManualPCF>(VertexShader, View, Shadow);
	}
	else if (GSupportsFetch4)
	{
		BindUniformShadowProjection<F16SampleFetch4PCF>(VertexShader, View, Shadow);
	}
	else
	{
		BindUniformShadowProjection<F16SampleManualPCF>(VertexShader, View, Shadow);
	}
}

void DrawReceiverFrustum(const FVector* Vertices)
{
	RHIDrawIndexedPrimitiveUP(PT_TriangleList, 0, 8, 12, GCubeIndices, sizeof(WORD), Vertices, sizeof(FVector));
}
}

void FProjectedShadowInfo::RenderProjection(const FViewInfo& View, BYTE DPGIndex) const
{
	const FPrimitiveViewRelevance Relevance = ParentSceneInfo->Proxy->GetViewRelevance(&View);
	if (!Relevance.bShadowRelevance || !Relevance.GetDPG(DPGIndex))
	{
		return;
	}

	const UBOOL bBetterModulation = LightSceneInfo->UsesSeparateModulatedShadowReceivers();
	const UBOOL bModulated = LightSceneInfo->LightShadowMode == LightShadow_Modulate ||
		LightSceneInfo->LightShadowMode == LightShadow_ModulateBetter;
	FVector Vertices[8];
	GetReceiverFrustumVertices(Vertices);

	TShaderMapRef<FShadowProjectionVertexShader> VertexShader(GetGlobalShaderMap());
	RHISetDepthState(TStaticDepthState<FALSE, CF_LessEqual>::GetRHI());
	RHISetColorWriteEnable(FALSE);
	if (bPreShadow)
	{
		RHISetStencilState(TStaticStencilState<TRUE, CF_Always, SO_Keep, SO_Keep, SO_Replace,
			FALSE, CF_Always, SO_Keep, SO_Keep, SO_Keep, 0xff, 0xff, 1>::GetRHI());

		if (bBetterModulation)
		{
			RHISetBlendState(TStaticBlendState<BO_Add, BF_One, BF_Zero, BO_Add, BF_Zero, BF_One, CF_LessEqual, 0>::GetRHI());
			DrawReceiverMask(View, DPGIndex, ReceiverPrimitives);
		}
		else
		{
			TDynamicPrimitiveDrawer<FDepthDrawingPolicyFactory> Drawer(
				&View, DPGIndex, FDepthDrawingPolicyFactory::ContextType(DDM_AllOccluders), TRUE);
			for (INT Index = 0; Index < ReceiverPrimitives.Num(); ++Index)
			{
				const FPrimitiveSceneInfo* Primitive = ReceiverPrimitives(Index);
				Drawer.SetPrimitive(Primitive);
				Primitive->Proxy->DrawDynamicElements(&Drawer, &View, DPGIndex, 0);
			}
		}
	}
	else
	{
		RHISetRasterizerState(TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
		RHISetStencilState(TStaticStencilState<TRUE, CF_Always, SO_Keep, SO_Keep, SO_Increment,
			TRUE, CF_Always, SO_Keep, SO_Keep, SO_Decrement, 0xff, 0xff>::GetRHI());
		SetGlobalBoundShaderState(ProjectionMaskState, GShadowFrustumVertexDeclaration.VertexDeclarationRHI,
			*VertexShader, NULL, sizeof(FVector));
		DrawReceiverFrustum(Vertices);

		if (bBetterModulation)
		{
			RHISetBlendState(TStaticBlendState<BO_Add, BF_One, BF_Zero, BO_Add, BF_Zero, BF_One, CF_Greater, 0>::GetRHI());
			RHISetStencilState(TStaticStencilState<TRUE, CF_NotEqual, SO_Keep, SO_Keep, SO_Replace,
				FALSE, CF_Always, SO_Keep, SO_Keep, SO_Keep, 0xff, 0xff, 2>::GetRHI());
			DrawReceiverMask(View, DPGIndex, ModulatedReceiverPrimitives);
		}
	}

	RHISetDepthState(TStaticDepthState<FALSE, CF_Always>::GetRHI());
	RHISetColorWriteEnable(TRUE);
	RHISetRasterizerState(View.bReverseCulling
		? TStaticRasterizerState<FM_Solid, CM_CCW>::GetRHI()
		: TStaticRasterizerState<FM_Solid, CM_CW>::GetRHI());
	RHISetStencilState(TStaticStencilState<TRUE, CF_NotEqual, SO_Keep, SO_Keep, SO_Keep,
		FALSE, CF_Always, SO_Keep, SO_Keep, SO_Keep, 0xff, 0xff, 0>::GetRHI());
	if (bModulated)
	{
		RHISetBlendState(TStaticBlendState<BO_Add, BF_DestColor, BF_Zero, BO_Add, BF_Zero, BF_One>::GetRHI());
		BindModulatedShadowProjection(View, *this);
	}
	else
	{
		RHISetBlendState(TStaticBlendState<BO_Add, BF_DestColor, BF_Zero>::GetRHI());
		if (ShouldUseBranchingPCF(LightSceneInfo->ShadowProjectionTechnique))
		{
			BindBranchingShadowProjection(*VertexShader, View, *this);
		}
		else
		{
			BindUniformShadowProjection(*VertexShader, View, *this);
		}
	}

	DrawReceiverFrustum(Vertices);
	RHISetStencilState(TStaticStencilState<>::GetRHI());
	RHIClear(FALSE, FLinearColor::Black, FALSE, 0.0f, TRUE, 0);
}

IMPLEMENT_COMPARE_POINTER(FProjectedShadowInfo, RetailProjectedShadowTile,
	{ return INT(B->ResolutionX) - INT(A->ResolutionX); });

UBOOL FSceneRenderer::RenderProjectedShadows(const FLightSceneInfo* Light, UINT DPGIndex)
{
	TArray<FProjectedShadowInfo*, SceneRenderingAllocator> Shadows;
	for (INT Index = 0; Index < ProjectedShadows.Num(); ++Index)
	{
		FProjectedShadowInfo& Shadow = ProjectedShadows(Index);
		if (Shadow.LightSceneInfo != Light)
		{
			continue;
		}
		for (INT ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex)
		{
			const FViewInfo& View = Views(ViewIndex);
			if (Shadow.ParentSceneInfo->Proxy->GetViewRelevance(&View).GetDPG(DPGIndex) &&
				View.ProjectedShadowVisibilityMap(Index))
			{
				Shadows.AddItem(&Shadow);
				break;
			}
		}
	}
	if (Shadows.Num() == 0)
	{
		return FALSE;
	}

	Sort<USE_COMPARE_POINTER(FProjectedShadowInfo, RetailProjectedShadowTile)>(&Shadows(0), Shadows.Num());
	UBOOL bDirty = FALSE;
	const FIntPoint AtlasSize = GSceneRenderTargets.GetShadowDepthTextureResolution(FALSE);
	const UINT BorderWidth = 2 * SHADOW_BORDER;
	while (TRUE)
	{
		FTextureLayout Layout(1, 1, AtlasSize.X, AtlasSize.Y, FALSE, FALSE);
		INT NumAllocated = 0;
		for (INT Index = 0; Index < Shadows.Num(); ++Index)
		{
			FProjectedShadowInfo& Shadow = *Shadows(Index);
			if (!Shadow.bRendered && Layout.AddElement(Shadow.X, Shadow.Y, Shadow.ResolutionX + BorderWidth, Shadow.ResolutionY + BorderWidth))
			{
				Shadow.bAllocated = TRUE;
				++NumAllocated;
			}
		}
		if (NumAllocated == 0)
		{
			break;
		}

		GSceneRenderTargets.BeginRenderingShadowDepth(FALSE);
		FResolveRect Resolve(0, 0, 0, 0);
		for (INT Index = 0; Index < Shadows.Num(); ++Index)
		{
			const FProjectedShadowInfo& Shadow = *Shadows(Index);
			if (Shadow.bAllocated)
			{
				Shadow.RenderDepth(*this, DPGIndex);
				Resolve.X2 = Max(Resolve.X2, INT(Shadow.X + Shadow.ResolutionX + BorderWidth));
				Resolve.Y2 = Max(Resolve.Y2, INT(Shadow.Y + Shadow.ResolutionY + BorderWidth));
			}
		}
		GSceneRenderTargets.FinishRenderingShadowDepth(FALSE, DPGIndex == SDPG_UnrealEdForeground ? FResolveRect() : Resolve);

		if (Light->LightShadowMode == LightShadow_Modulate || Light->LightShadowMode == LightShadow_ModulateBetter)
		{
			GSceneRenderTargets.BeginRenderingSceneColor(RTUsage_Default);
		}
		else
		{
			GSceneRenderTargets.BeginRenderingLightAttenuation();
		}

		for (INT ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex)
		{
			const FViewInfo& View = Views(ViewIndex);
			RHISetViewport(View.RenderTargetX, View.RenderTargetY, 0.0f,
				View.RenderTargetX + View.RenderTargetSizeX, View.RenderTargetY + View.RenderTargetSizeY, 1.0f);
			RHISetViewParameters(View);
			Light->SetScissorRect(&View);
			for (INT Index = 0; Index < Shadows.Num(); ++Index)
			{
				const FProjectedShadowInfo& Shadow = *Shadows(Index);
				if (Shadow.bAllocated)
				{
					Shadow.RenderProjection(View, DPGIndex);
				}
			}
			RHISetScissorRect(FALSE, 0, 0, 0, 0);
		}

		for (INT Index = 0; Index < Shadows.Num(); ++Index)
		{
			FProjectedShadowInfo& Shadow = *Shadows(Index);
			if (Shadow.bAllocated)
			{
				Shadow.bAllocated = FALSE;
				Shadow.bRendered = TRUE;
			}
		}
		bDirty = Views.Num() != 0;
	}
	return bDirty;
}

#endif
