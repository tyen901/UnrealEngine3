/*=============================================================================
	ShadowVolumeRendering.cpp: Stencil shadow volume drawing.
=============================================================================*/

#include "EnginePrivate.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
#include "GlobalShader.h"
#include "ScenePrivate.h"
#include "ShadowVolumeRendering.h"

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
IMPLEMENT_SHADER_TYPE(,FShadowVolumeVertexShader,TEXT("ShadowVolumeVertexShader"),TEXT("Main"),SF_Vertex,ShadowVolumeShaderPackageVersion,0);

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

FStencilShadowVolumeDrawer::FStencilShadowVolumeDrawer(const FSceneView& InView, const FLightSceneInfo& InLight)
	: View(InView)
	, Light(InLight)
	, bDrawn(FALSE)
{
}

FStencilShadowVolumeDrawer::~FStencilShadowVolumeDrawer()
{
	if (bDrawn)
	{
		RHISetColorWriteEnable(TRUE);
		RHISetStencilState(TStaticStencilState<>::GetRHI());
		RHISetScissorRect(FALSE, 0, 0, 0, 0);
	}
}

void FStencilShadowVolumeDrawer::DrawVolume(const FVertexBuffer& Vertices, const TArray<WORD>& Indices,
	const FMatrix& LocalToWorld, UINT VertexCount, FLOAT BaseExtrusion)
{
	if (!bDrawn)
	{
		RHISetViewport(View.RenderTargetX, View.RenderTargetY, 0.f,
			View.RenderTargetX + View.RenderTargetSizeX, View.RenderTargetY + View.RenderTargetSizeY, 1.f);
		RHISetViewParametersWithOverrides(View, View.ViewProjectionMatrix,
			View.DiffuseOverrideParameter, View.SpecularOverrideParameter);
		Light.SetScissorRect(&View);
		RHISetColorWriteEnable(FALSE);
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

	TShaderMapRef<FShadowVolumeVertexShader> VertexShader(GetGlobalShaderMap());
	SetGlobalBoundShaderState(GShadowVolumeBoundShaderState,
		GShadowVolumeVertexDeclaration.VertexDeclarationRHI, *VertexShader, NULL, sizeof(FVector4));
	VertexShader->SetParameters(Light.GetPosition(), BaseExtrusion, LocalToWorld);

	const UINT IndexBytes = Indices.Num() * sizeof(WORD);
	const FIndexBufferRHIRef IndexBuffer = RHICreateIndexBuffer(sizeof(WORD), IndexBytes, NULL, RUF_Static);
	void* Dest = RHILockIndexBuffer(IndexBuffer, 0, IndexBytes);
	appMemcpy(Dest, Indices.GetTypedData(), IndexBytes);
	RHIUnlockIndexBuffer(IndexBuffer);
	RHISetStreamSource(0, Vertices.VertexBufferRHI, sizeof(FVector4), 0, FALSE, 0, 1);
	RHIDrawIndexedPrimitive(IndexBuffer, PT_TriangleList, 0, 0, VertexCount, 0, Indices.Num() / 3);
}
#endif
