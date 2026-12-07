#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "UnSkeletalMesh.h"
#else
#include "UnrealEd.h"
#endif

#if WITH_FBX || UE3_RETAIL_TD

#include "SkelImport.h"
#include "UnFbxSkeletalSource.h"
#include "UnFbxSourceData.h"
#include "UnFbxStaticGeometry.h"

namespace UnFbx
{
namespace
{
FVector ToUnreal(const ufbx_vec3& Vector)
{
	return FVector(FLOAT(Vector.x), -FLOAT(Vector.y), FLOAT(Vector.z));
}
}

UBOOL AppendSkeletalGeometry(const ufbx_node& Node, const ufbx_blend_shape* Shape,
	const TArray<INT>& MaterialSlots, UBOOL bOverrideTangents, UBOOL bSplitNonMatchingTriangles,
	FSkeletalMeshBinaryImport& Output)
{
	if (Node.mesh == NULL || Node.mesh->num_triangles == 0)
	{
		return FALSE;
	}
	const ufbx_mesh& Mesh = *Node.mesh;
	if (Mesh.num_faces > MAXINT || Mesh.num_indices > MAXINT ||
		Mesh.num_vertices > size_t(MAXINT - Output.Points.Num()) ||
		Mesh.num_triangles > size_t((MAXINT - Output.Wedges.Num()) / 3) ||
		Mesh.num_triangles > size_t(MAXINT - Output.Faces.Num()) || Mesh.max_face_triangles > MAXINT / 3)
	{
		return FALSE;
	}
	for (INT Index = 0; Index < MaterialSlots.Num(); ++Index)
	{
		if (MaterialSlots(Index) < 0 || MaterialSlots(Index) > MAXBYTE)
		{
			return FALSE;
		}
	}

	TArray<const ufbx_vertex_vec2*> UVs;
	TArray<FString> UVNames;
	GetMeshUVSets(Mesh, UVs, UVNames);
	TArray<DWORD> Smoothing;
	const UBOOL bHasSmoothing = Mesh.face_smoothing_masks.count != 0 || Mesh.edge_smoothing.count != 0;
	if (bHasSmoothing && !GetMeshSmoothingMasks(Mesh, Smoothing, bSplitNonMatchingTriangles))
	{
		warnf(NAME_Error, TEXT("The smoothing groups in '%s' cannot fit the UE3 face mask."), UTF8_TO_TCHAR(Node.name.data));
		return FALSE;
	}
	const UINT NumTexCoords = Clamp<UINT>(UVs.Num(), 1, MAX_TEXCOORDS);
	const ufbx_matrix& Matrix = Node.geometry_to_world;
	const ufbx_matrix Inverse = ufbx_matrix_invert(&Matrix);
	const UBOOL bReverse = ufbx_matrix_determinant(&Matrix) < 0;
	const UBOOL bUseBasis = bOverrideTangents && Mesh.vertex_normal.exists &&
		Mesh.vertex_tangent.exists && Mesh.vertex_bitangent.exists;
	const INT BasePoint = Output.Points.Num();
	const INT BaseWedge = Output.Wedges.Num();
	Output.Points.Add(INT(Mesh.num_vertices));
	Output.NumTexCoords = Max(Output.NumTexCoords, NumTexCoords);
	Output.bHasVertexColors |= Mesh.vertex_color.exists;
	for (size_t Index = 0; Index < Mesh.num_vertices; ++Index)
	{
		ufbx_vec3 Position = Mesh.vertices.data[Index];
		if (Shape != NULL)
		{
			const ufbx_vec3 Offset = ufbx_get_blend_shape_vertex_offset(Shape, Index);
			Position.x += Offset.x;
			Position.y += Offset.y;
			Position.z += Offset.z;
		}
		Output.Points(BasePoint + INT(Index)) = ToUnreal(ufbx_transform_position(&Matrix, Position));
	}

	const DWORD DefaultSkeletalSmoothingMask = 0xff;
	TArray<uint32_t> Corners;
	Corners.Add(INT(Mesh.max_face_triangles * 3));
	for (size_t Index = 0; Index < Mesh.faces.count; ++Index)
	{
		const ufbx_face Face = Mesh.faces.data[Index];
		if (Face.num_indices < 3)
		{
			continue;
		}
		const uint32_t Triangles = ufbx_triangulate_face(&Corners(0), Corners.Num(), &Mesh, Face);
		const uint32_t Slot = Index < Mesh.face_material.count ? Mesh.face_material.data[Index] : 0;
		const BYTE Material = Slot < uint32_t(MaterialSlots.Num()) ? BYTE(MaterialSlots(INT(Slot))) : 0;
		for (uint32_t TriangleIndex = 0; TriangleIndex < Triangles; ++TriangleIndex)
		{
			VTriangle Triangle;
			Triangle.MatIndex = Material;
			Triangle.AuxMatIndex = 0;
			Triangle.bOverrideTangentBasis = bUseBasis;
			Triangle.SmoothingGroups = bHasSmoothing ? Smoothing(INT(Index)) : DefaultSkeletalSmoothingMask;
			for (INT Vertex = 0; Vertex < 3; ++Vertex)
			{
				const INT Dest = bReverse ? 2 - Vertex : Vertex;
				const uint32_t Corner = Corners(INT(TriangleIndex * 3) + Vertex);
				VVertex Wedge;
				Wedge.VertexIndex = BasePoint + Mesh.vertex_indices.data[Corner];
				Wedge.MatIndex = Material;
				Wedge.Color = FColor(255, 255, 255, 255);
				if (Mesh.vertex_color.exists)
				{
					const ufbx_vec4 Color = ufbx_get_vertex_vec4(&Mesh.vertex_color, Corner);
					Wedge.Color = FColor(BYTE(255.0 * Color.x), BYTE(255.0 * Color.y),
						BYTE(255.0 * Color.z), BYTE(255.0 * Color.w));
				}
				for (UINT UV = 0; UV < NumTexCoords && UV < UINT(UVs.Num()); ++UV)
				{
					if (UVs(UV) != NULL && UVs(UV)->exists)
					{
						const ufbx_vec2 Value = ufbx_get_vertex_vec2(UVs(UV), Corner);
						Wedge.UVs[UV] = FVector2D(FLOAT(Value.x), 1.0f - FLOAT(Value.y));
					}
				}
				Triangle.WedgeIndex[Dest] = Output.Wedges.AddItem(Wedge);
				if (bUseBasis)
				{
					const ufbx_vec3 Normal = ufbx_get_vertex_vec3(&Mesh.vertex_normal, Corner);
					const ufbx_vec3 Mapped = {
						Inverse.m00 * Normal.x + Inverse.m10 * Normal.y + Inverse.m20 * Normal.z,
						Inverse.m01 * Normal.x + Inverse.m11 * Normal.y + Inverse.m21 * Normal.z,
						Inverse.m02 * Normal.x + Inverse.m12 * Normal.y + Inverse.m22 * Normal.z
					};
					Triangle.TangentX[Dest] = ToUnreal(ufbx_get_vertex_vec3(&Mesh.vertex_tangent, Corner));
					Triangle.TangentY[Dest] = -ToUnreal(ufbx_get_vertex_vec3(&Mesh.vertex_bitangent, Corner));
					Triangle.TangentZ[Dest] = ToUnreal(Mapped);
				}
				else
				{
					Triangle.TangentX[Dest] = Triangle.TangentY[Dest] = Triangle.TangentZ[Dest] = FVector(0, 0, 0);
				}
			}
			Output.Faces.AddItem(Triangle);
		}
	}
	return Output.Wedges.Num() > BaseWedge;
}
}

#endif
