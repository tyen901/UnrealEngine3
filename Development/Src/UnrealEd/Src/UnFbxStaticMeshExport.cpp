// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
#include "Engine.h"
#include "ExportMeshUtils.h"

#if WITH_FBX || UE3_RETAIL_TD
#include "EngineMaterialClasses.h"
#include "UnFbxAssetExport.h"
#include "UnFbxMeshDocument.h"
#include "UnFbxExportMaterial.h"
#if UE3_RETAIL_TD
#include "UnFbxRetailLevelScene.h"
#endif

namespace UnFbx
{
FVector GetExportMaterialColor(FColorMaterialInput& Input)
{
	FColor Color;
	if (UMaterialExpressionConstant* E = Cast<UMaterialExpressionConstant>(Input.Expression))
		Color = FColor(E->R);
	else if (UMaterialExpressionVectorParameter* E = Cast<UMaterialExpressionVectorParameter>(Input.Expression))
		Color = E->DefaultValue;
	else if (UMaterialExpressionConstant3Vector* E = Cast<UMaterialExpressionConstant3Vector>(Input.Expression))
		Color = FColor((BYTE)E->R, (BYTE)E->G, (BYTE)E->B);
	else if (UMaterialExpressionConstant4Vector* E = Cast<UMaterialExpressionConstant4Vector>(Input.Expression))
		Color = FColor((BYTE)E->R, (BYTE)E->G, (BYTE)E->B);
	else if (UMaterialExpressionConstant2Vector* E = Cast<UMaterialExpressionConstant2Vector>(Input.Expression))
		Color = FColor((BYTE)E->R, (BYTE)E->G, 0);
	else
		Color = FColor(Input.Constant.R / 128, Input.Constant.G / 128, Input.Constant.B / 128);
	return FVector(Color.R, Color.G, Color.B);
}

ufbxw_material FAssetDocument::Material(UMaterial* Material, const char* NumberedFallback)
{
	if (Material || !NumberedFallback)
	{
		if (const ufbxw_material* Existing = SharedMaterials.Find(Material)) return *Existing;
	}
	const bool Phong = Material && (Material->LightingModel == MLM_Phong ||
		Material->LightingModel == MLM_Custom || Material->LightingModel == MLM_SHPRT);
	const ufbxw_material Out = ufbxw_create_material(Scene, Phong ? UFBXW_MATERIAL_FBX_PHONG : UFBXW_MATERIAL_FBX_LAMBERT);
	if (Material)
	{
		ufbxw_set_name(Scene, Out.id, TCHAR_TO_UTF8(*Material->GetName()));
		ufbxw_set_vec3(Scene, Out.id, "DiffuseColor", ToWriteVector(GetExportMaterialColor(Material->DiffuseColor)));
		ufbxw_set_vec3(Scene, Out.id, "EmissiveColor", ToWriteVector(GetExportMaterialColor(Material->EmissiveColor)));
		ufbxw_set_real(Scene, Out.id, "TransparencyFactor", Material->Opacity.Constant);
		if (Phong)
		{
			ufbxw_set_vec3(Scene, Out.id, "SpecularColor", ToWriteVector(GetExportMaterialColor(Material->SpecularColor)));
			ufbxw_set_real(Scene, Out.id, "Shininess", Material->SpecularPower.Constant);
		}
	}
	else
	{
		const ufbxw_vec3 DefaultDiffuse = { 0.72, 0.72, 0.72 };
		ufbxw_set_name(Scene, Out.id, NumberedFallback ? NumberedFallback : "Fbx Default Material");
		ufbxw_set_vec3(Scene, Out.id, "DiffuseColor", DefaultDiffuse);
	}
	if (Material || !NumberedFallback) SharedMaterials.Set(Material, Out);
	return Out;
}

class FRenderMeshSource
{
public:
	FAssetDocument& Document;
	FStaticMeshRenderData& LOD;
	const INT Faces;
	FColorVertexBuffer* OverrideColors;
	const UStaticMeshComponent* Component;
	const TArray<UMaterialInterface*>* MaterialOrder;
	UBOOL bSectionSlots;
	TArray<DWORD> AuthoredMasks;

