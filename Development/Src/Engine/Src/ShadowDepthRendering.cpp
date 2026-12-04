#include "EnginePrivate.h"
#include "ScenePrivate.h"
#include "DynamicPrimitiveDrawing.inl"

#if UE3_RETAIL_TD

static_assert(offsetof(UEngine, DepthBias) == 0x350);

namespace
{
constexpr INT ShadowDepthMinPackageVersion = 529;
constexpr INT ShadowDepthMinLicenseeVersion = 40;
constexpr FLOAT ShadowDepthBiasReferenceResolution = 512.0f;
constexpr FLOAT BranchingPCFDepthBias = 0.001f;

UBOOL NeedsMaterialShadowDepthShader(const FMaterial& Material)
{
	return Material.IsMasked() || (Material.IsTwoSided() && !IsTranslucentBlendMode(Material.GetBlendMode()));
}

UBOOL ShouldCacheShadowDepthShader(const FMaterial& Material)
{
	return Material.IsSpecialEngineMaterial() || NeedsMaterialShadowDepthShader(Material);
}

const FMaterialRenderProxy* GetShadowDepthMaterial(const FMaterialRenderProxy* Material)
{
	return NeedsMaterialShadowDepthShader(*Material->GetMaterial()) ? Material : GEngine->DefaultMaterial->GetRenderProxy(FALSE);
}
}

class FShadowDepthVertexShader : public FMeshMaterialVertexShader
{
	DECLARE_SHADER_TYPE(FShadowDepthVertexShader, MeshMaterial);

public:
	FShadowDepthVertexShader() {}

	FShadowDepthVertexShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FMeshMaterialVertexShader(Initializer)
	{
		ShadowMatrix.Bind(Initializer.ParameterMap, TEXT("ShadowMatrix"), TRUE);
		ProjectionMatrix.Bind(Initializer.ParameterMap, TEXT("ProjectionMatrix"), TRUE);
	}

	static UBOOL ShouldCache(EShaderPlatform Platform, const FMaterial* Material, const FVertexFactoryType* VertexFactoryType)
	{
		return ShouldCacheShadowDepthShader(*Material);
	}

	UBOOL Serialize(FArchive& Ar) override
	{
		UBOOL bOutdated = FShader::Serialize(Ar);
		bOutdated |= Ar << VertexFactoryParameters;
		Ar << ShadowMatrix << ProjectionMatrix;
		return bOutdated;
	}

	void SetParameters(const FVertexFactory* Factory, const FSceneView& View, const FProjectedShadowInfo& Shadow)
	{
		VertexFactoryParameters.Set(this, Factory, View);
		SetVertexShaderValue(GetVertexShader(), ShadowMatrix, Shadow.SubjectAndReceiverMatrix);
		SetVertexShaderValue(GetVertexShader(), ProjectionMatrix, Shadow.DepthMatrix);
	}

	void SetMesh(const FSceneView& View, const FMeshBatch& Mesh, INT ElementIndex)
	{
		VertexFactoryParameters.SetMesh(this, Mesh, ElementIndex, View);
	}

private:
	FShaderParameter ShadowMatrix;
	FShaderParameter ProjectionMatrix;
};

class FShadowDepthPixelShader : public FShader
{
	DECLARE_SHADER_TYPE(FShadowDepthPixelShader, MeshMaterial);

public:
	FShadowDepthPixelShader() {}

	FShadowDepthPixelShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FShader(Initializer)
	{
		MaterialParameters.BindRetail(Initializer.ParameterMap);
		InvMaxSubjectDepth.Bind(Initializer.ParameterMap, TEXT("InvMaxSubjectDepth"), TRUE);
		DepthBias.Bind(Initializer.ParameterMap, TEXT("DepthBias"), TRUE);
	}

	static UBOOL ShouldCache(EShaderPlatform Platform, const FMaterial* Material, const FVertexFactoryType* VertexFactoryType)
	{
		return ShouldCacheShadowDepthShader(*Material);
	}

	UBOOL Serialize(FArchive& Ar) override
	{
		const UBOOL bOutdated = FShader::Serialize(Ar);
		Ar << MaterialParameters << InvMaxSubjectDepth << DepthBias;
		return bOutdated;
	}

