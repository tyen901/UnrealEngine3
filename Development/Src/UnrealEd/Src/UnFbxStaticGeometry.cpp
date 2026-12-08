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

#if UE3_RETAIL_TD
struct FAuthoredVertexKey
{
	FStaticMeshBuildVertex Vertex;
	UINT Point;
	UBOOL operator==(const FAuthoredVertexKey& Other) const
	{
		return Point == Other.Point && !appMemcmp(&Vertex, &Other.Vertex, sizeof(Vertex));
	}
	friend DWORD GetTypeHash(const FAuthoredVertexKey& Key)
	{
		return appMemCrc(&Key.Vertex, sizeof(Key.Vertex), Key.Point);
	}
};

FPackedNormal PackAuthoredBasis(const FVector& V)
{
	return FPackedNormal(BYTE(Clamp(appRound(V.X * 127.5f + 127.5f), 0, 255)),
		BYTE(Clamp(appRound(V.Y * 127.5f + 127.5f), 0, 255)),
		BYTE(Clamp(appRound(V.Z * 127.5f + 127.5f), 0, 255)), 128);
}

FColor AuthoredColor(const ufbx_vec4& V)
{
	return FColor(BYTE(Clamp(appRound(FLOAT(V.x * 255.0)), 0, 255)),
		BYTE(Clamp(appRound(FLOAT(V.y * 255.0)), 0, 255)),
		BYTE(Clamp(appRound(FLOAT(V.z * 255.0)), 0, 255)),
		BYTE(Clamp(appRound(FLOAT(V.w * 255.0)), 0, 255)));
}

template<class Attribute>
UBOOL UsesControlPointDomain(const ufbx_mesh& Mesh, const Attribute& Data)
{
	if (!Data.exists) return TRUE;
	if (Data.values.count != Mesh.num_vertices || Data.indices.count != Mesh.num_indices)
		return FALSE;
	for (size_t I = 0; I < Mesh.num_indices; ++I)
		if (Data.indices.data[I] != Mesh.vertex_indices.data[I]) return FALSE;
	return TRUE;
}
#endif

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
		// UV layers have independent indices even when their display names repeat.
		Names.AddItem(UTF8_TO_TCHAR(Set.name.data));
		UVs.AddItem(&Set.vertex_uv);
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
	TArray<FStaticMeshTriangle>& Triangles
#if UE3_RETAIL_TD
	, FAuthoredStaticRenderLOD* Authored
#endif
	)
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
	TArray<DWORD> Smoothing;
#if UE3_RETAIL_TD
	TMap<FAuthoredVertexKey, INT> Wedges;
	if (Authored)
	{
		if (!Mesh.vertex_tangent.exists || !Mesh.vertex_bitangent.exists || !Mesh.vertex_normal.exists)
		{
			warnf(NAME_Error, TEXT("Missing authored corner basis in '%s'."), UTF8_TO_TCHAR(Node.name.data));
			return FALSE;
		}
		Smoothing.AddZeroed(INT(Mesh.num_faces));
		for (INT I = 0; I < Smoothing.Num() && I < INT(Mesh.face_smoothing_masks.count); ++I)
			Smoothing(I) = Mesh.face_smoothing_masks.data[I];
	}
	else
#endif
	if (!GetMeshSmoothingMasks(Mesh, Smoothing,
#if UE3_RETAIL_TD
		bExplicitNormals
#else
		FALSE
#endif
		))
	{
		warnf(NAME_Error, TEXT("The smoothing groups in '%s' cannot fit the UE3 face mask."), UTF8_TO_TCHAR(Node.name.data));
		return FALSE;
	}

	const ufbx_matrix& Transform = Node.geometry_to_world;
	const UBOOL bReverse = ufbx_matrix_determinant(&Transform) < 0;
	const ufbx_matrix Inverse = ufbx_matrix_invert(&Transform);
#if !UE3_RETAIL_TD
	const UBOOL bUseBasis = bOverrideTangents && Mesh.vertex_normal.exists &&
		Mesh.vertex_tangent.exists && Mesh.vertex_bitangent.exists;
	const UBOOL bUseNormals = bExplicitNormals && Mesh.vertex_normal.exists;
#endif
	TArray<const ufbx_vertex_vec2*> UVs;
	TArray<FString> Names;
	GetMeshUVSets(Mesh, UVs, Names);
