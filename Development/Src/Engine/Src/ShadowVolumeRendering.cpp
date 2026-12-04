/*=============================================================================
	ShadowVolumeRendering.cpp: Stencil shadow volume drawing.
=============================================================================*/

#include "EnginePrivate.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
#include "GlobalShader.h"
#include "ScenePrivate.h"
#include "SceneFilterRendering.h"
#include "ShadowVolumeRendering.h"
#include "LocalShadowVertexFactory.h"
#if UE3_RETAIL_TD
#include "BranchingPCFShadowRendering.h"
#include "LightRendering.h"
#include "PointLightSceneInfo.h"
#endif

static UBOOL GAllowShadowVolumes = TRUE;

void LoadShadowVolumeConfig(const TCHAR* IniFilename)
{
	GConfig->GetBool(TEXT("Engine.Engine"), TEXT("AllowShadowVolumes"), GAllowShadowVolumes, IniFilename);
}

UBOOL ShouldUseShadowVolumes()
{
	const UBOOL bCookingConsole = (GCookingTarget & (UE3::PLATFORM_Xbox360 | UE3::PLATFORM_PS3)) != 0;
	return (GIsEditor && !bCookingConsole) || (GAllowShadowVolumes && (GIsGame || bCookingConsole));
}

template<UBOOL bStaticMesh>
static void CalcShadowVolumePlaneDots(FLOAT* PlaneDots, const WORD* TriangleIndices, INT NumTriangleIndices,
	const FVector4& LocalLightPosition, const void* Positions, UINT Stride)
{
	const BYTE* Source = static_cast<const BYTE*>(Positions);
	const FVector LightPosition(LocalLightPosition.X, LocalLightPosition.Y, LocalLightPosition.Z);
	for (INT FirstIndex = 0; FirstIndex < NumTriangleIndices; FirstIndex += 3)
	{
		const FVector& A = *reinterpret_cast<const FVector*>(Source + Stride * TriangleIndices[FirstIndex]);
		const FVector& B = *reinterpret_cast<const FVector*>(Source + Stride * TriangleIndices[FirstIndex + 1]);
		const FVector& C = *reinterpret_cast<const FVector*>(Source + Stride * TriangleIndices[FirstIndex + 2]);
		const FVector Normal = (B - C) ^ (A - C);
		const FVector ToLight = LightPosition - A * LocalLightPosition.W;
		const FLOAT X = Normal.X * ToLight.X;
		const FLOAT Y = Normal.Y * ToLight.Y;
		const FLOAT Z = Normal.Z * ToLight.Z;
		*PlaneDots++ = bStaticMesh ? (X + Z) + Y : (Z + Y) + X;
	}
}

void CalcStaticShadowVolumePlaneDots(FLOAT* PlaneDots, const WORD* TriangleIndices, INT NumTriangleIndices,
	const FVector4& LocalLightPosition, const void* Positions, UINT Stride)
{
	CalcShadowVolumePlaneDots<TRUE>(PlaneDots, TriangleIndices, NumTriangleIndices, LocalLightPosition, Positions, Stride);
}

void CalcSkinnedShadowVolumePlaneDots(FLOAT* PlaneDots, const WORD* TriangleIndices, INT NumTriangleIndices,
	const FVector4& LocalLightPosition, const void* Positions, UINT Stride)
{
	CalcShadowVolumePlaneDots<FALSE>(PlaneDots, TriangleIndices, NumTriangleIndices, LocalLightPosition, Positions, Stride);
}

static UBOOL IsShadowFacing(FLOAT PlaneDot)
{
	DWORD Bits;
	appMemcpy(&Bits, &PlaneDot, sizeof(Bits));
	return Bits >> 31;
}

