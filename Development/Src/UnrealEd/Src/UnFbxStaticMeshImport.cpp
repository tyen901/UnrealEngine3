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

#if UE3_RETAIL_TD
#include "Editor.h"
#else
#include "UnrealEd.h"
#endif

#if WITH_FBX || UE3_RETAIL_TD

#if !UE3_RETAIL_TD
#include "Factories.h"
#endif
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

UBOOL AddCollision(UStaticMesh& Asset, const ufbx_node& Node, UBOOL bOneConvexHullPerUCX)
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
		(Kind == ECollisionModel::Convex && !bOneConvexHullPerUCX))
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
	const FString Name(UTF8_TO_TCHAR(Node.name.data));
	switch (Kind)
	{
	case ECollisionModel::Convex:
		if (bOneConvexHullPerUCX)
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

#if !UE3_RETAIL_TD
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

void SortMaterialElements(TArray<FStaticMeshElement>& Elements, TArray<FStaticMeshTriangle>& Triangles)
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
		Triangles(Index).MaterialIndex = OldToNew(Triangles(Index).MaterialIndex);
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
	if (Source.ColorVertexBuffer.GetNumVertices() > 0)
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

UStaticMesh* WriteLod(UObject* Parent, FName Name, EObjectFlags Flags, const FFilename& Filename,
	const UFbxImportUI& Options, const TArray<const ufbx_node*>& Render, const TArray<const ufbx_node*>& Collision,
	UStaticMesh* Base = NULL, INT LodIndex = 0, UBOOL bAllowNewAssets = TRUE)
{
	TArray<FStaticMeshTriangle> Triangles;
	TArray<FStaticMeshElement> Materials;
	INT LightMapIndex = 1;
	size_t VertexCount = 0;
	for (INT Index = 0; Index < Render.Num(); ++Index)
	{
		VertexCount += Render(Index)->mesh->num_vertices;
		if (VertexCount > MAXWORD)
		{
			appMsgf(AMT_OK, *LocalizeUnrealEd("StaticMeshImport_TooManyVertices_FBX"));
			return NULL;
		}
	}
	UStaticMesh* Old = LodIndex == 0 ? (Base != NULL ? Base : FindObject<UStaticMesh>(Parent, *Name.ToString())) : NULL;
	TMap<FVector, FColor> Paint;
	CollectPaint(Old, Options, Paint);

	for (INT Index = 0; Index < Render.Num(); ++Index)
	{
		const ufbx_node& Node = *Render(Index);
		TArray<FString> Names, UVNames;
		TArray<UMaterialInterface*> AssetMaterials;
		GetSourceUVNames(Node, UVNames);
		const INT ImportedLightmap = UVNames.FindItemIndex(TEXT("LightMapUV"));
		if (ImportedLightmap != INDEX_NONE)
		{
			LightMapIndex = ImportedLightmap;
		}
		CreateSourceNodeMaterials(Node, Parent, Filename, Options, UVNames, Names, AssetMaterials, bAllowNewAssets);
		if (Names.Num() == 0)
		{
			Names.AddItem(FString());
			AssetMaterials.AddItem(FindObject<UMaterial>(UObject::FindPackage(NULL, TEXT("EngineMaterials")), TEXT("DefaultMaterial")));
		}
		TArray<INT> Slots;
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
				New.EnableCollision = GBuildStaticMeshCollision && LodIndex == 0 && Options.bRemoveDegenerates;
				Materials.AddItem(New);
			}
			Slots.AddItem(Slot);
		}
		if (!AppendStaticTriangles(Node, Options.bOverrideTangents, Options.bExplicitNormals,
			Paint.Num() ? &Paint : NULL, Slots, Triangles))
		{
			return NULL;
		}
	}
	if (Triangles.Num() == 0)
	{
		return NULL;
	}
	SortMaterialElements(Materials, Triangles);

	FlushRenderingCommands();
	ExistingStaticMeshData* Preserved = NULL;
	if (Old != NULL)
	{
		Old->PreEditChange(NULL);
		Preserved = SaveExistingStaticMeshData(Old);
	}
	UStaticMesh* StaticMesh = Base != NULL ? Base : new(Parent, Name, Flags | RF_Public) UStaticMesh;
	while (StaticMesh->LODModels.Num() <= LodIndex)
	{
		new(StaticMesh->LODModels) FStaticMeshRenderData;
		StaticMesh->LODInfo.AddItem(FStaticMeshLODInfo());
	}
	FStaticMeshRenderData& Lod = StaticMesh->LODModels(LodIndex);
	Lod.Elements = Materials;
	StaticMesh->LODInfo(LodIndex).Elements.Empty();
	for (INT Index = 0; Index < Materials.Num(); ++Index)
	{
		StaticMesh->LODInfo(LodIndex).Elements.Add();
		StaticMesh->LODInfo(LodIndex).Elements(Index).Material = Materials(Index).Material;
		StaticMesh->LODInfo(LodIndex).Elements(Index).bEnableShadowCasting = TRUE;
		StaticMesh->LODInfo(LodIndex).Elements(Index).bSelected = FALSE;
		StaticMesh->LODInfo(LodIndex).Elements(Index).bEnableCollision = Materials(Index).EnableCollision;
	}
	Lod.RawTriangles.Lock(LOCK_READ_WRITE);
	void* Data = Lod.RawTriangles.Realloc(Triangles.Num());
	appMemcpy(Data, Triangles.GetTypedData(), sizeof(FStaticMeshTriangle) * Triangles.Num());
	Lod.RawTriangles.Unlock();
	StaticMesh->SourceFilePath = GFileManager->ConvertToRelativePath(*Filename);
	FFileManager::FTimeStamp Stamp;
	if (GFileManager->GetTimestamp(*Filename, Stamp))
	{
		FFileManager::FTimeStamp::TimestampToFString(Stamp, StaticMesh->SourceFileTimestamp);
	}
	StaticMesh->LightingGuid = appCreateGuid();
	StaticMesh->LightMapResolution = 32;
	StaticMesh->LightMapCoordinateIndex = LightMapIndex;

	if (LodIndex == 0)
	{
		for (INT Index = 0; Index < Collision.Num(); ++Index)
		{
			for (INT R = 0; R < Render.Num(); ++R)
			{
				if (MatchesCollision(FString(UTF8_TO_TCHAR(Render(R)->name.data)), *Collision(Index)))
				{
					if (AddCollision(*StaticMesh, *Collision(Index), Options.bOneConvexHullPerUCX))
					{
						for (INT Elem = 0; Elem < Lod.Elements.Num(); ++Elem)
						{
							Lod.Elements(Elem).EnableCollision = TRUE;
							StaticMesh->LODInfo(LodIndex).Elements(Elem).bEnableCollision = TRUE;
						}
					}
					break;
				}
			}
		}
	}
	if (Preserved != NULL)
	{
		RestoreExistingMeshData(Preserved, StaticMesh);
	}
	StaticMesh->bRemoveDegenerates = Options.bRemoveDegenerates;
	StaticMesh->Build(FALSE, FALSE);
	if (UStaticMesh::RemoveZeroTriangleElements(StaticMesh, FALSE))
	{
		StaticMesh->Build(FALSE, TRUE);
	}
	return StaticMesh;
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

