#include "Engine.h"

#if WITH_FBX || UE3_RETAIL_TD

#include "UnFbxStaticGeometry.h"
#include "UnFbxSourceData.h"

namespace UnFbx
{
namespace
{
FVector ToUnrealVector(const ufbx_vec3& V)
{
	return FVector(FLOAT(V.x), -FLOAT(V.y), FLOAT(V.z));
}

FColor ToUnrealColor(const ufbx_vec4& V)
{
	return FColor(BYTE(255.0 * V.x), BYTE(255.0 * V.y), BYTE(255.0 * V.z), BYTE(255.0 * V.w));
}

ufbx_vec3 TransformNormal(const ufbx_matrix& Inverse, const ufbx_vec3& Normal)
{
	ufbx_vec3 Result;
	Result.x = Inverse.m00 * Normal.x + Inverse.m10 * Normal.y + Inverse.m20 * Normal.z;
	Result.y = Inverse.m01 * Normal.x + Inverse.m11 * Normal.y + Inverse.m21 * Normal.z;
	Result.z = Inverse.m02 * Normal.x + Inverse.m12 * Normal.y + Inverse.m22 * Normal.z;
	return Result;
}

}

void GetMeshUVSets(const ufbx_mesh& Mesh, TArray<const ufbx_vertex_vec2*>& UVs, TArray<FString>& Names)
{
	for (size_t Index = 0; Index < Mesh.uv_sets.count; ++Index)
	{
		const ufbx_uv_set& Set = Mesh.uv_sets.data[Index];
		const FString Name(UTF8_TO_TCHAR(Set.name.data));
		if (!Names.ContainsItem(Name))
		{
			Names.AddItem(Name);
			UVs.AddItem(&Set.vertex_uv);
		}
	}
	const INT NamedChannels = 4;
	for (INT Channel = 0; Channel < NamedChannels; ++Channel)
	{
		const FString Name = FString::Printf(TEXT("UVChannel_%d"), Channel + 1);
		const INT Index = Names.FindItemIndex(Name);
		if (Index != INDEX_NONE && Index != Channel)
		{
			while (UVs.Num() <= Channel)
			{
				Names.AddItem(FString());
				UVs.AddItem(NULL);
			}
			Exchange(Names(Channel), Names(Index));
			Exchange(UVs(Channel), UVs(Index));
		}
	}
}

UBOOL GetMeshSmoothingMasks(const ufbx_mesh& Mesh, TArray<DWORD>& Masks, UBOOL bInferFromNormalsWhenEmpty)
{
	Masks.AddZeroed(INT(Mesh.num_faces));
	UBOOL bHasMasks = FALSE;
	if (Mesh.face_smoothing_masks.count != 0)
	{
		check(Mesh.face_smoothing_masks.count == Mesh.num_faces);
		for (INT Face = 0; Face < Masks.Num(); ++Face)
		{
			Masks(Face) = Mesh.face_smoothing_masks.data[Face];
			bHasMasks |= Masks(Face) != 0;
		}
		if (bHasMasks || !bInferFromNormalsWhenEmpty)
		{
			return TRUE;
		}
	}
	UBOOL bHasSmoothEdge = FALSE;
	for (size_t Edge = 0; Edge < Mesh.edge_smoothing.count; ++Edge)
	{
		bHasSmoothEdge |= Mesh.edge_smoothing.data[Edge];
	}
	const UBOOL bInferFromNormals = bInferFromNormalsWhenEmpty && Mesh.vertex_normal.exists && !bHasSmoothEdge;
	if (!bInferFromNormals && Mesh.edge_smoothing.count == 0)
	{
		return TRUE;
	}

	TArray<ufbx_topo_edge> Topology;
	Topology.Add(INT(Mesh.num_indices));
	ufbx_compute_topology(&Mesh, &Topology(0), Mesh.num_indices);
	TArray<uint32_t> CornerFans;
	CornerFans.Add(INT(Mesh.num_indices));
	ufbx_mesh MeshWithNormals;
	const ufbx_mesh* SmoothInput = &Mesh;
	if (bInferFromNormals)
	{
		MeshWithNormals = Mesh;
		MeshWithNormals.edge_smoothing = ufbx_bool_list();
		MeshWithNormals.face_smoothing = ufbx_bool_list();
		SmoothInput = &MeshWithNormals;
	}
	const INT FanCount = INT(ufbx_generate_normal_mapping(SmoothInput, &Topology(0), Mesh.num_indices,
		&CornerFans(0), Mesh.num_indices, false));

	TArray<TArray<INT> > FacesByFan;
	TArray<TArray<INT> > CornersByVertex;
	TArray<TArray<INT> > HardNeighbors;
	FacesByFan.AddZeroed(FanCount);
	CornersByVertex.AddZeroed(INT(Mesh.num_vertices));
	HardNeighbors.AddZeroed(INT(Mesh.num_faces));
	for (INT Corner = 0; Corner < Topology.Num(); ++Corner)
	{
		FacesByFan(CornerFans(Corner)).AddUniqueItem(Topology(Corner).face);
		CornersByVertex(Mesh.vertex_indices.data[Corner]).AddItem(Corner);
	}
	for (INT Vertex = 0; Vertex < CornersByVertex.Num(); ++Vertex)
	{
		const TArray<INT>& Corners = CornersByVertex(Vertex);
		for (INT Left = 0; Left < Corners.Num(); ++Left)
		{
			const INT A = Topology(Corners(Left)).face;
			for (INT Right = Left + 1; Right < Corners.Num(); ++Right)
			{
				const INT B = Topology(Corners(Right)).face;
				if (A != B && CornerFans(Corners(Left)) != CornerFans(Corners(Right)))
				{
					HardNeighbors(A).AddUniqueItem(B);
					HardNeighbors(B).AddUniqueItem(A);
				}
			}
		}
	}

	// A fan needs a bit shared by all of its faces and none of their hard neighbors.
	for (INT Fan = 0; Fan < FacesByFan.Num(); ++Fan)
	{
		const TArray<INT>& Faces = FacesByFan(Fan);
		if (Faces.Num() < 2)
		{
			continue;
		}
		DWORD Unavailable = 0;
		DWORD Common = ~DWORD(0);
		for (INT Index = 0; Index < Faces.Num(); ++Index)
		{
			const INT Face = Faces(Index);
			Common &= Masks(Face);
			const TArray<INT>& Others = HardNeighbors(Face);
			for (INT Other = 0; Other < Others.Num(); ++Other)
			{
				if (Faces.ContainsItem(Others(Other)))
				{
					return FALSE;
				}
				Unavailable |= Masks(Others(Other));
			}
		}
		if (Common != 0)
		{
			continue;
		}
		const DWORD Available = ~Unavailable;
		if (Available == 0)
		{
			return FALSE;
		}
		const DWORD Bit = Available & (DWORD(0) - Available);
		for (INT Index = 0; Index < Faces.Num(); ++Index)
		{
			Masks(Faces(Index)) |= Bit;
		}
	}
	return TRUE;
}

void GetSourceUVNames(const ufbx_node& Node, TArray<FString>& Names)
{
	TArray<const ufbx_vertex_vec2*> UVs;
	GetMeshUVSets(*Node.mesh, UVs, Names);
}

UBOOL AppendStaticTriangles(const ufbx_node& Node, UBOOL bOverrideTangents, UBOOL bExplicitNormals,
	const TMap<FVector, FColor>* ExistingColors, const TArray<INT>& MaterialSlots,
	TArray<FStaticMeshTriangle>& Triangles, TArray<FVector>* CornerNormals)
{
	if (Node.mesh == NULL || Node.mesh->num_triangles == 0)
	{
		return FALSE;
	}

	const ufbx_mesh& Mesh = *Node.mesh;
	if (Mesh.num_faces > MAXINT || Mesh.num_indices > MAXINT || Mesh.num_vertices > MAXINT ||
		Mesh.num_triangles > size_t(MAXINT - Triangles.Num()) || Mesh.max_face_triangles > MAXINT / 3)
	{
		return FALSE;
	}
	if (CornerNormals && (Triangles.Num() > MAXINT / 3 ||
		Mesh.num_triangles > size_t(MAXINT / 3 - Triangles.Num())))
	{
		return FALSE;
	}
	const UBOOL bUseNormals = bExplicitNormals && Mesh.vertex_normal.exists;
	TArray<DWORD> Smoothing;
	if (!GetMeshSmoothingMasks(Mesh, Smoothing,
#if UE3_RETAIL_TD
		bExplicitNormals
#else
		FALSE
#endif
		))
	{
		if (!CornerNormals || !bUseNormals)
		{
			warnf(NAME_Error, TEXT("The smoothing groups in '%s' cannot fit the UE3 face mask."), UTF8_TO_TCHAR(Node.name.data));
			return FALSE;
		}
		Smoothing.Empty();
		Smoothing.AddZeroed(INT(Mesh.num_faces));
	}

	const ufbx_matrix& Transform = Node.geometry_to_world;
	const UBOOL bReverse = ufbx_matrix_determinant(&Transform) < 0;
	const ufbx_matrix Inverse = ufbx_matrix_invert(&Transform);
#if !UE3_RETAIL_TD
	const UBOOL bUseBasis = bOverrideTangents && Mesh.vertex_normal.exists &&
		Mesh.vertex_tangent.exists && Mesh.vertex_bitangent.exists;
#endif
	TArray<const ufbx_vertex_vec2*> UVs;
	TArray<FString> Names;
	GetMeshUVSets(Mesh, UVs, Names);
	TArray<uint32_t> Corners;
	Corners.Add(INT(Mesh.max_face_triangles * 3));

	for (size_t FaceIndex = 0; FaceIndex < Mesh.faces.count; ++FaceIndex)
	{
		const ufbx_face Face = Mesh.faces.data[FaceIndex];
		if (Face.num_indices < 3)
		{
			continue;
		}
		const uint32_t NumTriangles = ufbx_triangulate_face(&Corners(0), Corners.Num(), &Mesh, Face);
		const uint32_t Slot = FaceIndex < Mesh.face_material.count ? Mesh.face_material.data[FaceIndex] : 0;
		for (uint32_t Index = 0; Index < NumTriangles; ++Index)
		{
			FStaticMeshTriangle Triangle = {};
			Triangle.SmoothingMask = Smoothing(INT(FaceIndex));
			Triangle.MaterialIndex = Slot < uint32_t(MaterialSlots.Num()) ? MaterialSlots(INT(Slot)) : 0;
#if !UE3_RETAIL_TD
			Triangle.bOverrideTangentBasis = bUseBasis;
			Triangle.bExplicitNormals = bUseNormals;
#endif
			Triangle.NumUVs = Clamp(UVs.Num(), 1, INT(ARRAY_COUNT(Triangle.UVs[0])));
			const INT NormalBase = CornerNormals ? CornerNormals->Add(3) : 0;
			for (INT Vert = 0; Vert < 3; ++Vert)
			{
				const uint32_t Corner = Corners(Index * 3 + Vert);
				const INT OutVert = bReverse ? 2 - Vert : Vert;
				const ufbx_vec3 Position = ufbx_get_vertex_vec3(&Mesh.vertex_position, Corner);
				Triangle.Vertices[OutVert] = ToUnrealVector(ufbx_transform_position(&Transform, Position));
				Triangle.Colors[OutVert] = FColor(255, 255, 255, 255);
#if !UE3_RETAIL_TD
				Triangle.TangentX[OutVert] = FVector(0, 0, 0);
				Triangle.TangentY[OutVert] = FVector(0, 0, 0);
				Triangle.TangentZ[OutVert] = FVector(0, 0, 0);

				if (bUseBasis)
				{
					Triangle.TangentX[OutVert] = ToUnrealVector(ufbx_get_vertex_vec3(&Mesh.vertex_tangent, Corner));
					Triangle.TangentY[OutVert] = -ToUnrealVector(ufbx_get_vertex_vec3(&Mesh.vertex_bitangent, Corner));
				}
				if (bUseBasis || bUseNormals)
				{
					const ufbx_vec3 Normal = ufbx_get_vertex_vec3(&Mesh.vertex_normal, Corner);
					Triangle.TangentZ[OutVert] = ToUnrealVector(TransformNormal(Inverse, Normal));
				}
#endif
				if (CornerNormals)
				{
					(*CornerNormals)(NormalBase + OutVert) = bUseNormals
						? ToUnrealVector(TransformNormal(Inverse, ufbx_get_vertex_vec3(&Mesh.vertex_normal, Corner))).SafeNormal()
						: FVector(0, 0, 0);
				}
				if (ExistingColors != NULL)
				{
					if (const FColor* Color = ExistingColors->Find(Triangle.Vertices[OutVert]))
					{
						Triangle.Colors[OutVert] = *Color;
					}
				}
				else if (Mesh.vertex_color.exists)
				{
					Triangle.Colors[OutVert] = ToUnrealColor(ufbx_get_vertex_vec4(&Mesh.vertex_color, Corner));
				}
				for (INT Channel = 0; Channel < INT(ARRAY_COUNT(Triangle.UVs[0])); ++Channel)
				{
					FVector2D& Out = Triangle.UVs[OutVert][Channel];
					Out = FVector2D(0.0f, 0.0f);
					if (Channel < Triangle.NumUVs && Channel < UVs.Num() && UVs(Channel) != NULL && UVs(Channel)->exists)
					{
						const ufbx_vec2 UV = ufbx_get_vertex_vec2(UVs(Channel), Corner);
						Out = FVector2D(FLOAT(UV.x), 1.0f - FLOAT(UV.y));
					}
				}
			}
			Triangles.AddItem(Triangle);
		}
	}
	return TRUE;
}
}

#endif