void BuildShadowVolumeIndices(TArray<WORD>& Indices, const WORD* TriangleIndices, INT NumTriangleIndices,
	const TArray<FMeshEdge>& Edges, UINT NumVertices, const FLOAT* PlaneDots)
{
	const WORD ExtrudeOffset = static_cast<WORD>(NumVertices);
	Indices.Empty(NumTriangleIndices * 2);
	for (INT Triangle = 0; Triangle < NumTriangleIndices / 3; ++Triangle)
	{
		if (IsShadowFacing(PlaneDots[Triangle]))
		{
			const WORD A = TriangleIndices[Triangle * 3];
			const WORD B = TriangleIndices[Triangle * 3 + 1];
			const WORD C = TriangleIndices[Triangle * 3 + 2];
			const INT Base = Indices.Add(6);
			Indices(Base) = C + ExtrudeOffset;
			Indices(Base + 1) = B + ExtrudeOffset;
			Indices(Base + 2) = A + ExtrudeOffset;
			Indices(Base + 3) = A;
			Indices(Base + 4) = B;
			Indices(Base + 5) = C;
		}
	}
	for (INT EdgeIndex = 0; EdgeIndex < Edges.Num(); ++EdgeIndex)
	{
		const FMeshEdge& Edge = Edges(EdgeIndex);
		const UBOOL bFront = IsShadowFacing(PlaneDots[Edge.Faces[0]]);
		const UBOOL bOpposite = Edge.Faces[1] != INDEX_NONE && IsShadowFacing(PlaneDots[Edge.Faces[1]]);
		if (bFront != bOpposite)
		{
			const WORD A = static_cast<WORD>(Edge.Vertices[bFront ? 0 : 1]);
			const WORD B = static_cast<WORD>(Edge.Vertices[bFront ? 1 : 0]);
			const INT Base = Indices.Add(6);
			Indices(Base) = B;
			Indices(Base + 1) = B + ExtrudeOffset;
			Indices(Base + 2) = A + ExtrudeOffset;
			Indices(Base + 3) = A + ExtrudeOffset;
			Indices(Base + 4) = A;
			Indices(Base + 5) = B;
		}
	}
}

class FShadowVolumeVertexShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(FShadowVolumeVertexShader,Global);
public:
	FShadowVolumeVertexShader() {}
	FShadowVolumeVertexShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer)
	{
		LightPosition.Bind(Initializer.ParameterMap, TEXT("LightPosition"));
		BaseExtrusion.Bind(Initializer.ParameterMap, TEXT("BaseExtrusion"));
		LocalToWorld.Bind(Initializer.ParameterMap, TEXT("LocalToWorld"), TRUE);
	}

	static UBOOL ShouldCache(EShaderPlatform Platform)
	{
		return TRUE;
	}

	virtual UBOOL Serialize(FArchive& Ar)
	{
		const UBOOL bOutdated = FGlobalShader::Serialize(Ar);
		Ar << LightPosition << BaseExtrusion << LocalToWorld;
		return bOutdated;
	}

	void SetParameters(const FVector4& InLightPosition, FLOAT InBaseExtrusion, const FMatrix& InLocalToWorld)
	{
		SetVertexShaderValue(GetVertexShader(), LightPosition, InLightPosition);
		SetVertexShaderValue(GetVertexShader(), BaseExtrusion, InBaseExtrusion);
		SetVertexShaderValue(GetVertexShader(), LocalToWorld, InLocalToWorld);
	}

private:
	FShaderParameter LightPosition;
	FShaderParameter BaseExtrusion;
	FShaderParameter LocalToWorld;
};

