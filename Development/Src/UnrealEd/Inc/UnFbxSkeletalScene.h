#pragma once

struct ufbx_node;
struct ufbx_scene;
struct ufbx_blend_shape;
class FSkeletalMeshBinaryImport;
class UFbxImportUI;

namespace UnFbx
{
class FSourceSkeleton;

struct FSkeletalSourceGroup
{
	explicit FSkeletalSourceGroup(const ufbx_node* InRoot) : Root(InRoot) {}

	const ufbx_node* Root;
	TArray<const ufbx_node*> Nodes;

	INT NumLODs() const;
	UBOOL GetLOD(INT Index, TArray<const ufbx_node*>& Meshes) const;
};

void GatherSkeletalSourceGroups(const ufbx_scene& Scene, const UFbxImportUI& Options, UBOOL bExpandLOD,
	TArray<FSkeletalSourceGroup>& OutGroups, UBOOL bIncludeRigid);

UBOOL ReadSkeletalMeshData(const ufbx_scene& Scene, const TArray<const ufbx_node*>& Meshes,
	UObject* Parent, const FFilename& Filename, const UFbxImportUI& Options,
	const TArray<const ufbx_blend_shape*>* Shapes, FSourceSkeleton& Skeleton,
	FSkeletalMeshBinaryImport& Output, TArray<UMaterialInterface*>& Materials, UBOOL bCreateAssets = TRUE);
}
