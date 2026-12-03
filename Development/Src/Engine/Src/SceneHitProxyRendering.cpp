/*=============================================================================
	SceneHitProxyRendering.cpp: Scene hit proxy rendering.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ScenePrivate.h"

#if UE3_RETAIL_TD
namespace
{
constexpr INT RetailHitProxyShaderMinLicenseeVersion = 40;

UBOOL RetainsHitProxyMaterial(const FMaterial& Material)
{
	return (Material.IsMasked() || Material.IsTwoSided()) && !IsTranslucentBlendMode(Material.GetBlendMode());
}

UBOOL ShouldCacheHitProxyShader(EShaderPlatform Platform,const FMaterial& Material)
{
	return (Platform == SP_PCD3D_SM2 || Platform == SP_PCD3D_SM3 || Platform == SP_PCD3D_SM4)
		&& (Material.IsSpecialEngineMaterial() || Material.IsMasked() || RetainsHitProxyMaterial(Material));
}
}
#endif

/**
 * Vertex shader for the hit-proxy pass.
 */
class FHitProxyVertexShader : public FMeshMaterialVertexShader
{
	DECLARE_SHADER_TYPE(FHitProxyVertexShader,MeshMaterial);

public:

	void SetParameters(const FMaterialRenderProxy* MaterialRenderProxy,const FVertexFactory* VertexFactory,const FSceneView& View)
	{
		VertexFactoryParameters.Set(this,VertexFactory,View);
#if !UE3_RETAIL_TD
		FMaterialRenderContext MaterialRenderContext(MaterialRenderProxy, *MaterialRenderProxy->GetMaterial(), View.Family->CurrentWorldTime, View.Family->CurrentRealTime, &View);
		MaterialParameters.Set(this,MaterialRenderContext);
#endif
	}
	void SetMesh(const FPrimitiveSceneInfo* PrimitiveSceneInfo,const FMeshBatch& Mesh, INT BatchElementIndex,const FSceneView& View)
	{
		VertexFactoryParameters.SetMesh(this,Mesh,BatchElementIndex,View);
#if !UE3_RETAIL_TD
		MaterialParameters.SetMesh(this,PrimitiveSceneInfo,Mesh,BatchElementIndex,View);
#endif
	}
	virtual UBOOL Serialize(FArchive& Ar)
	{
		UBOOL bShaderHasOutdatedParameters = FShader::Serialize(Ar);
		bShaderHasOutdatedParameters |= Ar << VertexFactoryParameters;
#if !UE3_RETAIL_TD
		Ar << MaterialParameters;
#endif
		return bShaderHasOutdatedParameters;
	}
#if !UE3_RETAIL_TD
	virtual UBOOL IsUniformExpressionSetValid(const FUniformExpressionSet& UniformExpressionSet) const
	{
		return MaterialParameters.IsUniformExpressionSetValid(UniformExpressionSet);
	}
#endif

	static UBOOL ShouldCache(EShaderPlatform Platform,const FMaterial* Material,const FVertexFactoryType* VertexFactoryType)
	{
#if UE3_RETAIL_TD
		return ShouldCacheHitProxyShader(Platform, *Material);
#else
		// Only compile the hit proxy vertex shader on PC
		return IsPCPlatform(Platform) &&
			// and only compile for the default material or materials that are masked.
			(Material->IsSpecialEngineMaterial() || Material->IsMasked() || Material->MaterialModifiesMeshPosition());
#endif
	}

protected:

	FHitProxyVertexShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer) :
		FMeshMaterialVertexShader(Initializer)
	{
#if !UE3_RETAIL_TD
		MaterialParameters.Bind(Initializer.ParameterMap);
#endif
	}
	FHitProxyVertexShader() {}

#if !UE3_RETAIL_TD
private:
	FMaterialVertexShaderParameters MaterialParameters;
#endif
};

