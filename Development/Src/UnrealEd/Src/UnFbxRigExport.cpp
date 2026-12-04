// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
#include "Engine.h"

#if WITH_FBX
#include "EngineMaterialClasses.h"
#include "UnFbxExportMaterial.h"
#include "UnFbxRigDocument.h"
#include "UnFbxRigExport.h"
#include "UnFbxAssetExport.h"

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
			ToWriteVector(Bone.BonePos.Position), ToWriteVector(Bone.BonePos.Orientation.Euler())));
	}
	return !ufbxw_get_error(Document.Scene, NULL);
}

struct FSkinMeshSource
{
	FAssetDocument& Document;
	const USkeletalMesh& Asset;
	const FStaticLODModel& LOD;
	TArray<FSoftSkinVertex> Vertices;
	TArray<DWORD> Indices;
	INT Faces;

	FSkinMeshSource(FAssetDocument& Doc, const USkeletalMesh& In)
		: Document(Doc), Asset(In), LOD(In.LODModels(0)), Faces(0)
	{
		LOD.GetVertices(Vertices);
		LOD.MultiSizeIndexContainer.GetIndexBuffer(Indices);
		QWORD Count = 0;
		for (INT I = 0; I < LOD.Sections.Num(); ++I) Count += LOD.Sections(I).NumTriangles;
		if (Count <= MAXINT / 3) Faces = (INT)Count;
	}
	INT NumVertices() const { return Vertices.Num(); }
	INT NumFaces() const { return Faces; }
	INT NumUVs() const { return LOD.NumTexCoords; }
	INT NumSmoothingMasks() const { return 0; }
	void FillSmoothingMasks(int32_t*) const { checkNoEntry(); }
	bool HasColors() const { return true; }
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
			if (Section.BaseIndex > (UINT)Indices.Num() ||
				Section.NumTriangles > ((UINT)Indices.Num() - Section.BaseIndex) / 3 ||
				Section.MaterialIndex >= Asset.Materials.Num()) return false;
			for (UINT Tri = 0; Tri < Section.NumTriangles; ++Tri)
			{
				*MaterialSlots++ = Section.MaterialIndex;
				for (UINT K = 0; K < 3; ++K)
				{
					const DWORD V = Indices(Section.BaseIndex + Tri*3 + K);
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

UBOOL AddSkinnedGeometry(FAssetDocument& Document, const USkeletalMesh& Mesh, ufbxw_node Parent, const TArray<ufbxw_node>& Bones)
{
#if UDK
	if (Mesh.GetOutermost()->PackageFlags & PKG_NoExportAllowed)
	{
		warnf(NAME_Warning, TEXT("Source data missing for '%s'"), *Mesh.GetName());
		return FALSE;
	}
#endif
	if (!Mesh.LODModels.Num()) return FALSE;
	FSkinMeshSource Source(Document, Mesh);
	if ((UINT)Source.Vertices.Num() != Source.LOD.NumVertices || !Source.NumFaces()) return FALSE;
	const FString Name = Mesh.GetName();
	ufbxw_mesh Geometry = {};
	ufbxw_node Node = {};
	if (!Document.AddGeometry(TCHAR_TO_UTF8(*Name), Source, INDEX_NONE, Parent, &Geometry, &Node)) return FALSE;
	if (!Bones.Num()) return TRUE;

	TArray<FClusterWeights> Weights;
	Weights.AddZeroed(Bones.Num());
	INT Vertex = 0;
	for (INT C = 0; C < Source.LOD.Chunks.Num(); ++C)
	{
		const FSkelMeshChunk& Chunk = Source.LOD.Chunks(C);
		if (Chunk.NumRigidVertices != Chunk.RigidVertices.Num() || Chunk.NumSoftVertices != Chunk.SoftVertices.Num()) return FALSE;
		for (INT R = 0; R < Chunk.NumRigidVertices; ++R, ++Vertex)
		{
			const BYTE Local = Chunk.RigidVertices(R).Bone;
			if (Local >= Chunk.BoneMap.Num() || Chunk.BoneMap(Local) >= Bones.Num()) return FALSE;
			Weights(Chunk.BoneMap(Local)).Add(Vertex, 1.0);
		}
		for (INT V = 0; V < Chunk.NumSoftVertices; ++V, ++Vertex)
		{
			const FSoftSkinVertex& Soft = Chunk.SoftVertices(V);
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
	ufbxw_bind_pose_add_node(Scene, Pose, Parent, ufbxw_node_get_global_transform(Scene, Parent));
	const ufbxw_matrix MeshWorld = ufbxw_node_get_global_transform(Scene, Node);
	const ufbx_matrix MeshBind = Affine(MeshWorld);
	for (INT I = 0; I < Bones.Num(); ++I)
	{
		FClusterWeights& W = Weights(I);
		AddCluster(Scene, Skin, Pose, Bones(I), MeshBind, W.Vertices.GetTypedData(), W.Weights.GetTypedData(), W.Weights.Num());
	}
	ufbxw_bind_pose_add_node(Scene, Pose, Node, MeshWorld);
	return !ufbxw_get_error(Scene, NULL);
}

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