static const INT ShadowVolumeShaderPackageVersion = 502;
#if UE3_RETAIL_TD
// The stock registration macro raises the package floor to UE3.10897's cache version.
#define IMPLEMENT_RETAIL_SHADOW_VOLUME_SHADER(TemplatePrefix, ShaderClass, Source, Frequency) \
	TemplatePrefix ShaderClass::ShaderMetaType ShaderClass::StaticType( \
		TEXT(#ShaderClass), TEXT(Source), TEXT("Main"), Frequency, ShadowVolumeShaderPackageVersion, 40, \
		ShaderClass::ConstructSerializedInstance, ShaderClass::ConstructCompiledInstance, \
		ShaderClass::ModifyCompilationEnvironment, ShaderClass::ShouldCache);

IMPLEMENT_RETAIL_SHADOW_VOLUME_SHADER(, FShadowVolumeVertexShader, "ShadowVolumeVertexShader", SF_Vertex);
#else
IMPLEMENT_SHADER_TYPE(, FShadowVolumeVertexShader, TEXT("ShadowVolumeVertexShader"), TEXT("Main"), SF_Vertex, ShadowVolumeShaderPackageVersion, 0);
#endif

class FShadowVolumeVertexDeclaration : public FRenderResource
{
public:
	FVertexDeclarationRHIRef VertexDeclarationRHI;

	virtual void InitRHI()
	{
		FVertexDeclarationElementList Elements;
		Elements.AddItem(FVertexElement(0, 0, VET_Float3, VEU_Position, 0));
		Elements.AddItem(FVertexElement(0, sizeof(FVector), VET_Float1, VEU_TextureCoordinate, 0));
		VertexDeclarationRHI = RHICreateVertexDeclaration(Elements);
	}

	virtual void ReleaseRHI()
	{
		VertexDeclarationRHI.SafeRelease();
	}
};

static TGlobalResource<FShadowVolumeVertexDeclaration> GShadowVolumeVertexDeclaration;
static FGlobalBoundShaderState GShadowVolumeBoundShaderState;

#if UE3_RETAIL_TD
FStencilShadowVolumeDrawer::FStencilShadowVolumeDrawer(const FLightSceneInfo& InLight)
	: Light(InLight)
	, bDrawn(FALSE)
{
}

void FStencilShadowVolumeDrawer::BeginView(const FSceneView& View)
{
	GSceneRenderTargets.BeginRenderingShadowStencil();
	RHISetViewport(View.RenderTargetX, View.RenderTargetY, 0.0f,
		View.RenderTargetX + View.RenderTargetSizeX, View.RenderTargetY + View.RenderTargetSizeY, 1.0f);
	RHISetViewParametersWithOverrides(View, View.ViewProjectionMatrix, View.DiffuseOverrideParameter, View.SpecularOverrideParameter);
	Light.SetScissorRect(&View);
}
#else
FStencilShadowVolumeDrawer::FStencilShadowVolumeDrawer(const FSceneView& InView, const FLightSceneInfo& InLight)
	: View(InView)
	, Light(InLight)
	, bDrawn(FALSE)
{
}
#endif

FStencilShadowVolumeDrawer::~FStencilShadowVolumeDrawer()
{
	if (bDrawn)
	{
#if UE3_RETAIL_TD
		RHISetDepthState(TStaticDepthState<TRUE, CF_LessEqual>::GetRHI());
#endif
		RHISetColorWriteEnable(TRUE);
		RHISetStencilState(TStaticStencilState<>::GetRHI());
#if UE3_RETAIL_TD
		RHISetRasterizerState(TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
#else
		RHISetScissorRect(FALSE, 0, 0, 0, 0);
#endif
	}
#if UE3_RETAIL_TD
	GSceneRenderTargets.FinishRenderingShadowStencil();
#endif
}

void FStencilShadowVolumeDrawer::PrepareVolume(const FMatrix& LocalToWorld)
{
	if (!bDrawn)
	{
#if !UE3_RETAIL_TD
		GSceneRenderTargets.BeginRenderingLightAttenuation();
		RHISetViewport(View.RenderTargetX, View.RenderTargetY, 0.f,
			View.RenderTargetX + View.RenderTargetSizeX, View.RenderTargetY + View.RenderTargetSizeY, 1.f);
		RHISetViewParametersWithOverrides(View, View.ViewProjectionMatrix,
			View.DiffuseOverrideParameter, View.SpecularOverrideParameter);
		Light.SetScissorRect(&View);
		RHISetColorWriteEnable(FALSE);
#endif
		RHISetDepthState(TStaticDepthState<FALSE,CF_Less>::GetRHI());
		RHISetRasterizerState(TStaticRasterizerState<FM_Solid,CM_None>::GetRHI());
		bDrawn = TRUE;
	}

	typedef TStaticStencilState<
		TRUE,CF_Always,SO_Keep,SO_Decrement,SO_Keep,
		TRUE,CF_Always,SO_Keep,SO_Increment,SO_Keep> FNormalShadowStencil;
	typedef TStaticStencilState<
		TRUE,CF_Always,SO_Keep,SO_Increment,SO_Keep,
		TRUE,CF_Always,SO_Keep,SO_Decrement,SO_Keep> FReverseShadowStencil;
	const FLOAT Determinant = LocalToWorld.Determinant();
	DWORD DeterminantBits;
	appMemcpy(&DeterminantBits, &Determinant, sizeof(DeterminantBits));
	RHISetStencilState(DeterminantBits >> 31 ? FReverseShadowStencil::GetRHI() : FNormalShadowStencil::GetRHI());
}

void FStencilShadowVolumeDrawer::DrawVolume(const FVertexBuffer& Vertices, const TArray<WORD>& Indices,
	const FMatrix& LocalToWorld, UINT VertexCount, FLOAT BaseExtrusion)
{
	PrepareVolume(LocalToWorld);
	TShaderMapRef<FShadowVolumeVertexShader> VertexShader(GetGlobalShaderMap());
	SetGlobalBoundShaderState(GShadowVolumeBoundShaderState,
		GShadowVolumeVertexDeclaration.VertexDeclarationRHI, *VertexShader, NULL, sizeof(FVector4));
	VertexShader->SetParameters(Light.GetPosition(), BaseExtrusion, LocalToWorld);
	RHISetStreamSource(0, Vertices.VertexBufferRHI, sizeof(FVector4), 0, FALSE, 0, 1);
	const FIndexBufferRHIRef IndexBuffer = CreateShadowVolumeIndexBuffer(Indices);
	RHIDrawIndexedPrimitive(IndexBuffer, PT_TriangleList, 0, 0, VertexCount, 0, Indices.Num() / 3);
}

void FStencilShadowVolumeDrawer::DrawVolume(const FLocalShadowVertexFactory& VertexFactory, FIndexBufferRHIParamRef IndexBuffer,
	const FMatrix& LocalToWorld, UINT VertexIndexSpan, UINT NumTriangles)
{
	PrepareVolume(LocalToWorld);
	TShaderMapRef<FShadowVolumeVertexShader> VertexShader(GetGlobalShaderMap());
	DWORD StreamStrides[MaxVertexElementCount];
	VertexFactory.GetStreamStrides(StreamStrides);
	RHISetBoundShaderState(RHICreateBoundShaderState(VertexFactory.GetDeclaration(),
		StreamStrides, VertexShader->GetVertexShader(), NULL, EGST_None));
	VertexShader->SetParameters(Light.GetPosition(), VertexFactory.GetBaseExtrusion(), LocalToWorld);
	VertexFactory.Set();
	RHIDrawIndexedPrimitive(IndexBuffer, PT_TriangleList, 0, 0, VertexIndexSpan, 0, NumTriangles);
}

FIndexBufferRHIRef CreateShadowVolumeIndexBuffer(const TArray<WORD>& Indices)
{
	const UINT IndexBytes = Indices.Num() * sizeof(WORD);
	const FIndexBufferRHIRef IndexBuffer = RHICreateIndexBuffer(sizeof(WORD), IndexBytes, NULL, RUF_Static);
	void* Dest = RHILockIndexBuffer(IndexBuffer, 0, IndexBytes);
	appMemcpy(Dest, Indices.GetTypedData(), IndexBytes);
	RHIUnlockIndexBuffer(IndexBuffer);
	return IndexBuffer;
}
#if UE3_RETAIL_TD
static UBOOL IsShadowVolumeView(const FVisibleLightViewInfo& LightView, BYTE ShadowMode, UINT DPGIndex)
{
	return LightView.DPGInfo[DPGIndex].bHasVisibleLitPrimitives ||
		(LightView.bInViewFrustum && (ShadowMode == LightShadow_Modulate || ShadowMode == LightShadow_ModulateBetter));
}

UBOOL FSceneRenderer::CheckForShadowVolumes(const FLightSceneInfo& Light, UINT DPGIndex) const
{
	if (ShouldUseShadowVolumes() && Light.NumShadowVolumeInteractions > 0)
	{
		for (INT ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex)
		{
			if (IsShadowVolumeView(Views(ViewIndex).VisibleLightInfos(Light.Id), Light.LightShadowMode, DPGIndex))
			{
				return TRUE;
			}
		}
	}
	return FALSE;
}

UBOOL FSceneRenderer::RenderShadowVolumes(const FLightSceneInfo& Light, UINT DPGIndex)
{
	if (!ShouldUseShadowVolumes())
	{
		return FALSE;
	}

	const UBOOL bRadialLight = Light.LightType == LightType_Point || Light.LightType == LightType_Spot;
	const FLOAT LightRadius = bRadialLight ? Light.GetRadius() : 0.0f;
	const UBOOL bLightRadiusEligible = LightRadius == 0.0f || LightRadius > GEngine->ShadowVolumeLightRadiusThreshold;

	FStencilShadowVolumeDrawer Drawer(Light);
	for (INT ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex)
	{
		const FViewInfo& View = Views(ViewIndex);
		if (!IsShadowVolumeView(View.VisibleLightInfos(Light.Id), Light.LightShadowMode, DPGIndex))
		{
			continue;
		}

		const FLOAT ProjectionScale = Max(0.5f * View.ProjectionMatrix.M[0][0], 0.5f * View.ProjectionMatrix.M[1][1]);
		Drawer.BeginView(View);
		for (const FLightPrimitiveInteraction* Interaction = Light.DynamicPrimitiveList; Interaction; Interaction = Interaction->GetNextPrimitive())
		{
			if (!Interaction->CastsShadowVolume() || Interaction->CastsProjectedShadow())
			{
				continue;
			}

			const FPrimitiveSceneInfo& Primitive = *Interaction->GetPrimitiveSceneInfo();
			const FPrimitiveViewRelevance Relevance = Primitive.Proxy->GetViewRelevance(&View);
			if (!(Relevance.bStaticRelevance || Relevance.bDynamicRelevance) || !Relevance.GetDPG(DPGIndex))
			{
				continue;
			}

			const FLOAT ClipW = Max(Abs(View.WorldToScreen(Primitive.Bounds.Origin).W), 1.0f);
			const FLOAT ScreenRadius = Primitive.Bounds.SphereRadius / ClipW * ProjectionScale;
			if (bLightRadiusEligible && ScreenRadius > GEngine->ShadowVolumePrimitiveScreenSpacePercentageThreshold)
			{
				Primitive.Proxy->DrawShadowVolume(Drawer, View, Light, DPGIndex);
			}
			else if (GIsEditor)
			{
				Primitive.Proxy->DiscardShadowVolume(Light);
			}
		}
		RHISetScissorRect(FALSE, 0, 0, 0, 0);
	}
	return Drawer.HasDrawn();
}

class FModShadowVolumeVertexShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(FModShadowVolumeVertexShader, Global);
public:
	FModShadowVolumeVertexShader() {}
	FModShadowVolumeVertexShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer)
	{}

	static UBOOL ShouldCache(EShaderPlatform Platform) { return TRUE; }
};