UStaticMesh* WriteStaticAsset(const ufbx_node& Node, UObject* Parent, FName Name, EObjectFlags Flags,
	const FFilename& Filename, const UFbxImportUI& Options, const TArray<const ufbx_node*>& Collision,
	UStaticMesh* Existing)
{
	TArray<const ufbx_node*> Render;
	Render.AddItem(&Node);
	UStaticMesh* Asset = WriteLod(Parent, Name, Flags, Filename, Options, Render, Collision,
		Existing, 0, Existing == NULL);
	const ufbx_node* LodGroup = GetSourceLODGroup(Node);
	if (Asset != NULL && LodGroup != NULL && (Existing != NULL || Options.bImportMeshLODs))
	{
		for (size_t Lod = 1; Lod < LodGroup->children.count; ++Lod)
		{
			if (IsRenderMesh(*LodGroup->children.data[Lod]))
			{
				Render(0) = LodGroup->children.data[Lod];
				WriteLod(Parent, Name, Flags, Filename, Options, Render, Collision, Asset, INT(Lod), Existing == NULL);
			}
		}
	}
	return Asset;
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


#endif

}

#if !UE3_RETAIL_TD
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
		UStaticMesh* Combined = WriteLod(InParent, InName, Flags, File, Options, Render, Collision);
		if (Combined != NULL)
		{
			Combined->GetOutermost()->GetMetaData()->SetValue(Combined, SourceSelectionKey, CombinedSource);
		}
		return Combined;
	}

	TArray<const ufbx_node*> Assets;
	CollectStaticAssets(Root, Assets);
	TArray<FName> Names;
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
	}
	UStaticMesh* FirstAsset = NULL;
	for (INT Index = 0; Index < Assets.Num(); ++Index)
	{
		UStaticMesh* Asset = WriteStaticAsset(*Assets(Index), InParent, Names(Index), Flags, File, Options, Collision, NULL);
		if (Asset != NULL)
		{
			Asset->GetOutermost()->GetMetaData()->SetValue(Asset, SourceSelectionKey, SourceNodePath(*Assets(Index)));
			if (FirstAsset == NULL)
			{
				FirstAsset = Asset;
			}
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
			if (WriteStaticAsset(*Matched, Mesh.GetOuter(), Mesh.GetFName(), Flags, File, Options, Colliders, &Mesh) == NULL)
			{
				return FALSE;
			}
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

	if (WriteLod(Mesh.GetOuter(), Mesh.GetFName(), Flags, File, Options, Render, Colliders, &Mesh, 0, FALSE) == NULL)
	{
		return FALSE;
	}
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
	return WriteLod(UObject::GetTransientPackage(), NAME_None, 0, SourceFilename, Options,
		RenderByLOD(SourceIndex), Collision, NULL, 0, FALSE);
}

#else
UBOOL ReadStaticLOD(const TCHAR* Text, const FString& TextFilename, TArray<FAuthoredStaticLOD>& Sources)
{
	FString Relative;
	FAuthoredStaticLOD LOD;
	if (!Parse(Text, TEXT("File="), Relative, FALSE) || !Parse(Text, TEXT("UVChannels="), LOD.UVChannels)
		|| LOD.UVChannels < 1 || LOD.UVChannels > MAX_TEXCOORDS)
		return FALSE;
	LOD.Filename = FFilename(TextFilename).GetPath() * Relative;
	Sources.AddItem(LOD);
	return TRUE;
}

UBOOL ReadStaticSection(const TCHAR* Text, TArray<FAuthoredStaticLOD>& Sources)
{
	FString Reference, Fragments;
	INT Slot, Triangles, Collision, OldCollision, Shadow;
	if (!Sources.Num() || !Parse(Text, TEXT("Material="), Reference, FALSE)
		|| !Parse(Text, TEXT("Override="), Slot) || !Parse(Text, TEXT("Triangles="), Triangles) || Triangles < 0
		|| !Parse(Text, TEXT("Collision="), Collision) || !Parse(Text, TEXT("OldCollision="), OldCollision)
		|| !Parse(Text, TEXT("Shadow="), Shadow) || !Parse(Text, TEXT("Fragments="), Fragments, FALSE))
		return FALSE;
	UMaterialInterface* Material = NULL;
	if (Reference != TEXT("None"))
	{
		TArray<FString> Parts;
		if (Reference.ParseIntoArray(&Parts, TEXT("'"), TRUE) != 2 || !Reference.EndsWith(TEXT("'"))) return FALSE;
		const FString& Path = Parts(1);
		UClass* Type = FindObject<UClass>(ANY_PACKAGE, *Parts(0));
		if (!Type || !Type->IsChildOf(UMaterialInterface::StaticClass())) return FALSE;
		Material = Cast<UMaterialInterface>(UObject::StaticFindObject(Type, NULL, *Path, TRUE));
		if (!Material)
			Material = Cast<UMaterialInterface>(UObject::StaticLoadObject(Type, NULL, *Path, NULL, LOAD_NoWarn, NULL));
		if (!Material || Material->GetClass() != Type) return FALSE;
	}
	FStaticMeshElement Element(Material, Slot);
	Element.NumTriangles = Triangles;
	Element.EnableCollision = Collision;
	Element.OldEnableCollision = OldCollision;
	Element.bEnableShadowCasting = Shadow;
	TArray<FString> Counts;
	Fragments.ParseIntoArray(&Counts, TEXT(","), FALSE);
	INT Total = 0;
	for (INT I = 0; I < Counts.Num(); ++I)
	{
		const FString& Token = Counts(I);
		INT Count = 0;
		if (!Token.Len()) return FALSE;
		for (INT D = 0; D < Token.Len(); ++D)
		{
			if (Token[D] < '0' || Token[D] > '9' || Count > (MAXINT - 9) / 10) return FALSE;
			Count = Count * 10 + Token[D] - '0';
		}
		if (Count > Triangles - Total) return FALSE;
		Total += Count;
		const FFragmentRange Range = {0, Count};
		Element.Fragments.AddItem(Range);
	}
	if (!Counts.Num() || Total != Triangles) return FALSE;
	Sources.Last().Sections.AddItem(Element);
	return TRUE;
}

UBOOL ImportAuthoredStaticMesh(UStaticMesh& Mesh, const TArray<FAuthoredStaticLOD>& Sources,
	FFeedbackContext& Warn)
{
	TArray<FAuthoredStaticRenderLOD> Authored;
	Authored.Reserve(Sources.Num());
	if (Mesh.LODModels.Num())
	{
		Mesh.ReleaseResources();
		Mesh.ReleaseResourcesFence.Wait();
		Mesh.LODModels.Empty();
		Mesh.LODInfo.Empty();
	}
	for (INT Index = 0; Index < Sources.Num(); ++Index)
	{
		FAuthoredStaticRenderLOD& RenderSource = *new(Authored) FAuthoredStaticRenderLOD;
		const FAuthoredStaticLOD& Input = Sources(Index);
		FSourceScene Scene;
		if (!OpenFullScene(Scene, *Input.Filename, Warn))
		{
			return FALSE;
		}

		TArray<const ufbx_node*> Render, Colliders;
		CollectMeshes(*Scene.Get()->root_node, Render, Colliders);
		if (Render.Num() != 1 || (Index && Colliders.Num()))
		{
			Warn.Logf(NAME_Error, TEXT("%s must contain one render mesh and collision only in LOD0"), *Input.Filename);
			return FALSE;
		}
		const ufbx_node& Node = *Render(0);

		TArray<FString> UVNames;
		GetSourceUVNames(Node, UVNames);
		// The UE3 source format allocates one default UV channel when no UVs were authored.
		if (Max(1, UVNames.Num()) != Input.UVChannels)
		{
			Warn.Logf(NAME_Error, TEXT("Unexpected UV channel count in %s"), *Input.Filename);
			return FALSE;
		}
		TArray<INT> Slots;
		TSet<INT> BoundSlots;
		const ufbx_material_list& Materials = Node.materials.count ? Node.materials : Node.mesh->materials;
		for (size_t Material = 0; Material < Materials.count; ++Material)
		{
			const FString MaterialName(UTF8_TO_TCHAR(Materials.data[Material]->name.data));
			const TCHAR* Suffix = TEXT("_skin");
			const INT Start = MaterialName.InStr(Suffix, TRUE, TRUE);
			const FString Number = Start == INDEX_NONE ? FString() : MaterialName.Mid(Start + appStrlen(Suffix));
			INT Slot = 0;
			UBOOL bValid = Number.Len() > 0 && Input.Sections.Num() > 0;
			for (INT Digit = 0; bValid && Digit < Number.Len(); ++Digit)
			{
				bValid = appIsDigit(Number[Digit]) && Slot <= (MAXINT - 9) / 10;
				if (bValid)
				{
					Slot = Slot * 10 + Number[Digit] - TEXT('0');
				}
			}
			if (!bValid || Slot >= Input.Sections.Num() || BoundSlots.Contains(Slot))
			{
				Warn.Logf(NAME_Error, TEXT("Bad FBX material slot %s in %s"), *MaterialName, *Input.Filename);
				return FALSE;
			}
			BoundSlots.Add(Slot);
			Slots.AddItem(Slot);
		}
		if (!Slots.Num())
		{
			Warn.Logf(NAME_Error, TEXT("No explicit material slots in %s"), *Input.Filename);
			return FALSE;
		}
		for (size_t Face = 0; Face < Node.mesh->face_material.count; ++Face)
		{
			if (Node.mesh->face_material.data[Face] >= UINT(Slots.Num()))
			{
				Warn.Logf(NAME_Error, TEXT("Invalid FBX face material in %s"), *Input.Filename);
				return FALSE;
			}
		}
		TArray<FStaticMeshTriangle> Triangles;
		if (!AppendStaticTriangles(Node, FALSE, TRUE, NULL, Slots, Triangles, &RenderSource) || !Triangles.Num())
		{
			return FALSE;
		}

		TArray<INT> FaceCounts, Fragments, FragmentFaces;
		FaceCounts.AddZeroed(Input.Sections.Num());
		Fragments.AddZeroed(Input.Sections.Num());
		FragmentFaces.AddZeroed(Input.Sections.Num());
		for (INT Face = 0; Face < Triangles.Num(); ++Face)
		{
			FStaticMeshTriangle& Triangle = Triangles(Face);
			const INT Section = Triangle.MaterialIndex;
			const TArray<FFragmentRange>& Ranges = Input.Sections(Section).Fragments;
			INT& Fragment = Fragments(Section);
			INT& Used = FragmentFaces(Section);
			while (Fragment < Ranges.Num() && Used >= Ranges(Fragment).NumPrimitives)
			{
				++Fragment;
				Used = 0;
			}
			if (Fragment >= Ranges.Num())
			{
				Warn.Logf(NAME_Error, TEXT("Section %d exceeded its fragment ranges in %s"), Section, *Input.Filename);
				return FALSE;
			}
			Triangle.FragmentIndex = Fragment;
			++Used;
			++FaceCounts(Section);
		}
		for (INT Section = 0; Section < Input.Sections.Num(); ++Section)
		{
			if (UINT(FaceCounts(Section)) != Input.Sections(Section).NumTriangles)
			{
				Warn.Logf(NAME_Error, TEXT("Section %d triangle count changed in %s"), Section, *Input.Filename);
				return FALSE;
			}
		}

		FStaticMeshRenderData* Lod = new(Mesh.LODModels) FStaticMeshRenderData;
		Lod->Elements = Input.Sections;
		Lod->RawTriangles.Lock(LOCK_READ_WRITE);
		appMemcpy(Lod->RawTriangles.Realloc(Triangles.Num()), Triangles.GetTypedData(),
			Triangles.Num() * sizeof(FStaticMeshTriangle));
		Lod->RawTriangles.Unlock();
		FStaticMeshLODInfo& Info = Mesh.LODInfo(Mesh.LODInfo.AddItem(FStaticMeshLODInfo()));
		for (INT Element = 0; Element < Lod->Elements.Num(); ++Element)
		{
			const FStaticMeshElement& Section = Lod->Elements(Element);
			FStaticMeshLODElement& Settings = Info.Elements(Info.Elements.AddZeroed());
			Settings.Material = Section.Material;
			Settings.bEnableCollision = Section.EnableCollision;
			Settings.bEnableShadowCasting = Section.bEnableShadowCasting;
		}
		for (INT Shape = 0; Shape < Colliders.Num(); ++Shape)
		{
			const auto ShapeCount = [&Mesh]()
			{
				if (!Mesh.BodySetup)
				{
					return 0;
				}
				const FKAggregateGeom& Agg = Mesh.BodySetup->AggGeom;
				return Agg.ConvexElems.Num() + Agg.BoxElems.Num() + Agg.SphereElems.Num();
			};
			const INT Before = ShapeCount();
			if (!MatchesCollision(FString(UTF8_TO_TCHAR(Node.name.data)), *Colliders(Shape))
				|| !AddCollision(Mesh, *Colliders(Shape), TRUE) || ShapeCount() != Before + 1)
			{
				Warn.Logf(NAME_Error, TEXT("Invalid or duplicate collision shape %s in %s"),
					UTF8_TO_TCHAR(Colliders(Shape)->name.data), *Input.Filename);
				return FALSE;
			}
		}
	}
	if (!Mesh.BuildEditableRenderData(&Authored))
		return FALSE;
	for (INT Index = 0; Index < Sources.Num(); ++Index)
	{
		const FStaticMeshRenderData& Lod = Mesh.LODModels(Index);
		if (Lod.VertexBuffer.GetNumTexCoords() != UINT(Sources(Index).UVChannels))
		{
			Warn.Logf(NAME_Error, TEXT("Retail Build could not represent the vertex data in %s"), *Sources(Index).Filename);
			return FALSE;
		}
		for (INT Section = 0; Section < Lod.Elements.Num(); ++Section)
		{
			if (Lod.Elements(Section).NumTriangles != Sources(Index).Sections(Section).NumTriangles)
			{
				Warn.Logf(NAME_Error, TEXT("Retail Build removed triangles from section %d in %s"),
					Section, *Sources(Index).Filename);
				return FALSE;
			}
		}
	}
	return TRUE;
}
#endif

}

#endif
