/*=============================================================================
	LightMeshRendering.cpp: Mesh dispatch for the light pass.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ScenePrivate.h"
#include "LightRendering.h"

namespace
{
UBOOL CanDrawMeshForLight(const FMeshBatch& Mesh,const FPrimitiveSceneInfo* Primitive,const FLightSceneInfo* Light)
{
	const FMaterial* Material = Mesh.MaterialRenderProxy->GetMaterial();
	const EBlendMode BlendMode = Material->GetBlendMode();
	if (Material->IsDistorted() || Material->GetLightingModel() == MLM_Unlit)
	{
		return FALSE;
	}
#if UE3_RETAIL_TD
	return BlendMode == BLEND_Opaque || BlendMode == BLEND_Masked;
#else
	if (IsTranslucentBlendMode(BlendMode) || BlendMode == BLEND_SoftMasked)
	{
		return FALSE;
	}

	return !(ShouldUseDeferredShading()
		&& MeshSupportsDeferredLighting(Material, Primitive)
		&& Light->SupportsDeferredShading()
		&& (Primitive->LightingChannels.GetDeferredShadingChannelMask() & Light->LightingChannels.GetDeferredShadingChannelMask())
		&& Mesh.DepthPriorityGroup == SDPG_World);
#endif
}
}

ELightInteractionType FMeshLightingDrawingPolicyFactory::AddStaticMesh(FScene*,FStaticMesh* Mesh,FLightSceneInfo* Light)
{
	if (CanDrawMeshForLight(*Mesh, Mesh->PrimitiveSceneInfo, Light))
	{
		return Light->GetDPGInfo(Mesh->DepthPriorityGroup)->AttachStaticMesh(Light, Mesh);
	}
	return LIT_CachedIrrelevant;
}

UBOOL FMeshLightingDrawingPolicyFactory::DrawDynamicMesh(
	const FSceneView& View,
	const FLightSceneInfo* Light,
	const FMeshBatch& Mesh,
	UBOOL bBackFace,
	UBOOL bPreFog,
	const FPrimitiveSceneInfo* Primitive,
	FHitProxyId HitProxyId)
{
	return CanDrawMeshForLight(Mesh, Primitive, Light)
		&& Light->GetDPGInfo(Mesh.DepthPriorityGroup)->DrawDynamicMesh(
			View, Light, Mesh, bBackFace, bPreFog, Primitive, HitProxyId);
}