#if UE3_RETAIL_TD
	const UBOOL bTransformBasis = Transform.m00 != 1 || Transform.m11 != 1 || Transform.m22 != 1 ||
		Transform.m01 || Transform.m02 || Transform.m10 || Transform.m12 || Transform.m20 || Transform.m21;
	auto StoreBasis = [&](FStaticMeshBuildVertex& V, const ufbx_vec3& T, const ufbx_vec3& B, const ufbx_vec3& N)
	{
		FVector X = ToUnrealVector(ufbx_transform_direction(&Transform, T));
		FVector Y = -ToUnrealVector(ufbx_transform_direction(&Transform, B));
		FVector Z = ToUnrealVector(TransformNormal(Inverse, N));
		if (bTransformBasis) CreateOrthonormalBasis(X, Y, Z);
		V.TangentX = PackAuthoredBasis(X);
		V.TangentY = PackAuthoredBasis(Y);
		V.TangentZ = PackAuthoredBasis(Z);
	};
	UBOOL bDirect = Authored && UsesControlPointDomain(Mesh, Mesh.vertex_normal) &&
		UsesControlPointDomain(Mesh, Mesh.vertex_tangent) && UsesControlPointDomain(Mesh, Mesh.vertex_bitangent) &&
		UsesControlPointDomain(Mesh, Mesh.vertex_color);
	for (INT UV = 0; bDirect && UV < UVs.Num(); ++UV)
		if (UVs(UV)) bDirect = UsesControlPointDomain(Mesh, *UVs(UV));
	if (bDirect)
	{
		// Unreferenced vertices still belong to the baked-lighting domain.
		Authored->Vertices.Add(INT(Mesh.num_vertices));
		for (INT I = 0; I < Authored->Vertices.Num(); ++I)
		{
			FStaticMeshBuildVertex& V = Authored->Vertices(I);
			V.Position = ToUnrealVector(ufbx_transform_position(&Transform, Mesh.vertices.data[I]));
			V.Color = Mesh.vertex_color.exists ? AuthoredColor(Mesh.vertex_color.values.data[I]) : FColor(255,255,255,255);
			StoreBasis(V, Mesh.vertex_tangent.values.data[I], Mesh.vertex_bitangent.values.data[I], Mesh.vertex_normal.values.data[I]);
			for (INT UV = 0; UV < MAX_TEXCOORDS; ++UV)
			{
				V.UVs[UV] = FVector2D(0,0);
				if (UVs.IsValidIndex(UV) && UVs(UV) && UVs(UV)->exists)
				{
					const ufbx_vec2 Value = UVs(UV)->values.data[I];
					V.UVs[UV] = FVector2D(FLOAT(Value.x), FLOAT(1.0 - Value.y));
				}
			}
		}
	}
#endif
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
#if UE3_RETAIL_TD
			INT Indices[3];
#endif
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
				if (ExistingColors != NULL)
				{
					if (const FColor* Color = ExistingColors->Find(Triangle.Vertices[OutVert]))
					{
						Triangle.Colors[OutVert] = *Color;
					}
				}
				else if (Mesh.vertex_color.exists)
				{
					const ufbx_vec4 Color = ufbx_get_vertex_vec4(&Mesh.vertex_color, Corner);
#if UE3_RETAIL_TD
					if (Authored) Triangle.Colors[OutVert] = AuthoredColor(Color);
					else
#endif
						Triangle.Colors[OutVert] = ToUnrealColor(Color);
				}
				for (INT Channel = 0; Channel < INT(ARRAY_COUNT(Triangle.UVs[0])); ++Channel)
				{
					FVector2D& Out = Triangle.UVs[OutVert][Channel];
					Out = FVector2D(0.0f, 0.0f);
					if (Channel < Triangle.NumUVs && Channel < UVs.Num() && UVs(Channel) != NULL && UVs(Channel)->exists)
					{
						const ufbx_vec2 UV = ufbx_get_vertex_vec2(UVs(Channel), Corner);
						Out = FVector2D(FLOAT(UV.x), FLOAT(1.0 - UV.y));
					}
				}
#if UE3_RETAIL_TD
				if (Authored)
				{
					const UINT Point = Mesh.vertex_indices.data[Corner];
					if (bDirect)
					{
						Indices[OutVert] = Point;
						continue;
					}
					FAuthoredVertexKey Key;
					appMemzero(&Key, sizeof(Key));
					Key.Point = Point;
					FStaticMeshBuildVertex& V = Key.Vertex;
					V.Position = Triangle.Vertices[OutVert];
					V.Color = Triangle.Colors[OutVert];
					StoreBasis(V, ufbx_get_vertex_vec3(&Mesh.vertex_tangent, Corner),
						ufbx_get_vertex_vec3(&Mesh.vertex_bitangent, Corner), ufbx_get_vertex_vec3(&Mesh.vertex_normal, Corner));
					for (INT UV = 0; UV < MAX_TEXCOORDS; ++UV) V.UVs[UV] = Triangle.UVs[OutVert][UV];
					if (const INT* Existing = Wedges.Find(Key))
						Indices[OutVert] = *Existing;
					else
					{
						Indices[OutVert] = Authored->Vertices.AddItem(V);
						Wedges.Set(Key, Indices[OutVert]);
					}
				}
#endif
			}
#if UE3_RETAIL_TD
			if (Authored)
				for (INT I = 0; I < 3; ++I) Authored->Indices.AddItem(Indices[I]);
#endif
			Triangles.AddItem(Triangle);
		}
	}
	return TRUE;
}
}

#endif