IMPLEMENT_RETAIL_SHADOW_VOLUME_SHADER(, FModShadowVolumeVertexShader, "ModShadowVolumeVertexShader", SF_Vertex);

template<ELightComponentType LightType>
class TModShadowVolumePixelShader : public FGlobalShader
{
	DECLARE_SHADER_TYPE(TModShadowVolumePixelShader, Global);
public:
	TModShadowVolumePixelShader() {}
	TModShadowVolumePixelShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FGlobalShader(Initializer)
	{
		const FShaderParameterMap& ParameterMap = Initializer.ParameterMap;
		SceneTextures.BindRetail(ParameterMap);
		ShadowModulateColor.Bind(ParameterMap, TEXT("ShadowModulateColor"));
		ScreenToWorld.Bind(ParameterMap, TEXT("ScreenToWorld"), TRUE);
		if (LightType != LightType_Directional)
		{
			LightPosition.Bind(ParameterMap, TEXT("LightPosition"));
			FalloffExponent.Bind(ParameterMap, TEXT("FalloffExponent"));
		}
		if (LightType == LightType_Spot)
		{
			SpotDirection.Bind(ParameterMap, TEXT("SpotDirection"), TRUE);
			SpotAngles.Bind(ParameterMap, TEXT("SpotAngles"), TRUE);
		}
	}

