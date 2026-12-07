#pragma once

struct ufbx_node;
struct ufbx_mesh;
struct ufbx_vertex_vec2;
struct FStaticMeshTriangle;

namespace UnFbx
{
void GetMeshUVSets(const ufbx_mesh& Mesh, TArray<const ufbx_vertex_vec2*>& UVs, TArray<FString>& Names);
UBOOL GetMeshSmoothingMasks(const ufbx_mesh& Mesh, TArray<DWORD>& Masks,
	UBOOL bInferFromNormalsWhenEmpty = FALSE);
void GetSourceUVNames(const ufbx_node& Node, TArray<FString>& Names);
UBOOL AppendStaticTriangles(const ufbx_node& Node, UBOOL bOverrideTangents, UBOOL bExplicitNormals,
	const TMap<FVector, FColor>* ExistingColors, const TArray<INT>& MaterialSlots,
	TArray<FStaticMeshTriangle>& Triangles, TArray<FVector>* CornerNormals = NULL);
}
