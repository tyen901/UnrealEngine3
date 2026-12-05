/*
* Copyright 2009 Autodesk, Inc.  All Rights Reserved.
*
* Permission to use, copy, modify, and distribute this software in object
* code form for any purpose and without fee is hereby granted, provided
* that the above copyright notice appears in all copies and that both
* that copyright notice and the limited warranty and restricted rights
* notice below appear in all supporting documentation.
*
* AUTODESK PROVIDES THIS PROGRAM "AS IS" AND WITH ALL FAULTS.
* AUTODESK SPECIFICALLY DISCLAIMS ANY AND ALL WARRANTIES, WHETHER EXPRESS
* OR IMPLIED, INCLUDING WITHOUT LIMITATION THE IMPLIED WARRANTY
* OF MERCHANTABILITY OR FITNESS FOR A PARTICULAR USE OR NON-INFRINGEMENT
* OF THIRD PARTY RIGHTS.  AUTODESK DOES NOT WARRANT THAT THE OPERATION
* OF THE PROGRAM WILL BE UNINTERRUPTED OR ERROR FREE.
*
* In no event shall Autodesk, Inc. be liable for any direct, indirect,
* incidental, special, exemplary, or consequential damages (including,
* but not limited to, procurement of substitute goods or services;
* loss of use, data, or profits; or business interruption) however caused
* and on any theory of liability, whether in contract, strict liability,
* or tort (including negligence or otherwise) arising in any way out
* of such code.
*
* This software is provided to the U.S. Government with the same rights
* and restrictions as described herein.
*/

/*=============================================================================
	Static mesh creation from FBX data.
	Largely based on UnStaticMeshEdit.cpp
=============================================================================*/

#include "UnrealEd.h"

#if WITH_FBX

#include "Factories.h"
#include "EngineMaterialClasses.h"
#include "EnginePhysicsClasses.h"
#include "BSPOps.h"
#include "UnFbxSource.h"
#include "UnFbxStaticGeometry.h"
#include "UnFbxStaticImport.h"
#include "UnFbxSourceData.h"

struct ExistingStaticMeshData;
extern ExistingStaticMeshData* SaveExistingStaticMeshData(UStaticMesh* ExistingMesh);
extern void RestoreExistingMeshData(ExistingStaticMeshData* Existing, UStaticMesh* NewMesh);
extern void AddConvexGeomFromVertices(const TArray<FVector>& Vertices, FKAggregateGeom* AggGeom, const TCHAR* Name);
extern void AddSphereGeomFromVerts(const TArray<FVector>& Vertices, FKAggregateGeom* AggGeom, const TCHAR* Name);
extern void AddBoxGeomFromTris(const TArray<FPoly>& Triangles, FKAggregateGeom* AggGeom, const TCHAR* Name);
extern void DecomposeUCXMesh(const TArray<FVector>& Vertices, const TArray<INT>& Indices, FKAggregateGeom& AggGeom);