	FRenderMeshSource(FAssetDocument& Doc, FStaticMeshRenderData& In, INT FaceCount, FColorVertexBuffer* Override,
		const TArray<UMaterialInterface*>* Order, const UStaticMeshComponent* InComponent = NULL, UBOOL InSectionSlots = FALSE)
		: Document(Doc), LOD(In), Faces(FaceCount), OverrideColors(Override), Component(InComponent), MaterialOrder(Order), bSectionSlots(InSectionSlots) {}
	INT NumVertices() const { return bSectionSlots ? LOD.NumVertices : LOD.VertexBuffer.GetNumVertices(); }
	INT NumFaces() const { return Faces; }
	INT NumUVs() const { return LOD.VertexBuffer.GetNumTexCoords(); }
	INT NumSmoothingMasks() const { return bSectionSlots ? AuthoredMasks.Num() : LOD.RawTriangles.GetElementCount(); }
	UBOOL HasColors() const
	{
#if UE3_RETAIL_TD
		return NumVertices() != 0;
#else
		return (OverrideColors ? *OverrideColors : LOD.ColorVertexBuffer).GetNumVertices() != 0;
#endif
	}
	ufbxw_vec3 Position(INT I) const { return ToWriteVector(LOD.PositionVertexBuffer.VertexPosition(I)); }
	ufbxw_vec3 Normal(INT I) const
	{
		const FVector N = LOD.VertexBuffer.VertexTangentZ(I);
		return ToWriteVector(bSectionSlots ? N : N.SafeNormal());
	}
	ufbxw_vec2 UV(INT I, INT Channel) const
	{
		const FVector2D V = LOD.VertexBuffer.GetVertexUV(I, Channel);
		const ufbxw_vec2 Result = { V.X, V.Y };
		return Result;
	}
	ufbxw_vec4 Color(INT I) const
	{
#if UE3_RETAIL_TD
		const FLinearColor V = LOD.VertexBuffer.VertexColor(I).ReinterpretAsLinear();
#else
		const FColorVertexBuffer& Colors = OverrideColors ? *OverrideColors : LOD.ColorVertexBuffer;
		const FLinearColor V = (UINT)I < Colors.GetNumVertices()
			? Colors.VertexColor(I).ReinterpretAsLinear() : FLinearColor::White;
#endif
		const ufbxw_vec4 Result = { V.R, V.G, V.B, V.A };
		return Result;
	}
	bool FillTriangles(ufbxw_scene* Scene, ufbxw_node Node, int32_t* Indices, int32_t* FaceMaterials)
	{
		TArray<UMaterial*> Materials;
		if (MaterialOrder)
		{
			for (INT Slot = 0; Slot < MaterialOrder->Num(); ++Slot)
			{
				UMaterialInterface* Interface = (*MaterialOrder)(Slot);
				ufbxw_node_set_material(Scene, Node, Slot, Document.Material(Interface ? Interface->GetMaterial() : NULL));
			}
		}
		for (INT Section = 0; Section < LOD.Elements.Num(); ++Section)
		{
			const FStaticMeshElement& E = LOD.Elements(Section);
			INT Slot;
			if (bSectionSlots)
			{
				// UE3 sections can share a material, remain empty, or override different component slots.
				Slot = Section;
				const FString Name = FString::Printf(TEXT("Section_skin%02d"), Section);
				ufbxw_node_set_material(Scene, Node, Slot, Document.Material(NULL, TCHAR_TO_UTF8(*Name)));
			}
			else if (MaterialOrder)
			{
				Slot = MaterialOrder->FindItemIndex(E.Material);
				if (Slot == INDEX_NONE) return false;
			}
			else
			{
				UMaterialInterface* Interface = Component ? Component->GetMaterial(Section) : E.Material;
				UMaterial* Material = Interface ? Interface->GetMaterial() : NULL;
				Slot = Materials.FindItemIndex(Material);
				if (Slot == INDEX_NONE)
				{
					Slot = Materials.AddItem(Material);
					ufbxw_node_set_material(Scene, Node, Slot, Document.Material(Material));
				}
			}
			if (E.FirstIndex > (UINT)LOD.IndexBuffer.Indices.Num() ||
				E.NumTriangles > ((UINT)LOD.IndexBuffer.Indices.Num() - E.FirstIndex) / 3) return false;
			for (UINT Tri = 0; Tri < E.NumTriangles; ++Tri)
			{
				*FaceMaterials++ = Slot;
				for (UINT Corner = 0; Corner < 3; ++Corner)
				{
					const INT Index = LOD.IndexBuffer.Indices(E.FirstIndex + Tri*3 + Corner);
					if ((UINT)Index >= (UINT)NumVertices()) return false;
					*Indices++ = Index;
				}
			}
		}
		return true;
	}
	void FillSmoothingMasks(int32_t* Out)
	{
		if (bSectionSlots)
		{
			for (INT I = 0; I < AuthoredMasks.Num(); ++I) Out[I] = (int32_t)AuthoredMasks(I);
			return;
		}
		const FStaticMeshTriangle* Triangles = (const FStaticMeshTriangle*)LOD.RawTriangles.Lock(LOCK_READ_ONLY);
		for (INT I = 0; I < NumSmoothingMasks(); ++I) Out[I] = (int32_t)Triangles[I].SmoothingMask;
		LOD.RawTriangles.Unlock();
	}
};

static bool WriteArchive(void* User, uint64_t Offset, const void* Bytes, size_t Size)
{
	FArchive& Ar = *(FArchive*)User;
	if (Offset > MAXINT || Size > (uint64_t)MAXINT - Offset) return false;
	if (Ar.Tell() != (INT)Offset) Ar.Seek((INT)Offset);
	Ar.Serialize((void*)Bytes, (INT)Size);
	return !Ar.IsError();
}

UBOOL AddStaticGeometry(FAssetDocument& Document, UStaticMesh& Mesh, INT LODIndex, INT UVChannel,
	ufbxw_node ExistingNode, FColorVertexBuffer* OverrideColor, const TArray<UMaterialInterface*>* MaterialOrder, UBOOL bSectionSlots)
{
#if UE3_RETAIL_TD
	FStaticMeshRenderData* LOD = Mesh.LODModels.Num() ? &Mesh.LODModels(Clamp<INT>(LODIndex, 0, Mesh.LODModels.Num() - 1)) : NULL;
#else
	FStaticMeshRenderData* LOD = Mesh.GetLODForExport(LODIndex);
#endif
	if (!LOD) return FALSE;
	if (bSectionSlots && (LOD->NumVertices > LOD->PositionVertexBuffer.GetNumVertices() ||
		LOD->NumVertices > LOD->VertexBuffer.GetNumVertices()))
		return FALSE;
	QWORD FaceCount = 0;
	for (INT S = 0; S < LOD->Elements.Num(); ++S) FaceCount += LOD->Elements(S).NumTriangles;
	if (FaceCount > MAXINT / 3) return FALSE;
	FRenderMeshSource Source(Document, *LOD, (INT)FaceCount, OverrideColor, MaterialOrder, NULL, bSectionSlots);
#if UE3_RETAIL_TD
	if (bSectionSlots && !LOD->GetAuthoredSmoothingMasks(Source.AuthoredMasks))
	{
		warnf(NAME_Error, TEXT("Raw faces do not match the render triangles in %s LOD %i."), *Mesh.GetPathName(), LODIndex);
		return FALSE;
	}
#endif
	if (UVChannel != INDEX_NONE && Source.NumFaces() != Source.NumSmoothingMasks())
		appMsgf(AMT_OK, *LocalizeUnrealEd("StaticMeshEditor_LightmapExportFewerTriangles"));

	ufbxw_mesh Geometry;
	if (!Document.AddGeometry(TCHAR_TO_UTF8(*Mesh.GetName()), Source, UVChannel, ufbxw_null_node, &Geometry, NULL, ExistingNode, bSectionSlots))
		return FALSE;
#if UE3_RETAIL_TD
	if (bSectionSlots)
	{
		const ufbxw_vec3_buffer Tangents = ufbxw_create_vec3_buffer(Document.Scene, Source.NumVertices());
		const ufbxw_vec3_buffer Binormals = ufbxw_create_vec3_buffer(Document.Scene, Source.NumVertices());
		ufbxw_vec3* T = ufbxw_edit_vec3_buffer(Document.Scene, Tangents).data;
		ufbxw_vec3* B = ufbxw_edit_vec3_buffer(Document.Scene, Binormals).data;
		if (!T || !B) return FALSE;
		for (INT V = 0; V < Source.NumVertices(); ++V)
		{
			T[V] = ToWriteVector((FVector)LOD->VertexBuffer.VertexTangentX(V)); T[V].y *= -1;
			B[V] = ToWriteVector(-LOD->VertexBuffer.VertexTangentY(V)); B[V].y *= -1;
		}
		ufbxw_mesh_set_tangents(Document.Scene, Geometry, 0, Tangents, UFBXW_ATTRIBUTE_MAPPING_VERTEX);
		ufbxw_mesh_set_binormals(Document.Scene, Geometry, 0, Binormals, UFBXW_ATTRIBUTE_MAPPING_VERTEX);
		return !ufbxw_get_error(Document.Scene, NULL);
	}
#endif
	return TRUE;
}

#if UE3_RETAIL_TD
UBOOL ExportAuthoredStaticSources(UStaticMesh& Mesh, const FString& TextFilename, FOutputDevice& Out,
	INT Indent, FFeedbackContext& Warn)
{
	const FString Base = FString(TEXT("StaticMesh/")) + Mesh.GetPathName().Replace(TEXT(":"), TEXT("/")).Replace(TEXT("."), TEXT("/"));
	for (INT I = 0; I < Mesh.LODModels.Num(); ++I)
	{
		const FString Relative = I ? Base + FString::Printf(TEXT(".LOD%d.fbx"), I) : Base + TEXT(".fbx");
		const FString Target = FFilename(TextFilename).GetPath() * Relative;
		GFileManager->MakeDirectory(*FFilename(Target).GetPath(), TRUE);
		FAssetDocument Document;
		if (!AddStaticGeometry(Document, Mesh, I, INDEX_NONE, ufbxw_null_node, NULL, NULL, TRUE))
			return FALSE;
		FArchive* File = GFileManager->CreateFileWriter(*Target);
		if (!File) return FALSE;
		const UBOOL Saved = SaveDocument(Document, *File, Mesh.GetName(), Warn) && File->Close();
		delete File;
		if (!Saved) return FALSE;
		const FStaticMeshRenderData& LOD = Mesh.LODModels(I);
		Out.Logf(TEXT("%sCustomProperties StaticMeshLOD File=\"%s\" UVChannels=%u\r\n"),
			appSpc(Indent), *Relative, LOD.VertexBuffer.GetNumTexCoords());
		for (INT Slot = 0; Slot < LOD.Elements.Num(); ++Slot)
		{
			const FStaticMeshElement& E = LOD.Elements(Slot);
			const FString Material = E.Material ? FString::Printf(TEXT("%s'%s'"), *E.Material->GetClass()->GetPathName(),
				*E.Material->GetPathName()) : FString(TEXT("None"));
			FString Fragments;
			QWORD Faces = 0;
			for (INT I = 0; I < E.Fragments.Num(); ++I)
			{
				const FFragmentRange& Range = E.Fragments(I);
				if (Range.NumPrimitives < 0 ||
					(Range.NumPrimitives && QWORD(Range.BaseIndex) != QWORD(E.FirstIndex) + Faces * 3))
					return FALSE;
				Faces += Range.NumPrimitives;
				if (I) Fragments += TEXT(",");
				Fragments += appItoa(Range.NumPrimitives);
			}
			if (E.Fragments.Num() && Faces != E.NumTriangles) return FALSE;
			if (!E.Fragments.Num()) Fragments = appItoa(E.NumTriangles);
			Out.Logf(TEXT("%sCustomProperties StaticMeshSection Material=\"%s\" Override=%i Triangles=%u Collision=%i OldCollision=%i Shadow=%i Fragments=\"%s\"\r\n"),
				appSpc(Indent), *Material, E.MaterialIndex, E.NumTriangles,
				(INT)!!E.EnableCollision, (INT)!!E.OldEnableCollision, (INT)!!E.bEnableShadowCasting, *Fragments);
		}
	}
	return TRUE;
}

UBOOL AddRetailLevelStaticMesh(FAssetDocument& Document, UStaticMeshComponent& Component, ufbxw_node Node)
{
	UStaticMesh& Mesh = *Component.StaticMesh;
	FStaticMeshRenderData& LOD = Mesh.LODModels(0);
	QWORD FaceCount = 0;
	for (INT Index = 0; Index < LOD.Elements.Num(); ++Index)
		FaceCount += LOD.Elements(Index).NumTriangles;
	if (!FaceCount)
		return TRUE;
	if (FaceCount > MAXINT / 3)
		return FALSE;

	FRenderMeshSource Source(Document, LOD, (INT)FaceCount, NULL, NULL, &Component);
	ufbxw_mesh Geometry;
	if (!Document.AddGeometry(TCHAR_TO_UTF8(*Mesh.GetName()), Source, INDEX_NONE,
		ufbxw_null_node, &Geometry, NULL, Node))
	{
		return FALSE;
	}
	for (INT Channel = 0; Channel < Source.NumUVs(); ++Channel)
	{
		const char* UVName = Channel == Mesh.LightMapCoordinateIndex ? "LightMapUVs" : "TextureUVs";
		ufbxw_mesh_set_attribute_name(Document.Scene, Geometry, UFBXW_MESH_ATTRIBUTE_UV, Channel, UVName);
	}
	return TRUE;
}
#endif

UBOOL WriteStaticMesh(FArchive& Destination, UStaticMesh& Mesh, INT LODIndex, INT UVChannel, FFeedbackContext& Warn)
{
	FAssetDocument Document;
	if (!AddStaticGeometry(Document, Mesh, LODIndex, UVChannel))
	{
		Warn.Logf(NAME_Error, TEXT("Could not export %s LOD %d (UV channel %d)"), *Mesh.GetName(), LODIndex, UVChannel);
		return FALSE;
	}
	return SaveDocument(Document, Destination, Mesh.GetName(), Warn);
}

UBOOL SaveDocument(FMeshDocument& Document, FArchive& Destination, const FString& Name, FFeedbackContext& Warn)
{
	ufbxw_write_stream Stream = {};
	Stream.write_fn = WriteArchive;
	Stream.user = &Destination;
	ufbxw_error Error = {};
	if (!Document.Save(Stream, Error))
	{
		Warn.Logf(NAME_Error, TEXT("Could not write %s: %s"), *Name, UTF8_TO_TCHAR(Error.description));
		return FALSE;
	}
	return TRUE;
}
}
#endif

namespace ExportMeshUtils
{
	UBOOL ExportSingleLightmapModelFBX (UStaticMesh* InStaticMesh, FFilename& InFilename, const INT InLODIndex)
	{
		check(InStaticMesh && InLODIndex >= 0 && InLODIndex < InStaticMesh->LODModels.Num());
#if WITH_FBX
		FBufferArchive Bytes;
		return !UnFbx::WriteStaticMesh(Bytes, *InStaticMesh, InLODIndex, InStaticMesh->LightMapCoordinateIndex, *GWarn)
			|| !appSaveArrayToFile(Bytes, *InFilename);
#else
		return TRUE;
#endif
	}
}
