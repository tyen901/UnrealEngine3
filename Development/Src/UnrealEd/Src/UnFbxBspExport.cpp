#include "UnrealEd.h"

#if WITH_FBX
#include "UnFbxExporter.h"
#include "UnFbxExportMaterial.h"
#include "UnFbxRigDocument.h"
#include "EngineMaterialClasses.h"

namespace UnFbx
{
static INT FindMaterialIndex(TArray<FStaticMeshElement>& Materials, UMaterialInterface* Material)
{
	for(INT MaterialIndex = 0;MaterialIndex < Materials.Num();MaterialIndex++)
	{
		if(Materials(MaterialIndex).Material == Material)
		{
			return MaterialIndex;
		}
	}

	const INT NewMaterialIndex = Materials.Num();
	new(Materials) FStaticMeshElement(Material,NewMaterialIndex);

	return NewMaterialIndex;
}

struct FBSPExportData
{
	TArray<FStaticMeshTriangle> Triangles;
	TArray<FStaticMeshElement> Materials;
};

void CFbxExporter::ExportBSP( UModel* Model, UBOOL bSelectedOnly )
{
	TMap< ABrush*, FBSPExportData > BrushToTriMap;

	TArray<UMaterialInterface*> AllMaterials;

	for(INT NodeIndex = 0;NodeIndex < Model->Nodes.Num();NodeIndex++)
	{
		FBspNode& Node = Model->Nodes(NodeIndex);
		FBspSurf& Surf = Model->Surfs(Node.iSurf);

		ABrush* BrushActor = Surf.Actor;

		if( (Surf.PolyFlags & PF_Selected) || !bSelectedOnly || (BrushActor && BrushActor->IsSelected()) )
		{
			FPoly Poly;
			GEditor->polyFindMaster( Model, Node.iSurf, Poly );

			FBSPExportData& Data = BrushToTriMap.FindOrAdd( Surf.Actor );

			TArray<FStaticMeshTriangle>& Triangles = Data.Triangles;
			TArray<FStaticMeshElement>& Materials = Data.Materials;

			UMaterialInterface*	Material = Poly.Material;

			AllMaterials.AddUniqueItem( Material );

			// Find a material index for this polygon.
			INT	MaterialIndex = FindMaterialIndex(Materials,Material);

			const FVector& TextureBase = Model->Points(Surf.pBase);
			const FVector& TextureX = Model->Vectors(Surf.vTextureU);
			const FVector& TextureY = Model->Vectors(Surf.vTextureV);
			const FVector& Normal = Model->Vectors(Surf.vNormal);

			for(INT StartVertexIndex = 1;StartVertexIndex < Node.NumVertices-1;StartVertexIndex++)
			{
				// These map the node's vertices to the 3 triangle indices to triangulate the convex polygon.
				INT TriVertIndices[3] = {	Node.iVertPool + StartVertexIndex + 1,
											Node.iVertPool + StartVertexIndex,
											Node.iVertPool };

				FStaticMeshTriangle*	Triangle = new(Triangles) FStaticMeshTriangle;

				Triangle->MaterialIndex = MaterialIndex;
				Triangle->FragmentIndex = 0;

				Triangle->SmoothingMask = 1<<(Node.iSurf%32);
				Triangle->NumUVs = 2;

				Triangle->bExplicitNormals = TRUE;

				for(UINT TriVertexIndex = 0; TriVertexIndex < 3; TriVertexIndex++)
				{
					const FVert& Vert = Model->Verts(TriVertIndices[TriVertexIndex]);
					const FVector& Vertex = Model->Points(Vert.pVertex);

					FLOAT U = ((Vertex - TextureBase) | TextureX) / 128.0f;
					FLOAT V = ((Vertex - TextureBase) | TextureY) / 128.0f;

					Triangle->Vertices[TriVertexIndex] = Vertex;
					Triangle->UVs[TriVertexIndex][0] = FVector2D( U, V );
					Triangle->UVs[TriVertexIndex][1] = Vert.ShadowTexCoord;
					Triangle->Colors[TriVertexIndex] = FColor(255,255,255,255);
					Triangle->TangentZ[TriVertexIndex] = Normal;
				}
			}
		}
	}

	// Export each mesh
	for( TMap< ABrush*, FBSPExportData >::TIterator It(BrushToTriMap); It; ++It )
	{
		FBSPExportData& Data = It.Value();
		if( It.Key() && Data.Triangles.Num() )
		{
			UStaticMesh* NewMesh = CreateStaticMesh( Data.Triangles, Data.Materials, UObject::GetTransientPackage(), It.Key()->GetFName() );

			ExportStaticMesh( NewMesh, &AllMaterials );
		}
	}
}


void CFbxExporter::ExportBrush(ABrush* Actor, UModel* Model, UBOOL Convert)
{
	if (!Document || !Actor || !Actor->BrushComponent) return;
	if (Convert)
	{
		TArray<FStaticMeshTriangle> Faces;
		TArray<FStaticMeshElement> Materials;
		GetBrushTriangles(Faces, Materials, Actor, Model ? Model : Actor->Brush);
		if (Faces.Num())
			ExportStaticMesh(CreateStaticMesh(Faces, Materials, UObject::GetTransientPackage(), Actor->GetPureName()));
	}
	else if ((Model = Actor->BrushComponent->Brush) && Model->VertexBuffer.Vertices.Num() >= 3 && Model->MaterialIndexBuffers.Num())
	{
		ExportModel(*Model, ExportActor(*Actor, NULL).Actor, TCHAR_TO_UTF8(*Actor->GetName()));
	}
}

void CFbxExporter::ExportModel(UModel& Model, ufbxw_node Node, const char* Name)
{
	ufbxw_scene* Scene = Document->Scene;
	const ufbxw_mesh Mesh = ufbxw_create_mesh(Scene);
	ufbxw_mesh_add_instance(Scene, Mesh, Node);
	ufbxw_set_name(Scene, Mesh.id, Name);
	const INT Count = Model.VertexBuffer.Vertices.Num();
	ufbxw_vec3_buffer Positions = ufbxw_create_vec3_buffer(Scene, Count), Normals = ufbxw_create_vec3_buffer(Scene, Count);
	ufbxw_vec2_buffer UVs = ufbxw_create_vec2_buffer(Scene, Count);
	ufbxw_vec3* P = ufbxw_edit_vec3_buffer(Scene, Positions).data;
	ufbxw_vec3* N = ufbxw_edit_vec3_buffer(Scene, Normals).data;
	ufbxw_vec2* T = ufbxw_edit_vec2_buffer(Scene, UVs).data;
	if (!P || !N || !T) { bFailed = TRUE; return; }
	TBitArray<> Outside(FALSE, Count);
	const FLOAT Limit = 0.95f * HALF_WORLD_MAX;
	const ufbxw_transform Transform = ufbxw_node_get_local_transform(Scene, Node);
	const ufbx_matrix Matrix = Affine(ufbxw_transform_to_matrix(&Transform));
	for (INT I = 0; I < Count; ++I)
	{
		const FModelVertex& Vertex = Model.VertexBuffer.Vertices(I);
		const FVector V = Vertex.Position;
		Outside(I) = Abs(V.X) > Limit || Abs(V.Y) > Limit || Abs(V.Z) > Limit;
		P[I] = Outside(I) ? ToWriteVector(FVector(0,0,0)) : ToWriteVector(FVector(V.X, -V.Y, V.Z));
		const FVector Axis = (FVector)Vertex.TangentZ;
		const ufbx_vec3 Reflected = { Axis.X, -Axis.Y, Axis.Z };
		const ufbx_vec3 Normal = ufbx_vec3_normalize(ufbx_transform_position(&Matrix, Reflected));
		N[I].x = Normal.x; N[I].y = Normal.y; N[I].z = Normal.z;
		T[I].x = Vertex.TexCoord.X; T[I].y = -Vertex.TexCoord.Y;
	}
	ufbxw_mesh_set_vertices(Scene, Mesh, Positions);
	ufbxw_mesh_set_normals(Scene, Mesh, Normals, UFBXW_ATTRIBUTE_MAPPING_VERTEX);
	ufbxw_mesh_set_uvs(Scene, Mesh, 0, UVs, UFBXW_ATTRIBUTE_MAPPING_VERTEX);
	ufbxw_mesh_set_attribute_name(Scene, Mesh, UFBXW_MESH_ATTRIBUTE_UV, 0, "DiffuseUV");

	TArray<INT> Indices, FaceMaterials;
	INT Slot = 0;
	for (TMap<UMaterialInterface*,TScopedPointer<FRawIndexBuffer16or32> >::TIterator It(Model.MaterialIndexBuffers); It; ++It)
	{
		const FRawIndexBuffer16or32& Buffer = *It.Value();
		if (Buffer.Indices.Num() < 3) continue;
		ufbxw_node_set_material(Scene, Node, Slot, Document->Material(It.Key() ? It.Key()->GetMaterial() : NULL));
		for (INT I = 0; I + 2 < Buffer.Indices.Num(); I += 3)
		{
			const INT A = Buffer.Indices(I), B = Buffer.Indices(I+1), C = Buffer.Indices(I+2);
			if ((UINT)A >= (UINT)Count || (UINT)B >= (UINT)Count || (UINT)C >= (UINT)Count) { bFailed = TRUE; return; }
			if (Outside(A) || Outside(B) || Outside(C)) continue;
			Indices.AddItem(A); Indices.AddItem(B); Indices.AddItem(C);
			FaceMaterials.AddItem(Slot);
		}
		++Slot;
	}
	ufbxw_mesh_set_triangles(Scene, Mesh, ufbxw_copy_int_array(Scene, Indices.GetData(), Indices.Num()));
	ufbxw_mesh_set_face_material(Scene, Mesh, ufbxw_copy_int_array(Scene, FaceMaterials.GetData(), FaceMaterials.Num()));
}
}
#endif