	static UBOOL ShouldCache(EShaderPlatform Platform) { return TRUE; }

	static void ModifyCompilationEnvironment(EShaderPlatform Platform, FShaderCompilerEnvironment& OutEnvironment)
	{
		const TCHAR* LightTypeDefine = LightType == LightType_Directional ? TEXT("MODSHADOW_LIGHTTYPE_DIRECTIONAL")
			: (LightType == LightType_Point ? TEXT("MODSHADOW_LIGHTTYPE_POINT") : TEXT("MODSHADOW_LIGHTTYPE_SPOT"));
		OutEnvironment.Definitions.Set(LightTypeDefine, TEXT("1"));
	}

	virtual UBOOL Serialize(FArchive& Ar)
	{
		const UBOOL bOutdated = FGlobalShader::Serialize(Ar);
		SceneTextures.SerializeRetail(Ar) << ShadowModulateColor << ScreenToWorld;
		if (LightType != LightType_Directional)
		{
			Ar << LightPosition << FalloffExponent;
		}
		if (LightType == LightType_Spot)
		{
			Ar << SpotDirection << SpotAngles;
		}
		return bOutdated;
	}

	void SetParameters(const FSceneView& View, const FLightSceneInfo& Light)
	{
		SceneTextures.SetRetail(&View, this);
		const FPixelShaderRHIParamRef PixelShader = GetPixelShader();
		SetPixelShaderValue(PixelShader, ShadowModulateColor, Light.ModShadowColor);
		const FMatrix ScreenToWorldMatrix(
			FPlane(1, 0, 0, 0),
			FPlane(0, 1, 0, 0),
			FPlane(0, 0, 1.0f - Z_PRECISION, 1),
			FPlane(0, 0, -View.NearClippingDistance * (1.0f - Z_PRECISION), 0));
		SetPixelShaderValue(PixelShader, ScreenToWorld, ScreenToWorldMatrix * View.InvViewProjectionMatrix);

		if constexpr (LightType != LightType_Directional)
		{
			const FPointLightSceneInfoBase& Point = *Light.GetPointLightInfo();
			SetPixelShaderValue(PixelShader, LightPosition, FVector4(FVector(Point.GetPosition()), 1.0f / Point.Radius));
			SetPixelShaderValue(PixelShader, FalloffExponent, Point.ShadowFalloffExponent);
		}
		if constexpr (LightType == LightType_Spot)
		{
			FVector4 PositionAndInvRadius, ColorAndFalloffExponent;
			FVector Direction;
			FVector2D Angles;
			Light.GetParameters(PositionAndInvRadius, ColorAndFalloffExponent, Direction, Angles);
			SetPixelShaderValue(PixelShader, SpotDirection, Light.GetDirection());
			SetPixelShaderValue(PixelShader, SpotAngles, Angles);
		}
	}

private:
	FSceneTextureShaderParameters SceneTextures;
	FShaderParameter ShadowModulateColor;
	FShaderParameter ScreenToWorld;
	FShaderParameter LightPosition;
	FShaderParameter FalloffExponent;
	FShaderParameter SpotDirection;
	FShaderParameter SpotAngles;
};

