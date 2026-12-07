#include "UnrealEd.h"

#if WITH_FBX
#include "EngineGameEngineClassesProfile.h"
#include "Factories.h"
#include "SkelImport.h"
#include "UnFbxSkeletalScene.h"
#include "UnFbxSkeletalSource.h"
#include "UnFbxSourceData.h"
#include "UnFbxStaticGeometry.h"
#include "UnFbxStaticImport.h"

namespace UnFbx
{
namespace
{
const ufbx_node* FirstLOD(const ufbx_node& Node)
{
	if (ufbx_as_lod_group(Node.attrib) != NULL)
	{
		return Node.children.count != 0 ? Node.children.data[0] : NULL;
	}
	return &Node;
}

void AddToGroup(TArray<FSkeletalSourceGroup>& Groups, TMap<const ufbx_node*, INT>& Indices,
	const ufbx_node* Root, const ufbx_node* Item)
{
	INT* Index = Indices.Find(Root);
	if (Index == NULL)
	{
		const INT NewIndex = Groups.AddItem(FSkeletalSourceGroup(Root));
		Indices.Set(Root, NewIndex);
		Groups(NewIndex).Nodes.AddItem(Item);
	}
	else
	{
		Groups(*Index).Nodes.AddUniqueItem(Item);
	}
}

void FindSkinnedGroups(const ufbx_node& Node, UBOOL bExpandLOD, TArray<FSkeletalSourceGroup>& Groups,
	TMap<const ufbx_node*, INT>& Indices)
{
	const ufbx_node* First = FirstLOD(Node);
	if (First != NULL && First->mesh != NULL && First->mesh->skin_deformers.count != 0)
	{
		const ufbx_skin_deformer& Skin = *First->mesh->skin_deformers.data[0];
		if (Skin.clusters.count != 0 && Skin.clusters.data[0]->bone_node != NULL)
		{
			AddToGroup(Groups, Indices, FindSourceSkeletonRoot(*Skin.clusters.data[0]->bone_node), bExpandLOD ? First : &Node);
			return;
		}
	}
	for (size_t Index = 0; Index < Node.children.count; ++Index)
	{
		FindSkinnedGroups(*Node.children.data[Index], bExpandLOD, Groups, Indices);
	}
}

UBOOL FindBoneMeshes(const ufbx_node& Node, UBOOL bImportMeshes, TArray<const ufbx_node*>& Meshes,
	TSet<const ufbx_node*>& SkeletonMeshes)
{
	UBOOL bAllChildrenAreMeshes = TRUE;
	for (size_t Index = 0; Index < Node.children.count; ++Index)
	{
		bAllChildrenAreMeshes &= FindBoneMeshes(*Node.children.data[Index], bImportMeshes, Meshes, SkeletonMeshes);
	}
	if (Node.mesh == NULL)
	{
		return FALSE;
	}
	SkeletonMeshes.Add(&Node);
	if (bImportMeshes && bAllChildrenAreMeshes)
	{
		Meshes.AddUniqueItem(&Node);
		return TRUE;
	}
	return FALSE;
}

void FindRigidGroups(const ufbx_node& Node, UBOOL bExpandLOD, const TSet<const ufbx_node*>& SkeletonMeshes,
	TArray<FSkeletalSourceGroup>& Groups, TMap<const ufbx_node*, INT>& Indices)
{
	const ufbx_node* First = FirstLOD(Node);
	const UBOOL bLodGroup = First != &Node;
	if (First != NULL && First->mesh != NULL && First->mesh->skin_deformers.count == 0 && !SkeletonMeshes.Contains(First))
	{
		const ufbx_node* Item = bExpandLOD ? First : &Node;
		AddToGroup(Groups, Indices, FindSourceSkeletonRoot(*Item), Item);
	}
	if (!bLodGroup)
	{
		for (size_t Index = 0; Index < Node.children.count; ++Index)
		{
			FindRigidGroups(*Node.children.data[Index], bExpandLOD, SkeletonMeshes, Groups, Indices);
		}
	}
}

INT GetSkinOrder(const FString& Name)
{
	const INT Offset = Name.Len() - 6;
	if (Offset <= 0 || appStrnicmp(*Name + Offset, TEXT("skin"), 4) != 0 ||
		!appIsDigit(Name[Offset + 4]) || !appIsDigit(Name[Offset + 5]))
	{
		return 0;
	}
	return appAtoi(*Name + Offset + 4);
}

struct FSourceMaterial
{
	UMaterialInterface* Asset;
	INT Order;
};

void GatherMaterialSlots(const TArray<const ufbx_node*>& Meshes, UObject* Parent, const FFilename& Filename,
	const UFbxImportUI& Options, UBOOL bCreateAssets, TArray<TArray<INT> >& SlotsByMesh, TArray<UMaterialInterface*>& OutMaterials)
{
	TArray<FSourceMaterial> SourceOrder;
	TMap<FString, INT> ByName;
	SlotsByMesh.AddZeroed(Meshes.Num());
	for (INT Index = 0; Index < Meshes.Num(); ++Index)
	{
		const ufbx_node& Node = *Meshes(Index);
		TArray<FString> UVNames;
		GetSourceUVNames(Node, UVNames);
		TArray<UMaterialInterface*> LocalMaterials;
		TArray<FString> LocalNames;
		CreateSourceNodeMaterials(Node, Parent, Filename, Options, UVNames, LocalNames, LocalMaterials, bCreateAssets);
		check(LocalNames.Num() == INT(Node.materials.count));
		for (INT Local = 0; Local < LocalNames.Num(); ++Local)
		{
			const FString RawName(UTF8_TO_TCHAR(Node.materials.data[Local]->name.data));
			const INT* Known = ByName.Find(RawName);
			const INT SourceIndex = Known != NULL ? *Known : SourceOrder.Num();
			if (Known == NULL)
			{
				FSourceMaterial Slot;
				Slot.Asset = Options.bImportMaterials ? LocalMaterials(Local) : GEngine->DefaultMaterial;
				Slot.Order = GetSkinOrder(RawName);
				SourceOrder.AddItem(Slot);
				ByName.Set(RawName, SourceIndex);
			}
			SlotsByMesh(Index).AddItem(SourceIndex);
		}
	}
	if (SourceOrder.Num() == 0)
	{
		OutMaterials.AddItem(GEngine->DefaultMaterial);
		return;
	}
	// A source index is used by face material data. The destination mapping is the inverse of the order list.
	TArray<INT> Sorted;
	for (INT Source = 0; Source < SourceOrder.Num(); ++Source)
	{
		INT Dest = Sorted.Num();
		while (Dest > 0 && SourceOrder(Sorted(Dest - 1)).Order > SourceOrder(Source).Order)
		{
			--Dest;
		}
		Sorted.InsertItem(Source, Dest);
	}
	TArray<INT> Destinations;
	Destinations.Add(Sorted.Num());
	for (INT Dest = 0; Dest < Sorted.Num(); ++Dest)
	{
		const INT Source = Sorted(Dest);
		Destinations(Source) = Dest;
		OutMaterials.AddItem(SourceOrder(Source).Asset);
	}
	for (INT Index = 0; Index < SlotsByMesh.Num(); ++Index)
	{
		for (INT Local = 0; Local < SlotsByMesh(Index).Num(); ++Local)
		{
			SlotsByMesh(Index)(Local) = Destinations(SlotsByMesh(Index)(Local));
		}
	}
}
}

INT FSkeletalSourceGroup::NumLODs() const
{
	INT LodCount = 1;
	for (INT Index = 0; Index < Nodes.Num(); ++Index)
	{
		if (ufbx_as_lod_group(Nodes(Index)->attrib) != NULL)
		{
			LodCount = Max(LodCount, INT(Nodes(Index)->children.count));
		}
	}
	return LodCount;
}

UBOOL FSkeletalSourceGroup::GetLOD(INT Index, TArray<const ufbx_node*>& Meshes) const
{
	for (INT Node = 0; Node < Nodes.Num(); ++Node)
	{
		const ufbx_node* Mesh = Nodes(Node);
		if (ufbx_as_lod_group(Mesh->attrib) != NULL)
		{
			if (Mesh->children.count == 0)
			{
				return FALSE;
			}
			Mesh = Mesh->children.data[Min(size_t(Index), Mesh->children.count - 1)];
		}
		if (Mesh->mesh == NULL)
		{
			return FALSE;
		}
		Meshes.AddItem(Mesh);
	}
	return Meshes.Num() != 0;
}

void GatherSkeletalSourceGroups(const ufbx_scene& Scene, const UFbxImportUI& Options, UBOOL bExpandLOD,
	TArray<FSkeletalSourceGroup>& OutGroups, UBOOL bIncludeRigid)
{
	TMap<const ufbx_node*, INT> Indices;
	FindSkinnedGroups(*Scene.root_node, bExpandLOD, OutGroups, Indices);
	TSet<const ufbx_node*> SkeletonMeshes;
	for (TMap<const ufbx_node*, INT>::TConstIterator It(Indices); It; ++It)
	{
		FindBoneMeshes(*It.Key(), Options.bImportMeshesInBoneHierarchy,
			OutGroups(It.Value()).Nodes, SkeletonMeshes);
	}
	if (bIncludeRigid)
	{
		Indices.Empty();
		FindRigidGroups(*Scene.root_node, bExpandLOD, SkeletonMeshes, OutGroups, Indices);
	}
}

UBOOL ReadSkeletalMeshData(const ufbx_scene& Scene, const TArray<const ufbx_node*>& Meshes,
	UObject* Parent, const FFilename& Filename, const UFbxImportUI& Options,
	const TArray<const ufbx_blend_shape*>* Shapes, FSourceSkeleton& Skeleton,
	FSkeletalMeshBinaryImport& Output, TArray<UMaterialInterface*>& Materials, UBOOL bCreateAssets)
{
	UBOOL bChangedReferencePose = FALSE;
	if (!Skeleton.Build(Scene, Meshes, Options.bUseT0AsRefPose, Options.bImportRigidAnimation, Output, bChangedReferencePose, Shapes != NULL))
	{
		return FALSE;
	}
	TArray<TArray<INT> > Slots;
	GatherMaterialSlots(Meshes, Parent, Filename, Options, Shapes == NULL && bCreateAssets, Slots, Materials);
	for (INT Index = 0; Index < Meshes.Num(); ++Index)
	{
		const ufbx_node& Mesh = *Meshes(Index);
		const ufbx_blend_shape* Shape = Shapes != NULL ? (*Shapes)(Index) : NULL;
		const INT BaseVertex = Output.Points.Num();
		if (!AppendSkeletalGeometry(Mesh, Shape, Slots(Index), Options.bOverrideTangents,
				Options.bSplitNonMatchingTriangles, Output) ||
			!Skeleton.AppendInfluences(Mesh, BaseVertex, Output) ||
			(bChangedReferencePose && !Skeleton.ApplyFrameZeroToPoints(Mesh, Shape, BaseVertex, Output)))
		{
			return FALSE;
		}
	}
	return TRUE;
}
}

#endif