	void SetParameters(const FMaterialRenderProxy* Material, const FSceneView& View, const FProjectedShadowInfo& Shadow)
	{
		const FMaterialRenderContext Context(Material, *Material->GetMaterial(), View.Family->CurrentWorldTime, View.Family->CurrentRealTime, &View);
		MaterialParameters.Set(this, Context);

		FLOAT Bias = GEngine->DepthBias * ShadowDepthBiasReferenceResolution / Shadow.ResolutionX;
		if (ShouldUseBranchingPCF(Shadow.LightSceneInfo->ShadowProjectionTechnique))
		{
			Bias += BranchingPCFDepthBias;
		}
		SetPixelShaderValue(GetPixelShader(), InvMaxSubjectDepth, 1.0f / Shadow.MaxSubjectDepth);
		SetPixelShaderValue(GetPixelShader(), DepthBias, Bias);
	}

	void SetMesh(const FSceneView& View, const FPrimitiveSceneInfo* Primitive, const FMeshBatch& Mesh, INT ElementIndex)
	{
		MaterialParameters.SetMesh(this, Primitive, Mesh, ElementIndex, View, FALSE);
	}

private:
	FMaterialPixelShaderParameters MaterialParameters;
	FShaderParameter InvMaxSubjectDepth;
	FShaderParameter DepthBias;
};