typedef TModShadowVolumePixelShader<LightType_Directional> TModShadowVolumePixelShaderFDirectionalLightPolicy;
typedef TModShadowVolumePixelShader<LightType_Point> TModShadowVolumePixelShaderFPointLightPolicy;
typedef TModShadowVolumePixelShader<LightType_Spot> TModShadowVolumePixelShaderFSpotLightPolicy;

IMPLEMENT_RETAIL_SHADOW_VOLUME_SHADER(template<>, TModShadowVolumePixelShaderFDirectionalLightPolicy, "ModShadowVolumePixelShader", SF_Pixel);
IMPLEMENT_RETAIL_SHADOW_VOLUME_SHADER(template<>, TModShadowVolumePixelShaderFPointLightPolicy, "ModShadowVolumePixelShader", SF_Pixel);
IMPLEMENT_RETAIL_SHADOW_VOLUME_SHADER(template<>, TModShadowVolumePixelShaderFSpotLightPolicy, "ModShadowVolumePixelShader", SF_Pixel);

#undef IMPLEMENT_RETAIL_SHADOW_VOLUME_SHADER

template<ELightComponentType LightType>
static void DrawModulatedShadowVolumeQuad(const FViewInfo& View, const FLightSceneInfo& Light)
{
	static FGlobalBoundShaderState BoundShaderState;
	TShaderMapRef<FModShadowVolumeVertexShader> VertexShader(GetGlobalShaderMap());
	TShaderMapRef<TModShadowVolumePixelShader<LightType> > PixelShader(GetGlobalShaderMap());
	PixelShader->SetParameters(View, Light);
	SetGlobalBoundShaderState(BoundShaderState, GFilterVertexDeclaration.VertexDeclarationRHI,
		*VertexShader, *PixelShader, sizeof(FFilterVertex));
	DrawDenormalizedQuad(0, 0, View.RenderTargetSizeX, View.RenderTargetSizeY,
		View.RenderTargetX, View.RenderTargetY, View.RenderTargetSizeX, View.RenderTargetSizeY,
		View.RenderTargetSizeX, View.RenderTargetSizeY, GSceneRenderTargets.GetBufferSizeX(), GSceneRenderTargets.GetBufferSizeY());
}