#if UE3_RETAIL_TD
FMeshMaterialShaderType FHitProxyVertexShader::StaticType(
	TEXT("FHitProxyVertexShader"), TEXT("HitProxyVertexShader"), TEXT("Main"), SF_Vertex,
	VER_DIFFUSEPOWER_DEFAULT, RetailHitProxyShaderMinLicenseeVersion,
	FHitProxyVertexShader::ConstructSerializedInstance, FHitProxyVertexShader::ConstructCompiledInstance,
	FHitProxyVertexShader::ModifyCompilationEnvironment, FHitProxyVertexShader::ShouldCache);
#else
IMPLEMENT_MATERIAL_SHADER_TYPE(,FHitProxyVertexShader,TEXT("HitProxyVertexShader"),TEXT("Main"),SF_Vertex,VER_FIXED_HIT_PROXY_VERTEX_OFFSET,0);
#endif

#if WITH_D3D11_TESSELLATION && !UE3_RETAIL_TD

/**
 * A hull shader for rendering the depth of a mesh.
 */
class FHitProxyHullShader : public FBaseHullShader
{
	DECLARE_SHADER_TYPE(FHitProxyHullShader,MeshMaterial);
protected:

	FHitProxyHullShader() {}

	FHitProxyHullShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer) :
		FBaseHullShader(Initializer)
	{}

	static UBOOL ShouldCache(EShaderPlatform Platform,const FMaterial* Material,const FVertexFactoryType* VertexFactoryType)
	{
		return FBaseHullShader::ShouldCache(Platform, Material, VertexFactoryType)
			&& FHitProxyVertexShader::ShouldCache(Platform,Material,VertexFactoryType);
	}
};

/**
 * A domain shader for rendering the depth of a mesh.
 */
class FHitProxyDomainShader : public FBaseDomainShader
{
	DECLARE_SHADER_TYPE(FHitProxyDomainShader,MeshMaterial);

protected:

	FHitProxyDomainShader() {}

	FHitProxyDomainShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer) :
		FBaseDomainShader(Initializer)
	{}

	static UBOOL ShouldCache(EShaderPlatform Platform,const FMaterial* Material,const FVertexFactoryType* VertexFactoryType)
	{
		return FBaseDomainShader::ShouldCache(Platform, Material, VertexFactoryType)
			&& FHitProxyVertexShader::ShouldCache(Platform,Material,VertexFactoryType);
	}
};

IMPLEMENT_MATERIAL_SHADER_TYPE(,FHitProxyHullShader,TEXT("HitProxyVertexShader"),TEXT("MainHull"),SF_Hull,0,0); 
IMPLEMENT_MATERIAL_SHADER_TYPE(,FHitProxyDomainShader,TEXT("HitProxyVertexShader"),TEXT("MainDomain"),SF_Domain,0,0);

#endif

/**
 * Pixel shader that writes the hit-proxy ID.
 */
class FHitProxyPixelShader : public FShader
{
	DECLARE_SHADER_TYPE(FHitProxyPixelShader,MeshMaterial);
public:

	static UBOOL ShouldCache(EShaderPlatform Platform,const FMaterial* Material,const FVertexFactoryType* VertexFactoryType)
	{
#if UE3_RETAIL_TD
		return ShouldCacheHitProxyShader(Platform, *Material);
#else
		// Only compile the hit proxy vertex shader on PC
		return IsPCPlatform(Platform) 
			// and only compile for default materials or materials that are masked.
			&& (Material->IsSpecialEngineMaterial() || Material->IsMasked() || Material->MaterialModifiesMeshPosition());
#endif
	}

	FHitProxyPixelShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer):
		FShader(Initializer)
	{
		MaterialParameters.Bind(Initializer.ParameterMap);
		HitProxyIdParameter.Bind(Initializer.ParameterMap,TEXT("HitProxyId"));
	}

	FHitProxyPixelShader() {}

	void SetParameters(const FMaterialRenderProxy* MaterialRenderProxy,const FSceneView& View)
	{
		FMaterialRenderContext MaterialRenderContext(MaterialRenderProxy, *MaterialRenderProxy->GetMaterial(), View.Family->CurrentWorldTime, View.Family->CurrentRealTime, &View);
		MaterialParameters.Set(this,MaterialRenderContext);
	}

	void SetMesh(const FPrimitiveSceneInfo* PrimitiveSceneInfo,const FMeshBatch& Mesh, INT BatchElementIndex,const FSceneView& View,UBOOL bBackFace)
	{
		MaterialParameters.SetMesh(this,PrimitiveSceneInfo,Mesh,BatchElementIndex,View,bBackFace);
	}

	void SetHitProxyId(FHitProxyId HitProxyId)
	{
		SetPixelShaderValue(GetPixelShader(),HitProxyIdParameter,HitProxyId.GetColor().ReinterpretAsLinear());
	}

	virtual UBOOL Serialize(FArchive& Ar)
	{
		UBOOL bShaderHasOutdatedParameters = FShader::Serialize(Ar);
		Ar << MaterialParameters;
		Ar << HitProxyIdParameter;
		return bShaderHasOutdatedParameters;
	}

	virtual UBOOL IsUniformExpressionSetValid(const FUniformExpressionSet& UniformExpressionSet) const
	{
		return MaterialParameters.IsUniformExpressionSetValid(UniformExpressionSet);
	}

private:
	FMaterialPixelShaderParameters MaterialParameters;
	FShaderParameter HitProxyIdParameter;
};

#if UE3_RETAIL_TD
FMeshMaterialShaderType FHitProxyPixelShader::StaticType(
	TEXT("FHitProxyPixelShader"), TEXT("HitProxyPixelShader"), TEXT("Main"), SF_Pixel,
	VER_DIFFUSEPOWER_DEFAULT, RetailHitProxyShaderMinLicenseeVersion,
	FHitProxyPixelShader::ConstructSerializedInstance, FHitProxyPixelShader::ConstructCompiledInstance,
	FHitProxyPixelShader::ModifyCompilationEnvironment, FHitProxyPixelShader::ShouldCache);
#else
IMPLEMENT_MATERIAL_SHADER_TYPE(,FHitProxyPixelShader,TEXT("HitProxyPixelShader"),TEXT("Main"),SF_Pixel,0,0);
#endif

FHitProxyDrawingPolicy::FHitProxyDrawingPolicy(
	const FVertexFactory* InVertexFactory,
	const FMaterialRenderProxy* InMaterialRenderProxy
	):
	FMeshDrawingPolicy(InVertexFactory,InMaterialRenderProxy,*InMaterialRenderProxy->GetMaterial())
{
#if WITH_D3D11_TESSELLATION && !UE3_RETAIL_TD
	HullShader = NULL;
	DomainShader = NULL;
#endif

	const FMaterial* MaterialResource = InMaterialRenderProxy->GetMaterial();
#if UE3_RETAIL_TD
	VertexShader = MaterialResource->GetShader<FHitProxyVertexShader>(InVertexFactory->GetType());
	PixelShader = MaterialResource->GetShader<FHitProxyPixelShader>(InVertexFactory->GetType());
#else
	if (MaterialResource->IsMasked() || MaterialResource->MaterialModifiesMeshPosition())
	{
#if WITH_D3D11_TESSELLATION && !UE3_RETAIL_TD
		EMaterialTessellationMode MaterialTessellationMode = MaterialResource->GetD3D11TessellationMode();
		if(GRHIShaderPlatform == SP_PCD3D_SM5
			&& InVertexFactory->GetType()->SupportsTessellationShaders() 
			&& MaterialTessellationMode != MTM_NoTessellation)
		{
			HullShader = MaterialResource->GetShader<FHitProxyHullShader>(VertexFactory->GetType());
			DomainShader = MaterialResource->GetShader<FHitProxyDomainShader>(VertexFactory->GetType());
		}
#endif
		VertexShader = MaterialResource->GetShader<FHitProxyVertexShader>(InVertexFactory->GetType());
		PixelShader = MaterialResource->GetShader<FHitProxyPixelShader>(InVertexFactory->GetType());
	}
	else
	{
		// Override with the default material's shaders.  
		// Two-sided materials are still handled since we are only overriding which material the shaders come from.
		const FMaterial* DefaultMaterialResource = GEngine->DefaultMaterial->GetRenderProxy(FALSE)->GetMaterial();
		VertexShader = DefaultMaterialResource->GetShader<FHitProxyVertexShader>(InVertexFactory->GetType());
		PixelShader = DefaultMaterialResource->GetShader<FHitProxyPixelShader>(InVertexFactory->GetType());
	}
#endif
}