#define IMPLEMENT_RETAIL_SHADOW_DEPTH_SHADER(ShaderClass, Source, Frequency) \
	ShaderClass::ShaderMetaType ShaderClass::StaticType( \
		TEXT(#ShaderClass), TEXT(Source), TEXT("Main"), Frequency, ShadowDepthMinPackageVersion, ShadowDepthMinLicenseeVersion, \
		ShaderClass::ConstructSerializedInstance, ShaderClass::ConstructCompiledInstance, \
		ShaderClass::ModifyCompilationEnvironment, ShaderClass::ShouldCache);

IMPLEMENT_RETAIL_SHADOW_DEPTH_SHADER(FShadowDepthVertexShader, "ShadowDepthVertexShader", SF_Vertex);
IMPLEMENT_RETAIL_SHADOW_DEPTH_SHADER(FShadowDepthPixelShader, "ShadowDepthPixelShader", SF_Pixel);

#undef IMPLEMENT_RETAIL_SHADOW_DEPTH_SHADER

namespace
{
UBOOL IsShadowPassMaterial(const FMaterial* Material)
{
	return Material && !IsTranslucentBlendMode(Material->GetBlendMode()) && Material->GetLightingModel() != MLM_Unlit;
}
}

class FModShadowMeshVertexShader : public FMeshMaterialVertexShader
{
	DECLARE_SHADER_TYPE(FModShadowMeshVertexShader, MeshMaterial);

public:
	FModShadowMeshVertexShader() {}
	FModShadowMeshVertexShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FMeshMaterialVertexShader(Initializer)
	{
		LightPosition.Bind(Initializer.ParameterMap, TEXT("LightPosition"));
	}

	static UBOOL ShouldCache(EShaderPlatform Platform, const FMaterial* Material, const FVertexFactoryType* FactoryType)
	{
		return IsShadowPassMaterial(Material);
	}

	UBOOL Serialize(FArchive& Ar) override
	{
		UBOOL bOutdated = FShader::Serialize(Ar);
		bOutdated |= Ar << VertexFactoryParameters;
		Ar << LightPosition;
		return bOutdated;
	}

	void SetParameters(const FVertexFactory* Factory, const FSceneView& View)
	{
		VertexFactoryParameters.Set(this, Factory, View);
	}

	void SetMesh(const FSceneView& View, const FMeshBatch& Mesh, INT ElementIndex, const FLightSceneInfo& Light)
	{
		FVector Position(Light.GetPosition());
		if (Light.LightType == LightType_Directional)
		{
			// The shader takes a position for both local and directional lights.
			Position = Mesh.Elements(ElementIndex).LocalToWorld.GetOrigin() - 10000.0f * Light.GetDirection().SafeNormal();
		}
		SetVertexShaderValue(GetVertexShader(), LightPosition, FVector4(Position, 1.0f));
		VertexFactoryParameters.SetMesh(this, Mesh, ElementIndex, View);
	}

private:
	FShaderParameter LightPosition;
};

class FModShadowMeshPixelShader : public FShader
{
	DECLARE_SHADER_TYPE(FModShadowMeshPixelShader, MeshMaterial);

public:
	FModShadowMeshPixelShader() {}
	FModShadowMeshPixelShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
		: FShader(Initializer)
	{
		MaterialParameters.BindRetail(Initializer.ParameterMap);
	}

	static UBOOL ShouldCache(EShaderPlatform Platform, const FMaterial* Material, const FVertexFactoryType* FactoryType)
	{
		return IsShadowPassMaterial(Material);
	}

	UBOOL Serialize(FArchive& Ar) override
	{
		const UBOOL bOutdated = FShader::Serialize(Ar);
		Ar << MaterialParameters;
		return bOutdated;
	}

	void SetParameters(const FMaterialRenderProxy* Material, const FSceneView& View)
	{
		const FMaterialRenderContext Context(Material, *Material->GetMaterial(), View.Family->CurrentWorldTime, View.Family->CurrentRealTime, &View);
		MaterialParameters.Set(this, Context);
	}

	void SetMesh(const FSceneView& View, const FPrimitiveSceneInfo* Primitive, const FMeshBatch& Mesh, INT ElementIndex)
	{
		MaterialParameters.SetMesh(this, Primitive, Mesh, ElementIndex, View, FALSE);
	}

private:
	FMaterialPixelShaderParameters MaterialParameters;
};

#define IMPLEMENT_RETAIL_MOD_SHADOW_MESH_SHADER(ShaderClass, Source, Frequency) \
	ShaderClass::ShaderMetaType ShaderClass::StaticType( \
		TEXT(#ShaderClass), TEXT(Source), TEXT("Main"), Frequency, 529, 40, \
		ShaderClass::ConstructSerializedInstance, ShaderClass::ConstructCompiledInstance, \
		ShaderClass::ModifyCompilationEnvironment, ShaderClass::ShouldCache);

IMPLEMENT_RETAIL_MOD_SHADOW_MESH_SHADER(FModShadowMeshVertexShader, "ModShadowMeshAttenuationVS", SF_Vertex);
IMPLEMENT_RETAIL_MOD_SHADOW_MESH_SHADER(FModShadowMeshPixelShader, "ModShadowMeshAttenuationPS", SF_Pixel);

#undef IMPLEMENT_RETAIL_MOD_SHADOW_MESH_SHADER

class FShadowDepthDrawingPolicy : public FMeshDrawingPolicy
{
public:
	FShadowDepthDrawingPolicy(const FVertexFactory* Factory, const FMaterialRenderProxy* Material)
		: FMeshDrawingPolicy(Factory, Material, *Material->GetMaterial())
		, VertexShader(MaterialResource->GetShader<FShadowDepthVertexShader>(Factory->GetType()))
		, PixelShader(MaterialResource->GetShader<FShadowDepthPixelShader>(Factory->GetType()))
	{}

	void DrawShared(const FSceneView& View, const FProjectedShadowInfo& Shadow, DWORD DynamicStride)
	{
		FVertexDeclarationRHIRef VertexDeclaration;
		DWORD StreamStrides[MaxVertexElementCount];
		GetVertexDeclarationInfo(VertexDeclaration, StreamStrides);
		if (DynamicStride)
		{
			StreamStrides[0] = DynamicStride;
		}
		const FBoundShaderStateRHIRef BoundShaderState = RHICreateBoundShaderState(VertexDeclaration, StreamStrides,
			VertexShader->GetVertexShader(), PixelShader->GetPixelShader(), EGST_None);
		FMeshDrawingPolicy::DrawShared(&View);
		RHISetBoundShaderState(BoundShaderState);
		VertexShader->SetParameters(VertexFactory, View, Shadow);
		PixelShader->SetParameters(MaterialRenderProxy, View, Shadow);
	}

	void DrawElements(const FSceneView& View, const FPrimitiveSceneInfo* Primitive, const FMeshBatch& Mesh)
	{
		for (INT Index = 0; Index < Mesh.Elements.Num(); ++Index)
		{
			VertexShader->SetMesh(View, Mesh, Index);
			PixelShader->SetMesh(View, Primitive, Mesh, Index);
			SetMeshRenderState(View, Primitive, Mesh, Index, FALSE, ElementDataType());
			DrawMesh(Mesh, Index);
		}
	}

private:
	FShadowDepthVertexShader* VertexShader;
	FShadowDepthPixelShader* PixelShader;
};

struct FRetailShadowDepthDrawingPolicyFactory
{
	typedef const FProjectedShadowInfo* ContextType;
	enum { bAllowSimpleElements = FALSE };

	static UBOOL IsMaterialIgnored(const FMaterialRenderProxy* Material)
	{
		return !Material || !IsShadowPassMaterial(Material->GetMaterial());
	}

	static UBOOL DrawDynamicMesh(const FSceneView& View, ContextType Shadow, const FMeshBatch& Mesh,
		UBOOL bBackFace, UBOOL bPreFog, const FPrimitiveSceneInfo* Primitive, FHitProxyId HitProxyId)
	{
		if (bBackFace || IsMaterialIgnored(Mesh.MaterialRenderProxy))
		{
			return FALSE;
		}
		FShadowDepthDrawingPolicy Policy(Mesh.VertexFactory, GetShadowDepthMaterial(Mesh.MaterialRenderProxy));
		Policy.DrawShared(View, *Shadow, Mesh.GetDynamicVertexStride());
		Policy.DrawElements(View, Primitive, Mesh);
		return TRUE;
	}
};

void FProjectedShadowInfo::RenderDepth(const FSceneRenderer& SceneRenderer, BYTE DPGIndex) const
{
	const UINT BorderWidth = 2 * SHADOW_BORDER;
	RHISetViewport(X, Y, 0.0f, X + ResolutionX + BorderWidth, Y + ResolutionY + BorderWidth, 1.0f);
	const UBOOL bWriteColorDepth = !(GSupportsDepthTextures || GSceneRenderTargets.IsHardwarePCFSupported() || GSceneRenderTargets.IsFetch4Supported());
	RHIClear(bWriteColorDepth, FLinearColor::White, TRUE, 1.0f, FALSE, 0);
	RHISetViewport(X + SHADOW_BORDER, Y + SHADOW_BORDER, 0.0f,
		X + SHADOW_BORDER + ResolutionX, Y + SHADOW_BORDER + ResolutionY, 1.0f);
	RHISetDepthState(TStaticDepthState<TRUE, CF_LessEqual>::GetRHI());
	RHISetBlendState(TStaticBlendState<>::GetRHI());

	const FViewInfo* FoundView = NULL;
	for (INT Index = 0; Index < SceneRenderer.Views.Num(); ++Index)
	{
		const FViewInfo& View = SceneRenderer.Views(Index);
		if (ParentSceneInfo->Proxy->GetViewRelevance(&View).GetDPG(DPGIndex))
		{
			FoundView = &View;
			break;
		}
	}
	check(FoundView);

	RHISetViewParameters(*FoundView);
	for (INT Index = 0; Index < StaticShadowSubjects.Num(); ++Index)
	{
		const FStaticMesh& Mesh = *StaticShadowSubjects(Index);
		const FLOAT DistanceSquared = FoundView->IsPerspectiveProjection()
			? (Mesh.PrimitiveSceneInfo->Bounds.Origin - FVector(FoundView->ViewOrigin)).SizeSquared() : 0.0f;
		if (DistanceSquared >= Mesh.MinDrawDistanceSquared && DistanceSquared < Mesh.MaxDrawDistanceSquared)
		{
			FShadowDepthDrawingPolicy Policy(Mesh.VertexFactory, GetShadowDepthMaterial(Mesh.MaterialRenderProxy));
			Policy.DrawShared(*FoundView, *this, 0);
			Policy.DrawElements(*FoundView, Mesh.PrimitiveSceneInfo, Mesh);
		}
	}

	TDynamicPrimitiveDrawer<FRetailShadowDepthDrawingPolicyFactory> Drawer(FoundView, DPGIndex, this, TRUE);
	for (INT Index = 0; Index < SubjectPrimitives.Num(); ++Index)
	{
		const FPrimitiveSceneInfo* Primitive = SubjectPrimitives(Index);
		Drawer.SetPrimitive(Primitive);
		Primitive->Proxy->DrawDynamicElements(&Drawer, FoundView, DPGIndex, 0);
	}
}

class FModShadowMeshDrawingPolicy : public FMeshDrawingPolicy
{
public:
	FModShadowMeshDrawingPolicy(const FVertexFactory* Factory, const FMaterialRenderProxy* Material)
		: FMeshDrawingPolicy(Factory, Material, *Material->GetMaterial())
		, VertexShader(MaterialResource->GetShader<FModShadowMeshVertexShader>(Factory->GetType()))
		, PixelShader(MaterialResource->GetShader<FModShadowMeshPixelShader>(Factory->GetType()))
	{}

	void DrawShared(const FSceneView& View, DWORD DynamicStride)
	{
		FVertexDeclarationRHIRef VertexDeclaration;
		DWORD StreamStrides[MaxVertexElementCount];
		GetVertexDeclarationInfo(VertexDeclaration, StreamStrides);
		if (DynamicStride)
		{
			StreamStrides[0] = DynamicStride;
		}
		const FBoundShaderStateRHIRef BoundShaderState = RHICreateBoundShaderState(VertexDeclaration, StreamStrides,
			VertexShader->GetVertexShader(), PixelShader->GetPixelShader(), EGST_None);
		VertexShader->SetParameters(VertexFactory, View);
		PixelShader->SetParameters(MaterialRenderProxy, View);
		FMeshDrawingPolicy::DrawShared(&View);
		RHISetBoundShaderState(BoundShaderState);
	}

	void DrawElements(const FSceneView& View, const FPrimitiveSceneInfo* Primitive, const FMeshBatch& Mesh, const FLightSceneInfo& Light)
	{
		for (INT ElementIndex = 0; ElementIndex < Mesh.Elements.Num(); ++ElementIndex)
		{
			VertexShader->SetMesh(View, Mesh, ElementIndex, Light);
			PixelShader->SetMesh(View, Primitive, Mesh, ElementIndex);
			SetMeshRenderState(View, Primitive, Mesh, ElementIndex, FALSE, ElementDataType());
			DrawMesh(Mesh, ElementIndex);
		}
	}

private:
	FModShadowMeshVertexShader* VertexShader;
	FModShadowMeshPixelShader* PixelShader;
};

struct FRetailModShadowMeshDrawingPolicyFactory
{
	typedef const FLightSceneInfo* ContextType;
	enum { bAllowSimpleElements = FALSE };

	static UBOOL IsMaterialIgnored(const FMaterialRenderProxy* Material)
	{
		return !Material || !IsShadowPassMaterial(Material->GetMaterial());
	}

	static UBOOL DrawDynamicMesh(const FSceneView& View, ContextType Light, const FMeshBatch& Mesh,
		UBOOL bBackFace, UBOOL bPreFog, const FPrimitiveSceneInfo* Primitive, FHitProxyId HitProxyId)
	{
		if (bBackFace || IsMaterialIgnored(Mesh.MaterialRenderProxy))
		{
			return FALSE;
		}

		// The receiver stencil must use the receiver's own tangent normal and emissive.
		FModShadowMeshDrawingPolicy Policy(Mesh.VertexFactory, Mesh.MaterialRenderProxy);
		Policy.DrawShared(View, Mesh.GetDynamicVertexStride());
		Policy.DrawElements(View, Primitive, Mesh, *Light);
		return TRUE;
	}
};

UBOOL FProjectedShadowInfo::DrawModulatedReceiverMask(const FViewInfo& View, BYTE DPGIndex, const PrimitiveArrayType& Primitives) const
{
	UBOOL bDirty = FALSE;
	TDynamicPrimitiveDrawer<FRetailModShadowMeshDrawingPolicyFactory> Drawer(&View, DPGIndex, LightSceneInfo, TRUE);
	for (INT Index = 0; Index < Primitives.Num(); ++Index)
	{
		const FPrimitiveSceneInfo* Primitive = Primitives(Index);
		const FPrimitiveViewRelevance& Relevance = View.PrimitiveViewRelevanceMap(Primitive->Id);
		if (Relevance.bDynamicRelevance)
		{
			Drawer.SetPrimitive(Primitive);
			Primitive->Proxy->DrawDynamicElements(&Drawer, &View, DPGIndex, 0);
		}
		if (Relevance.bStaticRelevance)
		{
			for (INT MeshIndex = 0; MeshIndex < Primitive->StaticMeshes.Num(); ++MeshIndex)
			{
				bDirty |= FRetailModShadowMeshDrawingPolicyFactory::DrawDynamicMesh(
					View, LightSceneInfo, Primitive->StaticMeshes(MeshIndex), FALSE, TRUE, Primitive, FHitProxyId());
			}
		}
	}
	return bDirty || Drawer.IsDirty();
}

#endif
