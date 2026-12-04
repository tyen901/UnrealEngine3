#pragma once

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
struct FMeshEdge;
class FLocalShadowVertexFactory;

void CalcStaticShadowVolumePlaneDots(FLOAT* PlaneDots, const WORD* TriangleIndices, INT NumTriangleIndices,
	const FVector4& LocalLightPosition, const void* Positions, UINT Stride);
void CalcSkinnedShadowVolumePlaneDots(FLOAT* PlaneDots, const WORD* TriangleIndices, INT NumTriangleIndices,
	const FVector4& LocalLightPosition, const void* Positions, UINT Stride);
void BuildShadowVolumeIndices(TArray<WORD>& Indices, const WORD* TriangleIndices, INT NumTriangleIndices,
	const TArray<FMeshEdge>& Edges, UINT NumVertices, const FLOAT* PlaneDots);
FIndexBufferRHIRef CreateShadowVolumeIndexBuffer(const TArray<WORD>& Indices);

/** Submits an extruded volume to the current light's stencil pass. */
class FShadowVolumeDrawInterface
{
public:
	virtual void DrawVolume(const FVertexBuffer& Vertices, const TArray<WORD>& Indices,
		const FMatrix& LocalToWorld, UINT VertexCount, FLOAT BaseExtrusion) = 0;
	virtual void DrawVolume(const FLocalShadowVertexFactory& VertexFactory, FIndexBufferRHIParamRef IndexBuffer,
		const FMatrix& LocalToWorld, UINT VertexIndexSpan, UINT NumTriangles) = 0;
};

class FLightSceneInfo;

/** Writes depth-failed shadow volume faces to the caller's bound stencil surface. */
class FStencilShadowVolumeDrawer : public FShadowVolumeDrawInterface
{
public:
#if UE3_RETAIL_TD
	explicit FStencilShadowVolumeDrawer(const FLightSceneInfo& InLight);
	void BeginView(const FSceneView& View);
#else
	FStencilShadowVolumeDrawer(const FSceneView& InView, const FLightSceneInfo& InLight);
#endif
	~FStencilShadowVolumeDrawer();

	virtual void DrawVolume(const FVertexBuffer& Vertices, const TArray<WORD>& Indices,
		const FMatrix& LocalToWorld, UINT VertexCount, FLOAT BaseExtrusion);
	virtual void DrawVolume(const FLocalShadowVertexFactory& VertexFactory, FIndexBufferRHIParamRef IndexBuffer,
		const FMatrix& LocalToWorld, UINT VertexIndexSpan, UINT NumTriangles);

	UBOOL HasDrawn() const { return bDrawn; }

private:
	void PrepareVolume(const FMatrix& LocalToWorld);

#if !UE3_RETAIL_TD
	const FSceneView& View;
#endif
	const FLightSceneInfo& Light;
	UBOOL bDrawn;
};
#endif