void FHitProxyDrawingPolicy::DrawShared(const FSceneView* View,FBoundShaderStateRHIParamRef BoundShaderState) const
{
	// Set the depth-only shader parameters for the material.
	VertexShader->SetParameters(MaterialRenderProxy,VertexFactory,*View);
	PixelShader->SetParameters(MaterialRenderProxy,*View);

#if WITH_D3D11_TESSELLATION && !UE3_RETAIL_TD
	if(HullShader && DomainShader)
	{
		HullShader->SetParameters(MaterialRenderProxy,*View);
		DomainShader->SetParameters(MaterialRenderProxy,*View);
	}
#endif

	// Set the shared mesh resources.
	FMeshDrawingPolicy::DrawShared(View);

	// Set the actual shader & vertex declaration state
	RHISetBoundShaderState( BoundShaderState);
}

/** 
* Create bound shader state using the vertex decl from the mesh draw policy
* as well as the shaders needed to draw the mesh
* @param DynamicStride - optional stride for dynamic vertex data
* @return new bound shader state object
*/
FBoundShaderStateRHIRef FHitProxyDrawingPolicy::CreateBoundShaderState(DWORD DynamicStride)
{
	FVertexDeclarationRHIRef VertexDeclaration;
	DWORD StreamStrides[MaxVertexElementCount];

	FMeshDrawingPolicy::GetVertexDeclarationInfo(VertexDeclaration, StreamStrides);
	if (DynamicStride)
	{
		StreamStrides[0] = DynamicStride;
	}

	FBoundShaderStateRHIRef BoundShaderState;

#if WITH_D3D11_TESSELLATION && !UE3_RETAIL_TD
	BoundShaderState = RHICreateBoundShaderStateD3D11(
		VertexDeclaration, 
		StreamStrides, 
		VertexShader->GetVertexShader(),
		GETSAFERHISHADER_HULL(HullShader), 
		GETSAFERHISHADER_DOMAIN(DomainShader), 
		PixelShader->GetPixelShader(),
		FGeometryShaderRHIRef(),
		EGST_None);
#else
		BoundShaderState = RHICreateBoundShaderState(VertexDeclaration, StreamStrides, VertexShader->GetVertexShader(), PixelShader->GetPixelShader(), EGST_None);
#endif

	return BoundShaderState;
}

void FHitProxyDrawingPolicy::SetMeshRenderState(
	const FSceneView& View,
	const FPrimitiveSceneInfo* PrimitiveSceneInfo,
	const FMeshBatch& Mesh,
	INT BatchElementIndex,
	UBOOL bBackFace,
	const FHitProxyId HitProxyId
	) const
{
	EmitMeshDrawEvents(PrimitiveSceneInfo, Mesh);

	VertexShader->SetMesh(PrimitiveSceneInfo,Mesh,BatchElementIndex,View);

#if WITH_D3D11_TESSELLATION && !UE3_RETAIL_TD
	if(HullShader && DomainShader)
	{
		HullShader->SetMesh(PrimitiveSceneInfo,Mesh,BatchElementIndex,View);
		DomainShader->SetMesh(PrimitiveSceneInfo,Mesh,BatchElementIndex,View);
	}
#endif

	PixelShader->SetMesh(PrimitiveSceneInfo,Mesh,BatchElementIndex,View,bBackFace);

#if UE3_RETAIL_TD
	PixelShader->SetHitProxyId(HitProxyId);
#else
	// Per-instance hitproxies are supplied by the vertex factory
	if( PrimitiveSceneInfo && PrimitiveSceneInfo->bHasPerInstanceHitProxies )
	{
		PixelShader->SetHitProxyId( FColor(0) );
	}
	else
	{
		PixelShader->SetHitProxyId( HitProxyId );	
	}
#endif

	const FRasterizerStateInitializerRHI Initializer = {
		(Mesh.bWireframe || IsWireframe()) ? FM_Wireframe : FM_Solid,
		(IsTwoSided() && !NeedsBackfacePass() || Mesh.bDisableBackfaceCulling) ? CM_None :
		(XOR(XOR(View.bReverseCulling,bBackFace), Mesh.ReverseCulling) ? CM_CCW : CM_CW),
		DepthBias + Mesh.DepthBias,
		Mesh.SlopeScaleDepthBias,
		// Don't allow MSAA when rendering hit proxies, as it will blend multiple hit proxy id's together
		FALSE
	};
	RHISetRasterizerStateImmediate( Initializer);
}