namespace UnFbx
{
namespace
{
enum class ECollisionModel { None, Convex, Box, Sphere };

ECollisionModel CollisionType(const ufbx_node& Node)
{
	const char* Name = Node.name.data;
	if (strncmp(Name, "UCX", 3) == 0 || strncmp(Name, "MCDCX", 5) == 0)
	{
		return ECollisionModel::Convex;
	}
	if (strncmp(Name, "UBX", 3) == 0)
	{
		return ECollisionModel::Box;
	}
	if (strncmp(Name, "USP", 3) == 0)
	{
		return ECollisionModel::Sphere;
	}
	return ECollisionModel::None;
}

void CollectMeshes(const ufbx_node& Node, TArray<const ufbx_node*>& Render, TArray<const ufbx_node*>& Collision)
{
	if (Node.mesh != NULL)
	{
		(CollisionType(Node) == ECollisionModel::None ? Render : Collision).AddItem(&Node);
	}
	for (size_t Index = 0; Index < Node.children.count; ++Index)
	{
		CollectMeshes(*Node.children.data[Index], Render, Collision);
	}
}

UBOOL MatchesCollision(const FString& RawRenderName, const ufbx_node& Collision)
{
	const FString Name(UTF8_TO_TCHAR(Collision.name.data));
	const INT First = Name.InStr(TEXT("_"));
	if (First == INDEX_NONE || First + 1 == Name.Len())
	{
		return FALSE;
	}
	if (RawRenderName == Name.Mid(First + 1))
	{
		return TRUE;
	}
	const INT Last = Name.InStr(TEXT("_"), TRUE);
	return Last > First && RawRenderName == Name.Mid(First + 1, Last - First - 1);
}

UBOOL AddCollision(UStaticMesh& Asset, const ufbx_node& Node, const UFbxImportUI& Options)
{
	const ECollisionModel Kind = CollisionType(Node);
	const ufbx_mesh& Mesh = *Node.mesh;
	if (Mesh.num_vertices == 0 || Mesh.num_vertices > MAXINT || Mesh.num_triangles > MAXINT / 3 ||
		Mesh.max_face_triangles > MAXINT / 3)
	{
		return FALSE;
	}
	TArray<FVector> Positions;
	for (size_t Vertex = 0; Vertex < Mesh.num_vertices; ++Vertex)
	{
		const ufbx_vec3 P = ufbx_transform_position(&Node.geometry_to_world, Mesh.vertices.data[Vertex]);
		Positions.AddItem(FVector(FLOAT(P.x), -FLOAT(P.y), FLOAT(P.z)));
	}
	TArray<INT> Indices;
	TArray<uint32_t> Corners;
	Corners.Add(INT(Mesh.max_face_triangles * 3));
	if (Kind == ECollisionModel::Box ||
		(Kind == ECollisionModel::Convex && !Options.bOneConvexHullPerUCX))
	{
		if (Mesh.num_triangles == 0)
		{
			return FALSE;
		}
		for (size_t Face = 0; Face < Mesh.faces.count; ++Face)
		{
			const ufbx_face Polygon = Mesh.faces.data[Face];
			if (Polygon.num_indices < 3)
			{
				continue;
			}
			const uint32_t Count = ufbx_triangulate_face(&Corners(0), Corners.Num(), &Mesh, Polygon);
			for (uint32_t Index = 0; Index < Count * 3; ++Index)
			{
				Indices.AddItem(INT(Mesh.vertex_indices.data[Corners(Index)]));
			}
		}
	}
	if (Asset.BodySetup == NULL)
	{
		Asset.BodySetup = ConstructObject<URB_BodySetup>(URB_BodySetup::StaticClass(), &Asset);
	}
	FKAggregateGeom& Agg = Asset.BodySetup->AggGeom;
	const FString Name = MakeImportName(Node.name.data);
	switch (Kind)
	{
	case ECollisionModel::Convex:
		if (Options.bOneConvexHullPerUCX)
		{
			const INT PreviousCount = Agg.ConvexElems.Num();
			AddConvexGeomFromVertices(Positions, &Agg, *Name);
			if (PreviousCount != 0 && Agg.ConvexElems.Num() > PreviousCount)
			{
				const FKConvexElem& Last = Agg.ConvexElems.Last();
				for (INT Index = 0; Index + 1 < Agg.ConvexElems.Num(); ++Index)
				{
					if (Agg.ConvexElems(Index).VertexData == Last.VertexData)
					{
						Agg.ConvexElems.Remove(Agg.ConvexElems.Num() - 1);
						break;
					}
				}
			}
		}
		else
		{
			DecomposeUCXMesh(Positions, Indices, Agg);
		}
		return TRUE;
	case ECollisionModel::Box:
	{
		TArray<FPoly> Polys;
		for (INT Index = 0; Index < Indices.Num(); Index += 3)
		{
			FPoly* Poly = new(Polys) FPoly;
			Poly->Init();
			Poly->Vertices.AddItem(Positions(Indices(Index + 2)));
			Poly->Vertices.AddItem(Positions(Indices(Index + 1)));
			Poly->Vertices.AddItem(Positions(Indices(Index)));
			Poly->iLink = Index / 3;
			Poly->CalcNormal(1);
		}
		const INT PreviousCount = Agg.BoxElems.Num();
		AddBoxGeomFromTris(Polys, &Agg, *Name);
		if (PreviousCount != 0 && Agg.BoxElems.Num() > PreviousCount)
		{
			const FKBoxElem& Last = Agg.BoxElems.Last();
			for (INT Index = 0; Index + 1 < Agg.BoxElems.Num(); ++Index)
			{
				const FKBoxElem& Curr = Agg.BoxElems(Index);
				if (Curr.TM == Last.TM && Curr.X == Last.X && Curr.Y == Last.Y && Curr.Z == Last.Z)
				{
					Agg.BoxElems.Remove(Agg.BoxElems.Num() - 1);
					break;
				}
			}
		}
		return TRUE;
	}
	case ECollisionModel::Sphere:
	{
		const INT PreviousCount = Agg.SphereElems.Num();
		AddSphereGeomFromVerts(Positions, &Agg, *Name);
		if (PreviousCount != 0 && Agg.SphereElems.Num() > PreviousCount)
		{
			const FKSphereElem& Last = Agg.SphereElems.Last();
			for (INT Index = 0; Index + 1 < Agg.SphereElems.Num(); ++Index)
			{
				const FKSphereElem& Curr = Agg.SphereElems(Index);
				if (Curr.TM == Last.TM && Curr.Radius == Last.Radius)
				{
					Agg.SphereElems.Remove(Agg.SphereElems.Num() - 1);
					break;
				}
			}
		}
		return TRUE;
	}
	default:
		return FALSE;
	}
}

UBOOL ReadMaterialOrder(const FString& Name, INT& Order, INT& Start)
{
	Start = Name.Len() - 6;
	if (Start > 0 && appStrnicmp(*Name + Start, TEXT("skin"), 4) == 0 &&
		appIsDigit(Name[Start + 4]) && appIsDigit(Name[Start + 5]))
	{
		Order = (Name[Start + 4] - TCHAR('0')) * 10 + Name[Start + 5] - TCHAR('0');
		return TRUE;
	}
	Order = 0;
	return FALSE;
}

void SortMaterialElements(TArray<FStaticMeshElement>& Elements, TArray<FStaticMeshTriangle>& Triangles, const TArray<INT>& MaterialSlots)
{
	TArray<INT> Order, Keys;
	Keys.Add(Elements.Num());
	for (INT Index = 0; Index < Elements.Num(); ++Index)
	{
		FString& Name = Elements(Index).Name;
		INT Start;
		if (ReadMaterialOrder(Name, Keys(Index), Start))
		{
			Name = Name.Left(Start - 1);
		}
		INT Dest = 0;
		while (Dest < Order.Num() && Keys(Order(Dest)) <= Keys(Index))
		{
			++Dest;
		}
		Order.InsertItem(Index, Dest);
	}
	TArray<FStaticMeshElement> Sorted;
	TArray<INT> OldToNew;
	OldToNew.Add(Order.Num());
	for (INT Index = 0; Index < Order.Num(); ++Index)
	{
		const INT OldIndex = Order(Index);
		OldToNew(OldIndex) = Index;
		FStaticMeshElement New = Elements(OldIndex);
		New.MaterialIndex = Index;
		Sorted.AddItem(New);
	}
	for (INT Index = 0; Index < Triangles.Num(); ++Index)
	{
		Triangles(Index).MaterialIndex = OldToNew(MaterialSlots(Triangles(Index).MaterialIndex));
	}
	Elements = Sorted;
}

void CollectPaint(UStaticMesh* Old, const UFbxImportUI& Options, TMap<FVector, FColor>& Paint)
{
	if (Old == NULL || Options.bReplaceVertexColors || Old->LODModels.Num() == 0)
	{
		return;
	}
	const FStaticMeshRenderData& Source = Old->LODModels(0);
	if (Source.ColorVertexBuffer.GetNumVertices() == Source.PositionVertexBuffer.GetNumVertices())
	{
		for (UINT Index = 0; Index < Source.PositionVertexBuffer.GetNumVertices(); ++Index)
		{
			const FVector& Position = Source.PositionVertexBuffer.VertexPosition(Index);
			if (Paint.Find(Position) == NULL)
			{
				Paint.Set(Position, Source.ColorVertexBuffer.VertexColor(Index));
			}
		}
	}
}

struct FImportedStaticLOD
{
	TArray<const ufbx_node*> Nodes;
	TArray<FStaticMeshTriangle> Triangles;
};

struct FStaticMeshImport
{
	TArray<FImportedStaticLOD> LODs;
};

UBOOL PrepareLOD(FStaticMeshImport& Import, const TArray<const ufbx_node*>& Nodes, UStaticMesh* Old,
	const UFbxImportUI& Options, FFeedbackContext& Warn)
{
	const INT LODIndex = Import.LODs.Num();
	FImportedStaticLOD& LOD = *new(Import.LODs) FImportedStaticLOD;
	LOD.Nodes = Nodes;
	TMap<FVector, FColor> Paint;
	if (LODIndex == 0)
	{
		CollectPaint(Old, Options, Paint);
	}

	size_t VertexCount = 0;
	INT SlotCount = 0;
	for (INT Index = 0; Index < Nodes.Num(); ++Index)
	{
		const ufbx_node& Node = *Nodes(Index);
		if (Node.mesh->num_vertices > MAXWORD - VertexCount)
		{
			Warn.Logf(NAME_Error, TEXT("FBX LOD %d (%s): %s"), LODIndex, UTF8_TO_TCHAR(Node.name.data),
				*LocalizeUnrealEd("StaticMeshImport_TooManyVertices_FBX"));
			return FALSE;
		}
		VertexCount += Node.mesh->num_vertices;
		if (SlotCount == MAXINT || Node.materials.count > size_t(MAXINT - SlotCount))
		{
			Warn.Logf(NAME_Error, TEXT("Too many material slots in FBX LOD %d."), LODIndex);
			return FALSE;
		}
		TArray<INT> Slots;
		const INT NodeSlots = Max(1, INT(Node.materials.count));
		for (INT Material = 0; Material < NodeSlots; ++Material)
		{
			Slots.AddItem(SlotCount++);
		}
		if (!AppendStaticTriangles(Node, Options.bOverrideTangents, Options.bExplicitNormals,
			Paint.Num() ? &Paint : NULL, Slots, LOD.Triangles))
		{
			Warn.Logf(NAME_Error, TEXT("Cannot read FBX LOD %d mesh '%s'."), LODIndex, UTF8_TO_TCHAR(Node.name.data));
			return FALSE;
		}
	}
	if (!LOD.Triangles.Num())
	{
		Warn.Logf(NAME_Error, TEXT("No triangles in FBX LOD %d."), LODIndex);
		return FALSE;
	}
	return TRUE;
}

void ApplyLOD(UStaticMesh& Mesh, INT LODIndex, FImportedStaticLOD& Source, const FFilename& Filename,
	const UFbxImportUI& Options, UBOOL bAllowNewAssets)
{
	TArray<FStaticMeshElement> Materials;
	TArray<INT> MaterialSlots;
	INT LightMapIndex = 1;
	for (INT Index = 0; Index < Source.Nodes.Num(); ++Index)
	{
		const ufbx_node& Node = *Source.Nodes(Index);
		TArray<FString> Names, UVNames;
		TArray<UMaterialInterface*> AssetMaterials;
		GetSourceUVNames(Node, UVNames);
		const INT ImportedLightmap = UVNames.FindItemIndex(TEXT("LightMapUV"));
		if (ImportedLightmap != INDEX_NONE)
		{
			LightMapIndex = ImportedLightmap;
		}
		CreateSourceNodeMaterials(Node, Mesh.GetOuter(), Filename, Options, UVNames, Names, AssetMaterials, bAllowNewAssets);
		if (Names.Num() == 0)
		{
			Names.AddItem(FString());
			AssetMaterials.AddItem(FindObject<UMaterial>(UObject::FindPackage(NULL, TEXT("EngineMaterials")), TEXT("DefaultMaterial")));
		}
		for (INT Material = 0; Material < Names.Num(); ++Material)
		{
			INT Slot = INDEX_NONE;
			for (INT Match = 0; Match < Materials.Num(); ++Match)
			{
				if (Materials(Match).Name == Names(Material))
				{
					Slot = Match;
					break;
				}
			}
			if (Slot == INDEX_NONE)
			{
				Slot = Materials.Num();
				FStaticMeshElement New(AssetMaterials(Material), Slot);
				New.Name = Names(Material);
				New.EnableCollision = GBuildStaticMeshCollision && LODIndex == 0 && Options.bRemoveDegenerates;
				Materials.AddItem(New);
			}
			MaterialSlots.AddItem(Slot);
		}
	}
	SortMaterialElements(Materials, Source.Triangles, MaterialSlots);
	if (Mesh.LODModels.Num() == LODIndex)
	{
		new(Mesh.LODModels) FStaticMeshRenderData;
		Mesh.LODInfo.AddItem(FStaticMeshLODInfo());
	}
	FStaticMeshRenderData& LOD = Mesh.LODModels(LODIndex);
	LOD.Elements = Materials;
	TArray<FStaticMeshLODElement>& Elements = Mesh.LODInfo(LODIndex).Elements;
	Elements.Empty(Materials.Num());
	for (INT Index = 0; Index < Materials.Num(); ++Index)
	{
		FStaticMeshLODElement& Elem = Elements(Elements.AddZeroed());
		Elem.Material = Materials(Index).Material;
		Elem.bEnableShadowCasting = TRUE;
		Elem.bEnableCollision = Materials(Index).EnableCollision;
	}
	LOD.RawTriangles.Lock(LOCK_READ_WRITE);
	void* Data = LOD.RawTriangles.Realloc(Source.Triangles.Num());
	appMemcpy(Data, Source.Triangles.GetTypedData(), sizeof(FStaticMeshTriangle) * Source.Triangles.Num());
	LOD.RawTriangles.Unlock();
	Source.Triangles.Empty();
	if (LODIndex == 0)
	{
		Mesh.LightMapCoordinateIndex = LightMapIndex;
	}
}

UStaticMesh* ApplyStaticMeshImport(FStaticMeshImport& Import, UObject* Parent, FName Name, EObjectFlags Flags,
	const FFilename& Filename, const UFbxImportUI& Options, const TArray<const ufbx_node*>& Collision,
	UStaticMesh* Existing, UBOOL bAllowNewAssets)
{
	UStaticMesh* Old = Existing ? Existing : FindObject<UStaticMesh>(Parent, *Name.ToString());
	TScopedPointer<FStaticMeshComponentReattachContext> Reattach;
	ExistingStaticMeshData* Preserved = NULL;
	if (Old)
	{
		Reattach.Reset(new FStaticMeshComponentReattachContext(Old));
		Old->PreEditChange(NULL);
		if (Old->LODModels.Num())
		{
			Preserved = SaveExistingStaticMeshData(Old);
		}
	}
	UStaticMesh* Mesh = Existing ? Existing : new(Parent, Name, Flags | RF_Public) UStaticMesh;
	for (INT LODIndex = 0; LODIndex < Import.LODs.Num(); ++LODIndex)
	{
		ApplyLOD(*Mesh, LODIndex, Import.LODs(LODIndex), Filename, Options, bAllowNewAssets);
	}
	Mesh->SourceFilePath = GFileManager->ConvertToRelativePath(*Filename);
	FFileManager::FTimeStamp Stamp;
	if (GFileManager->GetTimestamp(*Filename, Stamp))
	{
		FFileManager::FTimeStamp::TimestampToFString(Stamp, Mesh->SourceFileTimestamp);
	}
	Mesh->LightMapResolution = 32;
	if (Preserved)
	{
		Mesh->BodySetup = NULL;
	}
	const TArray<const ufbx_node*>& Render = Import.LODs(0).Nodes;
	for (INT Index = 0; Index < Collision.Num(); ++Index)
	{
		for (INT R = 0; R < Render.Num(); ++R)
		{
			if (MatchesCollision(FString(UTF8_TO_TCHAR(Render(R)->name.data)), *Collision(Index)))
			{
				if (AddCollision(*Mesh, *Collision(Index), Options))
				{
					for (INT Elem = 0; Elem < Mesh->LODModels(0).Elements.Num(); ++Elem)
					{
						Mesh->LODModels(0).Elements(Elem).EnableCollision = TRUE;
						Mesh->LODInfo(0).Elements(Elem).bEnableCollision = TRUE;
					}
				}
				break;
			}
		}
	}
	if (Preserved)
	{
		RestoreExistingMeshData(Preserved, Mesh);
	}
	Mesh->bRemoveDegenerates = Options.bRemoveDegenerates;
	Mesh->Build(FALSE, FALSE);
	if (UStaticMesh::RemoveZeroTriangleElements(Mesh, FALSE))
	{
		Mesh->Build(FALSE, TRUE);
	}
	return Mesh;
}

FName GetOutputName(FName Name, const ufbx_node& Node, UBOOL bOverride)
{
	if (bOverride && Name != NAME_None)
	{
		return Name;
	}
	const FString Root = MakeImportName(Node.name.data);
	return Name == NAME_None ? FName(*Root) : FName(*FString::Printf(TEXT("%s_%s"), *Name.ToString(), *Root));
}

const TCHAR* const SourceSelectionKey = TEXT("FbxStaticMeshSource");
const TCHAR* const CombinedSource = TEXT("*");

const ufbx_node* GetSourceLODGroup(const ufbx_node& Node)
{
	return Node.parent && ufbx_as_lod_group(Node.parent->attrib) != NULL ? Node.parent : NULL;
}

UBOOL IsRenderMesh(const ufbx_node& Node)
{
	return Node.mesh != NULL && CollisionType(Node) == ECollisionModel::None;
}

void CollectStaticAssets(const ufbx_node& Node, TArray<const ufbx_node*>& Assets)
{
	if (ufbx_as_lod_group(Node.attrib) != NULL)
	{
		if (Node.children.count != 0 && IsRenderMesh(*Node.children.data[0]))
		{
			Assets.AddItem(Node.children.data[0]);
		}
		return;
	}
	if (IsRenderMesh(Node))
	{
		Assets.AddItem(&Node);
	}
	for (size_t Index = 0; Index < Node.children.count; ++Index)
	{
		CollectStaticAssets(*Node.children.data[Index], Assets);
	}
}

FString SourceNodePath(const ufbx_node& Node)
{
	FString Path;
	for (const ufbx_node* Part = &Node; Part && !Part->is_root; Part = Part->parent)
	{
		const FString Name(UTF8_TO_TCHAR(Part->name.data));
		Path = FString::Printf(TEXT("%d:%s"), Name.Len(), *Name) + Path;
	}
	return Path;
}

UBOOL MatchesLegacyAssetName(const FString& AssetName, const ufbx_node& Node)
{
	const FString SourceName = MakeImportName(Node.name.data);
	const INT Start = AssetName.Len() - SourceName.Len();
	return SourceName.Len() != 0 && Start >= 0 &&
		(Start == 0 || AssetName[Start - 1] == TEXT('_')) &&
		appStricmp(*AssetName + Start, *SourceName) == 0;
}

enum class EStaticSourceMatch { Missing, Unique, Ambiguous };

EStaticSourceMatch FindStaticAsset(const TArray<const ufbx_node*>& Assets, const FString& AssetName,
	const FString* SavedPath, const ufbx_node*& OutNode)
{
	OutNode = NULL;
	if (SavedPath == NULL && Assets.Num() == 1)
	{
		OutNode = Assets(0);
		return EStaticSourceMatch::Unique;
	}
	for (INT Index = 0; Index < Assets.Num(); ++Index)
	{
		const ufbx_node& Node = *Assets(Index);
		const UBOOL bMatches = SavedPath != NULL ? appStrcmp(**SavedPath, *SourceNodePath(Node)) == 0
			: MatchesLegacyAssetName(AssetName, Node);
		if (bMatches)
		{
			if (OutNode != NULL)
			{
				OutNode = NULL;
				return EStaticSourceMatch::Ambiguous;
			}
			OutNode = &Node;
		}
	}
	return OutNode != NULL ? EStaticSourceMatch::Unique : EStaticSourceMatch::Missing;
}

UBOOL PrepareStaticAsset(FStaticMeshImport& Import, const ufbx_node& Node, UStaticMesh* Old,
	const UFbxImportUI& Options, UBOOL bImportLODs, FFeedbackContext& Warn)
{
	TArray<const ufbx_node*> Render;
	Render.AddItem(&Node);
	if (!PrepareLOD(Import, Render, Old, Options, Warn))
	{
		return FALSE;
	}
	const ufbx_node* Group = GetSourceLODGroup(Node);
	if (Group && bImportLODs)
	{
		for (size_t Index = 1; Index < Group->children.count; ++Index)
		{
			Render(0) = Group->children.data[Index];
			if (!IsRenderMesh(*Render(0)))
			{
				Warn.Logf(NAME_Error, TEXT("No render mesh at LOD %d of FBX group '%s'."),
					INT(Index), UTF8_TO_TCHAR(Group->name.data));
				return FALSE;
			}
			if (!PrepareLOD(Import, Render, NULL, Options, Warn))
			{
				return FALSE;
			}
		}
	}
	return TRUE;
}

void CollectLODGroups(const ufbx_node& Node, TArray<TArray<const ufbx_node*> >& Levels)
{
	if (ufbx_as_lod_group(Node.attrib) != NULL)
	{
		for (size_t Index = 0; Index < Node.children.count; ++Index)
		{
			const ufbx_node* Child = Node.children.data[Index];
			if (Child->mesh != NULL && CollisionType(*Child) == ECollisionModel::None)
			{
				while (Levels.Num() <= INT(Index))
				{
					Levels.AddItem(TArray<const ufbx_node*>());
				}
				Levels(INT(Index)).AddItem(Child);
			}
		}
		return;
	}
	for (size_t Index = 0; Index < Node.children.count; ++Index)
	{
		CollectLODGroups(*Node.children.data[Index], Levels);
	}
}

UBOOL OpenFullScene(FSourceScene& Source, const TCHAR* Filename, FFeedbackContext& Warn)
{
	ufbx_error Error;
	if (Source.Load(TCHAR_TO_UTF8(Filename), ESceneContent::Full, &Error))
	{
		return TRUE;
	}
	char Message[1024];
	ufbx_format_error(Message, sizeof(Message), &Error);
	Warn.Log(NAME_Error, UTF8_TO_TCHAR(Message));
	return FALSE;
}
}

UObject* ImportStaticScene(const TCHAR* Filename, UObject* InParent, FName InName,
	EObjectFlags Flags, const UFbxImportUI& Options, FFeedbackContext& Warn)
{
	FSourceScene Source;
	if (!OpenFullScene(Source, Filename, Warn))
	{
		return NULL;
	}

	const ufbx_node& Root = *Source.Get()->root_node;
	TArray<const ufbx_node*> Render, Collision;
	CollectMeshes(Root, Render, Collision);
	const FFilename File(Filename);
	if (Options.bCombineMeshes)
	{
		FStaticMeshImport Import;
		UStaticMesh* Old = FindObject<UStaticMesh>(InParent, *InName.ToString());
		if (!PrepareLOD(Import, Render, Old, Options, Warn))
		{
			return NULL;
		}
		UStaticMesh* Combined = ApplyStaticMeshImport(Import, InParent, InName, Flags, File, Options, Collision, NULL, TRUE);
		Combined->GetOutermost()->GetMetaData()->SetValue(Combined, SourceSelectionKey, CombinedSource);
		return Combined;
	}

	TArray<const ufbx_node*> Assets;
	CollectStaticAssets(Root, Assets);
	TArray<FName> Names;
	TArray<FStaticMeshImport> Imports;
	TSet<FName> UniqueNames;
	const UBOOL bOverrideName = Options.bOverrideFullName && Assets.Num() == 1;
	for (INT Index = 0; Index < Assets.Num(); ++Index)
	{
		const FName Name = GetOutputName(InName, *Assets(Index), bOverrideName);
		if (UniqueNames.Contains(Name))
		{
			Warn.Logf(NAME_Error, TEXT("Multiple FBX meshes would import as '%s'."), *Name.ToString());
			return NULL;
		}
		UniqueNames.Add(Name);
		Names.AddItem(Name);
		UStaticMesh* Old = FindObject<UStaticMesh>(InParent, *Name.ToString());
		if (!PrepareStaticAsset(*new(Imports) FStaticMeshImport, *Assets(Index), Old, Options, Options.bImportMeshLODs, Warn))
		{
			return NULL;
		}
	}
	UStaticMesh* FirstAsset = NULL;
	for (INT Index = 0; Index < Assets.Num(); ++Index)
	{
		UStaticMesh* Asset = ApplyStaticMeshImport(Imports(Index), InParent, Names(Index), Flags, File, Options, Collision, NULL, TRUE);
		Asset->GetOutermost()->GetMetaData()->SetValue(Asset, SourceSelectionKey, SourceNodePath(*Assets(Index)));
		if (!FirstAsset)
		{
			FirstAsset = Asset;
		}
	}
	return FirstAsset;
}

UBOOL ReimportStaticScene(UStaticMesh& Mesh, const TCHAR* Filename, const UFbxImportUI& Options,
	FFeedbackContext& Warn)
{
	FSourceScene Source;
	if (!OpenFullScene(Source, Filename, Warn))
	{
		return FALSE;
	}

	const ufbx_node& Root = *Source.Get()->root_node;
	TArray<const ufbx_node*> Render, Colliders;
	CollectMeshes(Root, Render, Colliders);
	if (Render.Num() == 0)
	{
		Warn.Log(NAME_Error, TEXT("No FBX mesh was found for reimport."));
		return FALSE;
	}

	const FFilename File(Filename);
	const EObjectFlags Flags = RF_Public | RF_Standalone;
	UMetaData* Metadata = Mesh.GetOutermost()->GetMetaData();
	const FString* SavedPath = Metadata->HasValue(&Mesh, SourceSelectionKey)
		? &Metadata->GetValue(&Mesh, SourceSelectionKey) : NULL;
	if (SavedPath == NULL || *SavedPath != CombinedSource)
	{
		TArray<const ufbx_node*> Assets;
		CollectStaticAssets(Root, Assets);
		const ufbx_node* Matched = NULL;
		const EStaticSourceMatch Result = FindStaticAsset(Assets, Mesh.GetName(), SavedPath, Matched);
		if (Result == EStaticSourceMatch::Unique)
		{
			FStaticMeshImport Import;
			if (!PrepareStaticAsset(Import, *Matched, &Mesh, Options, TRUE, Warn))
			{
				return FALSE;
			}
			ApplyStaticMeshImport(Import, Mesh.GetOuter(), Mesh.GetFName(), Flags, File, Options, Colliders, &Mesh, FALSE);
			Metadata->SetValue(&Mesh, SourceSelectionKey, SourceNodePath(*Matched));
			return TRUE;
		}
		if (Result == EStaticSourceMatch::Ambiguous || SavedPath != NULL || Assets.Num() < 2)
		{
			Warn.Logf(NAME_Error, TEXT("Cannot identify a unique FBX source mesh for '%s'."), *Mesh.GetName());
			return FALSE;
		}
		if (GIsUnattended || !appMsgf(AMT_YesNo,
			TEXT("No FBX mesh matches '%s'. Was this asset imported by combining all source meshes?"), *Mesh.GetName()))
		{
			return FALSE;
		}
	}

	FStaticMeshImport Import;
	if (!PrepareLOD(Import, Render, &Mesh, Options, Warn))
	{
		return FALSE;
	}
	ApplyStaticMeshImport(Import, Mesh.GetOuter(), Mesh.GetFName(), Flags, File, Options, Colliders, &Mesh, FALSE);
	Metadata->SetValue(&Mesh, SourceSelectionKey, CombinedSource);
	return TRUE;
}

UBOOL FStaticLodSource::Load(const FFilename& Filename, FFeedbackContext& Warn)
{
	RenderByLOD.Empty();
	Collision.Empty();
	if (!OpenFullScene(Scene, *Filename, Warn))
	{
		return FALSE;
	}
	SourceFilename = Filename;
	const ufbx_node& Root = *Scene.Get()->root_node;
	TArray<const ufbx_node*> All;
	CollectMeshes(Root, All, Collision);
	CollectLODGroups(Root, RenderByLOD);
	if (RenderByLOD.Num() <= 1)
	{
		RenderByLOD.Empty();
		if (All.Num() != 0)
		{
			RenderByLOD.AddItem(All);
		}
	}
	return TRUE;
}

UStaticMesh* FStaticLodSource::BuildTransientLOD(INT SourceIndex, const UFbxImportUI& Options) const
{
	if (SourceIndex < 0 || SourceIndex >= RenderByLOD.Num() || RenderByLOD(SourceIndex).Num() == 0)
	{
		return NULL;
	}
	FStaticMeshImport Import;
	if (!PrepareLOD(Import, RenderByLOD(SourceIndex), NULL, Options, *GWarn))
	{
		return NULL;
	}
	return ApplyStaticMeshImport(Import, UObject::GetTransientPackage(), NAME_None, 0, SourceFilename, Options,
		Collision, NULL, FALSE);
}

}

#endif
