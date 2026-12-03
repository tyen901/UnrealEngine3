#pragma once

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
/** Submits an extruded volume to the current light's stencil pass. */
class FShadowVolumeDrawInterface
{
public:
	virtual void DrawVolume(const FVertexBuffer& Vertices, const TArray<WORD>& Indices,
		const FMatrix& LocalToWorld, UINT VertexCount, FLOAT BaseExtrusion) = 0;
};

class FLightSceneInfo;

/** Writes depth-failed shadow volume faces to the caller's bound stencil surface. */
class FStencilShadowVolumeDrawer : public FShadowVolumeDrawInterface
{
public:
	FStencilShadowVolumeDrawer(const FSceneView& InView, const FLightSceneInfo& InLight);
	~FStencilShadowVolumeDrawer();

	virtual void DrawVolume(const FVertexBuffer& Vertices, const TArray<WORD>& Indices,
		const FMatrix& LocalToWorld, UINT VertexCount, FLOAT BaseExtrusion);

	UBOOL HasDrawn() const { return bDrawn; }

private:
	const FSceneView& View;
	const FLightSceneInfo& Light;
	UBOOL bDrawn;
};
#endif