void FHitProxyDrawingPolicyFactory::AddStaticMesh(FScene* Scene,FStaticMesh* StaticMesh,ContextType)
{
	checkSlow( Scene->RequiresHitProxies() );

	// Add the static mesh to the DPG's hit proxy draw list.
	const FMaterialRenderProxy* MaterialRenderProxy = StaticMesh->MaterialRenderProxy;
	const FMaterial* Material = MaterialRenderProxy->GetMaterial();
#if UE3_RETAIL_TD
	if (!RetainsHitProxyMaterial(*Material))
#else
	if ( !Material->IsMasked() && !Material->IsTwoSided() && !Material->MaterialModifiesMeshPosition() )
#endif
	{
		// Default material doesn't handle masked, and doesn't have the correct bIsTwoSided setting.
		MaterialRenderProxy = GEngine->DefaultMaterial->GetRenderProxy(FALSE);
	}
	
	Scene->DPGs[StaticMesh->DepthPriorityGroup].HitProxyDrawList.AddMesh(
		StaticMesh,
		StaticMesh->HitProxyId,
		FHitProxyDrawingPolicy(StaticMesh->VertexFactory,MaterialRenderProxy)
		);

#if !CONSOLE && !UE3_RETAIL_TD
	// If the mesh isn't translucent then we'll also add it to the "opaque-only" draw list.  Depending
	// on user preferences in the editor, we may use this draw list to disallow selection of
	// translucent objects in perspective viewports
	if( !IsTranslucentBlendMode( Material->GetBlendMode() ) )
	{
		Scene->DPGs[StaticMesh->DepthPriorityGroup].HitProxyDrawList_OpaqueOnly.AddMesh(
			StaticMesh,
			StaticMesh->HitProxyId,
			FHitProxyDrawingPolicy(StaticMesh->VertexFactory,MaterialRenderProxy)
			);
	}
#endif

}

UBOOL FHitProxyDrawingPolicyFactory::DrawDynamicMesh(
	const FSceneView& View,
	ContextType DrawingContext,
	const FMeshBatch& Mesh,
	UBOOL bBackFace,
	UBOOL bPreFog,
	const FPrimitiveSceneInfo* PrimitiveSceneInfo,
	FHitProxyId HitProxyId
	)
{
#if !UE3_RETAIL_TD
	if (!PrimitiveSceneInfo || PrimitiveSceneInfo->bSelectable)
#endif
	{
		const FMaterialRenderProxy* MaterialRenderProxy = Mesh.MaterialRenderProxy;
		const FMaterial* Material = MaterialRenderProxy->GetMaterial();
#if !CONSOLE && !UE3_RETAIL_TD
		const HHitProxy* HitProxy = GetHitProxyById( HitProxyId );
		// Only draw translucent primitives to the hit proxy if the user wants those objects to be selectable
		if( View.bAllowTranslucentPrimitivesInHitProxy || !IsTranslucentBlendMode( Material->GetBlendMode() ) || ( HitProxy && HitProxy->AlwaysAllowsTranslucentPrimitives() ) )
#endif
		{
#if UE3_RETAIL_TD
			if (!RetainsHitProxyMaterial(*Material))
#else
			if ( !Material->IsMasked() && !Material->IsTwoSided() && !Material->MaterialModifiesMeshPosition() )
#endif
			{
				// Default material doesn't handle masked, and doesn't have the correct bIsTwoSided setting.
				MaterialRenderProxy = GEngine->DefaultMaterial->GetRenderProxy(FALSE);
			}
			FHitProxyDrawingPolicy DrawingPolicy( Mesh.VertexFactory, MaterialRenderProxy );
			DrawingPolicy.DrawShared(&View,DrawingPolicy.CreateBoundShaderState(Mesh.GetDynamicVertexStride()));
			for( INT BatchElementIndex=0;BatchElementIndex<Mesh.Elements.Num();BatchElementIndex++ )
			{
				DrawingPolicy.SetMeshRenderState(View,PrimitiveSceneInfo,Mesh,BatchElementIndex,bBackFace,HitProxyId);
				DrawingPolicy.DrawMesh(Mesh,BatchElementIndex);
			}
			return TRUE;
		}
	}
#if !UE3_RETAIL_TD
	return FALSE;
#endif
}

