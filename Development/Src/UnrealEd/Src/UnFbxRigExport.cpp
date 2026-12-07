// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
#include "Engine.h"

#if WITH_FBX || UE3_RETAIL_TD
#include "EngineAnimClasses.h"
#include "EngineMaterialClasses.h"
#include "UnFbxExportMaterial.h"
#include "UnFbxRigDocument.h"
#include "UnFbxRigExport.h"
#include "UnFbxAssetExport.h"
#include "UnFbxMorphShape.h"

namespace UnFbx
{
UBOOL AddSkeleton(FMeshDocument& Document, const USkeletalMesh& Mesh, ufbxw_node Parent, TArray<ufbxw_node>& Bones)
{
	Bones.Reserve(Mesh.RefSkeleton.Num());
	for (INT I = 0; I < Mesh.RefSkeleton.Num(); ++I)
	{
		const FMeshBone& Bone = Mesh.RefSkeleton(I);
		if (I && (UINT)Bone.ParentIndex >= (UINT)I) return FALSE;
		const FString Name = Bone.Name.ToString();
		Bones.AddItem(AddBone(Document.Scene, I ? Bones(Bone.ParentIndex) : Parent, I == 0, TCHAR_TO_UTF8(*Name),
			ToWriteVector(Bone.BonePos.Position), ToWriteVector(FQuat(Bone.BonePos.Orientation).Euler())));
	}
	return !ufbxw_get_error(Document.Scene, NULL);
}

struct FSkinMeshSource
{
	FAssetDocument& Document;
	const USkeletalMesh& Asset;
	const FStaticLODModel& LOD;
	TArray<FSoftSkinVertex> Vertices;
	const FRawStaticIndexBuffer16or32Interface* Indices;
	INT Faces;
	bool bGPU;

