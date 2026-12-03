#include "EnginePrivate.h"

#if UE3_RETAIL_TD
static_assert(sizeof(FCanvasScene) == 0x30);

FCanvasScene::FCanvasScene()
	: RenderScene(AllocateScene(NULL, FALSE, FALSE))
	, ViewOrigin(-200.0f, 0.0f, 0.0f)
	, FOV(90.0f)
{
}

INT FCanvasScene::GetPrimitiveCount() const
{
	return Primitives.Num();
}

void FCanvasScene::AddPrimitive(UPrimitiveComponent* Primitive)
{
	Primitive->DepthPriorityGroup = GIsEditor ? SDPG_PostProcess : SDPG_UnrealEdForeground;
	Primitives.AddUniqueItem(Primitive);
	RenderScene->AddPrimitive(Primitive);
}

void FCanvasScene::RemovePrimitive(UPrimitiveComponent* Primitive, UBOOL bWillReattach)
{
	Primitives.RemoveItem(Primitive);
	RenderScene->RemovePrimitive(Primitive, bWillReattach);
}

void FCanvasScene::UpdatePrimitiveTransform(UPrimitiveComponent* Primitive)
{
	RenderScene->UpdatePrimitiveTransform(Primitive);
}

void FCanvasScene::AddLight(ULightComponent* Light)
{
	Lights.AddUniqueItem(Light);
	RenderScene->AddLight(Light);
}

void FCanvasScene::RemoveLight(ULightComponent* Light)
{
	Lights.RemoveItem(Light);
	RenderScene->RemoveLight(Light);
}

void FCanvasScene::UpdateLightTransform(ULightComponent* Light)
{
	RenderScene->UpdateLightTransform(Light);
}

void FCanvasScene::UpdateLightColorAndBrightness(ULightComponent* Light)
{
	RenderScene->UpdateLightColorAndBrightness(Light);
}

const TArray<FWindSourceSceneProxy*>& FCanvasScene::GetWindSources_RenderThread() const
{
	static const TArray<FWindSourceSceneProxy*> NoWindSources;
	return NoWindSources;
}

FVector4 FCanvasScene::GetWindParameters(const FVector& Position) const
{
	return RenderScene->GetWindParameters(Position);
}

void FCanvasScene::GetRelevantLights(UPrimitiveComponent* Primitive, TArray<const ULightComponent*>* RelevantLights) const
{
	RenderScene->GetRelevantLights(Primitive, RelevantLights);
}

UBOOL FCanvasScene::AllowAudioPlayback()
{
	return RenderScene->AllowAudioPlayback();
}

UBOOL FCanvasScene::RequiresHitProxies() const
{
	return RenderScene->RequiresHitProxies();
}

UWorld* FCanvasScene::GetWorld() const
{
	return RenderScene->GetWorld();
}

FScene* FCanvasScene::GetRenderScene()
{
	return RenderScene->GetRenderScene();
}

void FCanvasScene::ClearComponents()
{
	// Detach mutates the live arrays through RemovePrimitive and RemoveLight.
	const TArray<UPrimitiveComponent*> AttachedPrimitives(Primitives);
	for (INT Index = 0; Index < AttachedPrimitives.Num(); ++Index)
	{
		AttachedPrimitives(Index)->ConditionalDetach(FALSE);
	}

	const TArray<ULightComponent*> AttachedLights(Lights);
	for (INT Index = 0; Index < AttachedLights.Num(); ++Index)
	{
		AttachedLights(Index)->ConditionalDetach(FALSE);
	}

	Primitives.Empty();
	Lights.Empty();
}

void FCanvasScene::Release()
{
	Primitives.Empty();
	Lights.Empty();
	RenderScene->Release();
}

void FCanvasScene::AddView(FSceneViewFamily& Family, const FVector2D& Origin, const FVector2D& Size,
	FViewport* Viewport, UBOOL bLiteMirror, UBOOL bUseNearFrustumPlane)
{
	INT X = appTrunc(Viewport->GetSizeX() * Origin.X);
	INT Y = appTrunc(Viewport->GetSizeY() * Origin.Y);
	const UINT Width = appTrunc(Viewport->GetSizeX() * Size.X);
	const UINT Height = appTrunc(Viewport->GetSizeY() * Size.Y);
	UINT ScaledWidth = Width;
	UINT ScaledHeight = Height;
	GSystemSettings.ScaleScreenCoords(X, Y, ScaledWidth, ScaledHeight);

	const FMatrix ViewMatrix = FCanvas::CalcViewMatrix(Width, Height, FOV);
	const FLOAT ViewDepthRange = 1000.0f;
	const FOrthoMatrix ProjectionMatrix(0.5f * ScaledWidth, 0.5f * ScaledHeight, 1.0f / ViewDepthRange, -GNearClippingPlane);
	FSceneView* View = new FSceneView(&Family, NULL, INDEX_NONE, NULL, NULL, NULL, NULL, NULL, NULL,
		X, Y, ScaledWidth, ScaledHeight, ViewMatrix, ProjectionMatrix, FLinearColor::Black,
		FLinearColor(0, 0, 0, 0), FLinearColor::White, TArray<FPrimitiveSceneInfo*>(), 1.0f, 0.0f,
		bLiteMirror, bUseNearFrustumPlane);
	Family.Views.AddItem(View);
}
#endif
