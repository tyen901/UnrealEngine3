#pragma once

struct ufbx_scene;
struct ufbx_node;
struct ufbx_blend_shape;
class FSkeletalMeshBinaryImport;
class UFbxImportUI;

namespace UnFbx
{
const ufbx_node* FindSourceSkeletonRoot(const ufbx_node& Node);
void GatherSourceBones(const ufbx_node& Root, TArray<const ufbx_node*>& Bones);
FString GetSourceBoneName(const ufbx_node& Node);

UBOOL AppendSkeletalGeometry(const ufbx_node& Node, const ufbx_blend_shape* Shape,
	const TArray<INT>& MaterialSlots, UBOOL bOverrideTangents, UBOOL bSplitNonMatchingTriangles,
	FSkeletalMeshBinaryImport& Output);

class FSourceSkeleton
{
public:
	FSourceSkeleton();
	~FSourceSkeleton();
	UBOOL Build(const ufbx_scene& Scene, const TArray<const ufbx_node*>& Meshes, UBOOL bUseT0AsRefPose, UBOOL bImportRigidAnimation,
		FSkeletalMeshBinaryImport& Output, UBOOL& bChangedReferencePose, UBOOL bSuppressMissingBindPose);
	UBOOL AppendInfluences(const ufbx_node& Mesh, INT BaseVertex, FSkeletalMeshBinaryImport& Output) const;

	UBOOL ApplyFrameZeroToPoints(const ufbx_node& Mesh, const ufbx_blend_shape* Shape,
		INT BaseVertex, FSkeletalMeshBinaryImport& Output) const;
	const TArray<const ufbx_node*>& OrderedBones() const { return Bones; }

private:
	FSourceSkeleton(const FSourceSkeleton&);
	FSourceSkeleton& operator=(const FSourceSkeleton&);
	ufbx_scene* FrameZero;
	TArray<const ufbx_node*> Bones;
	TMap<const ufbx_node*, INT> BoneIndices;
};
}