	FSkinMeshSource(FAssetDocument& Doc, const USkeletalMesh& In, INT LodIndex)
		: Document(Doc), Asset(In), LOD(In.LODModels(LodIndex)),
		  Indices(LOD.MultiSizeIndexContainer.IsIndexBufferValid() ? LOD.MultiSizeIndexContainer.GetIndexBuffer() : NULL),
		  Faces(0), bGPU(false)
	{
		for (INT I = 0; I < LOD.Chunks.Num(); ++I)
		{
			const FSkelMeshChunk& Chunk = LOD.Chunks(I);
			bGPU |= Chunk.RigidVertices.Num() != Chunk.NumRigidVertices || Chunk.SoftVertices.Num() != Chunk.NumSoftVertices;
		}
		if (bGPU)
		{
			const FSkeletalMeshVertexBuffer& GPU = LOD.VertexBufferGPUSkin;
			if (!LOD.NumVertices || GPU.GetNumVertices() != LOD.NumVertices || !GPU.GetVertexPtr(0) ||
				!LOD.NumTexCoords || LOD.NumTexCoords > MAX_TEXCOORDS || LOD.NumTexCoords > GPU.GetNumTexCoords())
				return;
			Vertices.AddZeroed(LOD.NumVertices);
			for (UINT I = 0; I < LOD.NumVertices; ++I)
			{
				FSoftSkinVertex& V = Vertices(I);
				const FGPUSkinVertexBase& Src = *GPU.GetVertexPtr(I);
				V.Position = GPU.GetVertexPosition(I);
				V.TangentX = Src.TangentX;
				V.TangentZ = Src.TangentZ;
				V.TangentY = ((FVector)V.TangentZ ^ (FVector)V.TangentX) * (Src.TangentZ.Vector.W < 128 ? -1.f : 1.f);
				for (UINT UV = 0; UV < LOD.NumTexCoords; ++UV) V.UVs[UV] = GPU.GetVertexUV(I, UV);
				appMemcpy(V.InfluenceBones, Src.InfluenceBones, sizeof(V.InfluenceBones));
				appMemcpy(V.InfluenceWeights, Src.InfluenceWeights, sizeof(V.InfluenceWeights));
			}
		}
		else LOD.GetVertices(Vertices);
		QWORD Count = 0;
		for (INT I = 0; I < LOD.Sections.Num(); ++I) Count += LOD.Sections(I).NumTriangles;
		if (Count <= MAXINT / 3) Faces = (INT)Count;
	}
	INT NumVertices() const { return Vertices.Num(); }
	INT NumFaces() const { return Faces; }
	INT NumUVs() const { return LOD.NumTexCoords; }
	INT NumSmoothingMasks() const { return 0; }
	void FillSmoothingMasks(int32_t*) const { checkNoEntry(); }
	bool HasColors() const { return !bGPU; }
	ufbxw_vec3 Position(INT I) const { return ToWriteVector(Vertices(I).Position); }
	ufbxw_vec3 Normal(INT I) const { return ToWriteVector((FVector)Vertices(I).TangentZ); }
	ufbxw_vec2 UV(INT I, INT Channel) const
	{
		const FVector2D V = Vertices(I).UVs[Channel];
		const ufbxw_vec2 Result = { V.X, V.Y };
		return Result;
	}
	ufbxw_vec4 Color(INT I) const
	{
		const FLinearColor C = Vertices(I).Color.ReinterpretAsLinear();
		const ufbxw_vec4 Result = { C.R, C.G, C.B, C.A };
		return Result;
	}
	bool FillTriangles(ufbxw_scene* Scene, ufbxw_node Node, int32_t* Out, int32_t* MaterialSlots)
	{
		if (!Indices) return false;
		const UINT NumIndices = Indices->Num();
		TArray<UMaterial*> Seen;
		for (INT I = 0; I < Asset.Materials.Num(); ++I)
		{
			UMaterialInterface* Interface = Asset.Materials(I);
			UMaterial* Mat = Interface ? Interface->GetMaterial() : NULL;
			const FString DefaultName = FString::Printf(TEXT("Fbx Default Material %d"), I);
			ufbxw_node_set_material(Scene, Node, I, Document.Material(Seen.ContainsItem(Mat) ? NULL : Mat,
				TCHAR_TO_UTF8(*DefaultName)));
			Seen.AddItem(Mat);
		}
		for (INT I = 0; I < LOD.Sections.Num(); ++I)
		{
			const FSkelMeshSection& Section = LOD.Sections(I);
			if (Section.BaseIndex > NumIndices ||
				Section.NumTriangles > (NumIndices - Section.BaseIndex) / 3 ||
				Section.MaterialIndex >= Asset.Materials.Num()) return false;
			for (UINT Tri = 0; Tri < Section.NumTriangles; ++Tri)
			{
				*MaterialSlots++ = Section.MaterialIndex;
				for (UINT K = 0; K < 3; ++K)
				{
					const DWORD V = Indices->Get(Section.BaseIndex + Tri*3 + K);
					if (V >= (DWORD)Vertices.Num()) return false;
					*Out++ = V;
				}
			}
		}
		return true;
	}
};

struct FClusterWeights
{
	TArray<INT> Vertices;
	TArray<double> Weights;
	void Add(INT Vertex, double Weight)
	{
		Vertices.AddItem(Vertex);
		Weights.AddItem(Weight);
	}
};

static UBOOL WriteSkin(FAssetDocument& Document, const USkeletalMesh& Mesh, INT LodIndex,
	ufbxw_node Parent, const TArray<ufbxw_node>& Bones, ufbxw_mesh* Written = NULL)
{
#if UDK
	if (Mesh.GetOutermost()->PackageFlags & PKG_NoExportAllowed)
	{
		warnf(NAME_Warning, TEXT("Source data missing for '%s'"), *Mesh.GetName());
		return FALSE;
	}
#endif
	if (!Mesh.LODModels.IsValidIndex(LodIndex)) return FALSE;
	FSkinMeshSource Source(Document, Mesh, LodIndex);
	if ((UINT)Source.Vertices.Num() != Source.LOD.NumVertices || !Source.NumFaces()) return FALSE;
	const FString Name = Mesh.GetName();
	ufbxw_mesh Geometry = {};
	ufbxw_node Node = {};
	if (!Document.AddGeometry(TCHAR_TO_UTF8(*Name), Source, INDEX_NONE, Parent, &Geometry, &Node)) return FALSE;
	if (Written)
	{
		for (INT UV = 0; UV < Source.NumUVs(); ++UV)
		{
			const FString Set = FString::Printf(TEXT("UVChannel_%d"), UV+1);
			ufbxw_mesh_set_attribute_name(Document.Scene, Geometry, UFBXW_MESH_ATTRIBUTE_UV, UV, TCHAR_TO_UTF8(*Set));
		}
		const ufbxw_vec3_buffer Tangents = ufbxw_create_vec3_buffer(Document.Scene, Source.NumVertices());
		const ufbxw_vec3_buffer Binormals = ufbxw_create_vec3_buffer(Document.Scene, Source.NumVertices());
		ufbxw_vec3* T = ufbxw_edit_vec3_buffer(Document.Scene, Tangents).data;
		ufbxw_vec3* B = ufbxw_edit_vec3_buffer(Document.Scene, Binormals).data;
		if (!T || !B) return FALSE;
		for (INT V = 0; V < Source.NumVertices(); ++V)
		{
			T[V] = ToWriteVector((FVector)Source.Vertices(V).TangentX); T[V].y *= -1;
			B[V] = ToWriteVector(-(FVector)Source.Vertices(V).TangentY); B[V].y *= -1;
		}
		ufbxw_mesh_set_tangents(Document.Scene, Geometry, 0, Tangents, UFBXW_ATTRIBUTE_MAPPING_VERTEX);
		ufbxw_mesh_set_binormals(Document.Scene, Geometry, 0, Binormals, UFBXW_ATTRIBUTE_MAPPING_VERTEX);
	}
	if (!Bones.Num()) return TRUE;

	TArray<FClusterWeights> Weights;
	Weights.AddZeroed(Bones.Num());
	INT Vertex = 0;
	for (INT C = 0; C < Source.LOD.Chunks.Num(); ++C)
	{
		const FSkelMeshChunk& Chunk = Source.LOD.Chunks(C);
		if (Chunk.BaseVertexIndex != (UINT)Vertex || Chunk.NumRigidVertices < 0 || Chunk.NumSoftVertices < 0 ||
			UINT(Chunk.NumRigidVertices) + UINT(Chunk.NumSoftVertices) > UINT(Source.NumVertices() - Vertex))
			return FALSE;
		for (INT V = 0; V < Chunk.NumRigidVertices + Chunk.NumSoftVertices; ++V, ++Vertex)
		{
			const FSoftSkinVertex& Soft = Source.Vertices(Vertex);
			for (INT I = 0; I < MAX_INFLUENCES; ++I)
			{
				if (!Soft.InfluenceWeights[I]) continue;
				const BYTE Local = Soft.InfluenceBones[I];
				if (Local >= Chunk.BoneMap.Num() || Chunk.BoneMap(Local) >= Bones.Num()) return FALSE;
				Weights(Chunk.BoneMap(Local)).Add(Vertex, Soft.InfluenceWeights[I] / 255.f);
			}
		}
	}
	if (Vertex != Source.NumVertices()) return FALSE;
	ufbxw_scene* Scene = Document.Scene;
	const ufbxw_skin_deformer Skin = ufbxw_create_skin_deformer(Scene, Geometry);
	const ufbxw_bind_pose Pose = ufbxw_create_bind_pose(Scene);
	ufbxw_set_name(Scene, Pose.id, TCHAR_TO_UTF8(*Name));
	ufbxw_skin_deformer_set_skinning_type(Scene, Skin, UFBXW_SKINNING_TYPE_LINEAR);
	ufbxw_skin_deformer_set_bind_pose(Scene, Skin, Pose);
	if (Parent.id) ufbxw_bind_pose_add_node(Scene, Pose, Parent, ufbxw_node_get_global_transform(Scene, Parent));
	const ufbxw_matrix MeshWorld = ufbxw_node_get_global_transform(Scene, Node);
	const ufbx_matrix MeshBind = Affine(MeshWorld);
	for (INT I = 0; I < Bones.Num(); ++I)
	{
		FClusterWeights& W = Weights(I);
		AddCluster(Scene, Skin, Pose, Bones(I), MeshBind, W.Vertices.GetTypedData(), W.Weights.GetTypedData(), W.Weights.Num());
	}
	ufbxw_bind_pose_add_node(Scene, Pose, Node, MeshWorld);
	if (Written) *Written = Geometry;
	return !ufbxw_get_error(Scene, NULL);
}

UBOOL AddSkinnedGeometry(FAssetDocument& Document, const USkeletalMesh& Mesh, ufbxw_node Parent, const TArray<ufbxw_node>& Bones)
{
	return WriteSkin(Document, Mesh, 0, Parent, Bones);
}

#if UE3_RETAIL_TD
static UBOOL WriteMorphSet(ufbxw_scene* Scene, ufbxw_mesh Mesh, UMorphTargetSet& Set, INT LodIndex, UINT VertexCount)
{
	const ufbxw_blend_deformer Deformer = ufbxw_create_blend_deformer(Scene, Mesh);
	ufbxw_set_name(Scene, Deformer.id, TCHAR_TO_UTF8(*Set.GetPathName()));
	for (INT I = 0; I < Set.Targets.Num(); ++I)
	{
		UMorphTarget* Target = Set.Targets(I);
		if (!Target) return FALSE;
		if (!Target->MorphLODModels.IsValidIndex(LodIndex)) continue;
		const FMorphTargetLODModel& Lod = Target->MorphLODModels(LodIndex);
		struct FOffsets
		{
			const FMorphTargetLODModel& Model;
			unsigned Count() const { return Model.Vertices.Num(); }
			unsigned Index(unsigned I) const { return Model.Vertices(I).SourceIdx; }
			ufbxw_vec3 Position(unsigned I) const { return ToWriteVector(Model.Vertices(I).PositionDelta); }
			ufbxw_vec3 Normal(unsigned I) const { return ToWriteVector((FVector)Model.Vertices(I).TangentZDelta); }
		} Source = { Lod };
		if (!WriteMorphShape(Scene, Deformer, TCHAR_TO_UTF8(*Target->GetName()), VertexCount, Lod.NumBaseMeshVerts, Source)) return FALSE;
	}
	return !ufbxw_get_error(Scene, NULL);
}

UBOOL FAuthoredSkeletalSources::Write(USkeletalMesh& Mesh, const FString& Filename, FFeedbackContext& Warn)
{
	if (!bIndexed)
	{
		for (TObjectIterator<UMorphTargetSet> It; It; ++It)
			if (It->BaseSkelMesh && It->Targets.Num()) Sets.Add(It->BaseSkelMesh, *It);
		bIndexed = TRUE;
	}
	TArray<UMorphTargetSet*> Morphs;
	Sets.MultiFind(&Mesh, Morphs);
	GFileManager->MakeDirectory(*FFilename(Filename).GetPath(), TRUE);
	for (INT L = 0; L < Mesh.LODModels.Num(); ++L)
	{
		FAssetDocument Doc;
		TArray<ufbxw_node> Bones;
		ufbxw_mesh Geometry = {};
		if (!Doc.Scene || !AddSkeleton(Doc, Mesh, ufbxw_null_node, Bones)) return FALSE;
		for (INT B = 0; B < Bones.Num(); ++B)
		{
			const FMeshBone& Bone = Mesh.RefSkeleton(B);
			const FQuat Q = Bone.BonePos.Orientation;
			const ufbxw_quat Rotation = { -Q.X, Q.Y, -Q.Z, Q.W };
			ufbxw_node_set_rotation_quat(Doc.Scene, Bones(B), Rotation, UFBXW_ROTATION_ORDER_XYZ);
			ufbxw_add_int(Doc.Scene, Bones(B).id, "UE3_BoneIndex", UFBXW_PROP_TYPE_INT, B);
			ufbxw_add_int(Doc.Scene, Bones(B).id, "UE3_BoneFlags", UFBXW_PROP_TYPE_INT, Bone.Flags);
			ufbxw_add_int(Doc.Scene, Bones(B).id, "UE3_BoneColor", UFBXW_PROP_TYPE_INT, Bone.BoneColor.DWColor());
		}
		if (!WriteSkin(Doc, Mesh, L, ufbxw_null_node, Bones, &Geometry)) return FALSE;
		for (INT I = 0; I < Morphs.Num(); ++I)
			if (!WriteMorphSet(Doc.Scene, Geometry, *Morphs(I), L, Mesh.LODModels(L).NumVertices)) return FALSE;
		const FString File = SkeletalLODFile(Filename, L);
		TScopedPointer<FArchive> Out(GFileManager->CreateFileWriter(*File));
		if (!Out || !SaveDocument(Doc, *Out, Mesh.GetName(), Warn) || !Out->Close()) return FALSE;
	}
	return Mesh.LODModels.Num() > 0;
}
#endif

UBOOL WriteSkeletalMesh(FArchive& Destination, const USkeletalMesh& Mesh, FFeedbackContext& Warn)
{

	FAssetDocument Document;
	if (!Document.Scene) return FALSE;
	const FString Name = Mesh.GetName();
	const ufbxw_node Parent = ufbxw_create_node(Document.Scene);
	ufbxw_set_name(Document.Scene, Parent.id, TCHAR_TO_UTF8(*Name));
	TArray<ufbxw_node> Bones;
	if (!AddSkeleton(Document, Mesh, Parent, Bones) || !AddSkinnedGeometry(Document, Mesh, Parent, Bones))
	{
		Warn.Logf(NAME_Error, TEXT("Could not export skeletal mesh %s"), *Name);
		return FALSE;
	}
	return SaveDocument(Document, Destination, Name, Warn);
}
}
#endif