void FSceneRenderer::RenderHitProxies()
{
#if !CONSOLE
	// Allocate the maximum scene render target space for the current view family.
	GSceneRenderTargets.Allocate( ViewFamily.RenderTarget->GetSizeX(), ViewFamily.RenderTarget->GetSizeY() );

	// Write to the hit proxy render target.
	GSceneRenderTargets.BeginRenderingHitProxies();

	// Clear color for each view.
	for(INT ViewIndex = 0;ViewIndex < Views.Num();ViewIndex++)
	{
		const FViewInfo& View = Views(ViewIndex);
		RHISetViewport(View.RenderTargetX,View.RenderTargetY,0.0f,View.RenderTargetX + View.RenderTargetSizeX,View.RenderTargetY + View.RenderTargetSizeY,1.0f);
		RHIClear(TRUE,FLinearColor::White,FALSE,1,FALSE,0);
	}

	// Find the visible primitives.
	InitViews();

	// Draw the hit proxy IDs for all visible primitives.
	for(UINT DPGIndex = 0;DPGIndex < SDPG_MAX_SceneRender;DPGIndex++)
	{
		// Depth tests + writes, no alpha blending.
		RHISetDepthState(TStaticDepthState<TRUE,CF_LessEqual>::GetRHI());
		RHISetBlendState(TStaticBlendState<>::GetRHI());

		for(INT ViewIndex = 0;ViewIndex < Views.Num();ViewIndex++)
		{
			const FViewInfo& View = Views(ViewIndex);

			// Set the device viewport for the view.
			RHISetViewport(View.RenderTargetX,View.RenderTargetY,0.0f,View.RenderTargetX + View.RenderTargetSizeX,View.RenderTargetY + View.RenderTargetSizeY,1.0f);
			RHISetViewParameters(View);
			RHISetMobileHeightFogParams(View.HeightFogParams);

			// Clear the depth buffer for each DPG.
			RHIClear(FALSE,FLinearColor::Black,TRUE,1.0f,TRUE,0);

			
#if !CONSOLE && !UE3_RETAIL_TD
			// Adjust the visibility map for this view
			if( !View.bAllowTranslucentPrimitivesInHitProxy )
			{
				// Draw the scene's hit proxy draw lists. (opaque primitives only)
				Scene->DPGs[DPGIndex].HitProxyDrawList_OpaqueOnly.DrawVisible(View,View.StaticMeshVisibilityMap);
			}
			else
#endif	// !CONSOLE
			{
				// Draw the scene's hit proxy draw lists.
				Scene->DPGs[DPGIndex].HitProxyDrawList.DrawVisible(View,View.StaticMeshVisibilityMap);
			}

			// Draw all dynamic primitives using the hit proxy drawing policy.
			DrawDynamicPrimitiveSet<FHitProxyDrawingPolicyFactory>(
				View,
				FHitProxyDrawingPolicyFactory::ContextType(),
				DPGIndex,
				TRUE,
				TRUE
				);

			// Draw the view's batched simple elements(lines, sprites, etc).
			View.BatchedViewElements[DPGIndex].Draw(View.ViewProjectionMatrix,View.SizeX,View.SizeY,TRUE);
		}
	}

	// Finish drawing to the hit proxy render target.
	GSceneRenderTargets.FinishRenderingHitProxies();

	// After scene rendering, disable the depth buffer.
	RHISetDepthState(TStaticDepthState<FALSE,CF_Always>::GetRHI());

	//
	// Copy the hit proxy buffer into the view family's render target.
	//
	
	// Set up a FTexture that is used to draw the hit proxy buffer to the view family's render target.
	FTexture HitProxyRenderTargetTexture;
	HitProxyRenderTargetTexture.TextureRHI = GSceneRenderTargets.GetHitProxyTexture();
	HitProxyRenderTargetTexture.SamplerStateRHI = TStaticSamplerState<>::GetRHI();

	// Generate the vertices and triangles mapping the hit proxy RT pixels into the view family's RT pixels.
	FBatchedElements BatchedElements;
	for(INT ViewIndex = 0;ViewIndex < Views.Num();ViewIndex++)
	{
		const FViewInfo& View = Views(ViewIndex);

		const FLOAT U = (FLOAT)View.RenderTargetX / (FLOAT)GSceneRenderTargets.GetBufferSizeX();
		const FLOAT V = (FLOAT)View.RenderTargetY / (FLOAT)GSceneRenderTargets.GetBufferSizeY();
		const FLOAT SizeU = (FLOAT)View.RenderTargetSizeX / (FLOAT)GSceneRenderTargets.GetBufferSizeX();
		const FLOAT SizeV = (FLOAT)View.RenderTargetSizeY / (FLOAT)GSceneRenderTargets.GetBufferSizeY();

		const INT V00 = BatchedElements.AddVertex(FVector4(View.X,				View.Y,					0,1),FVector2D(U,			V),			FLinearColor::White,FHitProxyId());
		const INT V10 = BatchedElements.AddVertex(FVector4(View.X + View.SizeX,	View.Y,					0,1),FVector2D(U + SizeU,	V),			FLinearColor::White,FHitProxyId());
		const INT V01 = BatchedElements.AddVertex(FVector4(View.X,				View.Y + View.SizeY,	0,1),FVector2D(U,			V + SizeV),	FLinearColor::White,FHitProxyId());
		const INT V11 = BatchedElements.AddVertex(FVector4(View.X + View.SizeX,	View.Y + View.SizeY,	0,1),FVector2D(U + SizeU,	V + SizeV),	FLinearColor::White,FHitProxyId());

		BatchedElements.AddTriangle(V00,V10,V11,&HitProxyRenderTargetTexture,BLEND_Opaque);
		BatchedElements.AddTriangle(V00,V11,V01,&HitProxyRenderTargetTexture,BLEND_Opaque);
	}

	// Generate a transform which maps from view family RT pixel coordinates to Normalized Device Coordinates.
	const UINT RenderTargetSizeX = ViewFamily.RenderTarget->GetSizeX();
	const UINT RenderTargetSizeY = ViewFamily.RenderTarget->GetSizeY();
	const FMatrix PixelToView =
		FTranslationMatrix(FVector(-GPixelCenterOffset,-GPixelCenterOffset,0)) *
			FMatrix(
				FPlane(	1.0f / ((FLOAT)RenderTargetSizeX / 2.0f),	0.0,										0.0f,	0.0f	),
				FPlane(	0.0f,										-1.0f / ((FLOAT)RenderTargetSizeY / 2.0f),	0.0f,	0.0f	),
				FPlane(	0.0f,										0.0f,										1.0f,	0.0f	),
				FPlane(	-1.0f,										1.0f,										0.0f,	1.0f	)
				);

	// Draw the triangles to the view family's render target.
	RHISetRenderTarget(ViewFamily.RenderTarget->GetRenderTargetSurface(),FSurfaceRHIRef());
	BatchedElements.Draw(
				PixelToView,
				RenderTargetSizeX,
				RenderTargetSizeY,
				FALSE,
				1.0f
				);
#endif
}