UBOOL FSceneRenderer::RenderModulatedShadowVolumes(const FLightSceneInfo& Light)
{
	for (INT ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex)
	{
		const FViewInfo& View = Views(ViewIndex);
		RHISetViewport(View.RenderTargetX, View.RenderTargetY, 0.0f,
			View.RenderTargetX + View.RenderTargetSizeX, View.RenderTargetY + View.RenderTargetSizeY, 1.0f);
		RHISetViewParametersWithOverrides(View, FMatrix::Identity, View.DiffuseOverrideParameter, View.SpecularOverrideParameter);
		Light.SetScissorRect(&View);
		RHISetStencilState(TStaticStencilState<TRUE, CF_NotEqual>::GetRHI());
		RHISetRasterizerState(TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
		RHISetBlendState(TStaticBlendState<BO_Add, BF_DestColor, BF_Zero, BO_Add, BF_Zero, BF_One>::GetRHI());
		RHISetDepthState(TStaticDepthState<FALSE, CF_Always>::GetRHI());

		switch (Light.LightType)
		{
		case LightType_Point:
			DrawModulatedShadowVolumeQuad<LightType_Point>(View, Light);
			break;
		case LightType_Spot:
			DrawModulatedShadowVolumeQuad<LightType_Spot>(View, Light);
			break;
		case LightType_Directional:
			DrawModulatedShadowVolumeQuad<LightType_Directional>(View, Light);
			break;
		default:
			appErrorf(TEXT("Light type %d has no modulated shadow volume shader"), Light.LightType);
		}
		RHISetScissorRect(FALSE, 0, 0, 0, 0);
		RHISetStencilState(TStaticStencilState<>::GetRHI());
	}

	return Views.Num() > 0;
}
#endif
#endif
