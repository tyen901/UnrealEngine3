#pragma once

#include "UnFbxMeshDocument.h"
#pragma pack(push, 8)
#include "ufbx.h"
#pragma pack(pop)

namespace UnFbx
{
inline ufbx_matrix Affine(const ufbxw_matrix& M)
{
	ufbx_matrix R;
	for (int C = 0; C < 4; ++C)
		for (int Row = 0; Row < 3; ++Row)
			R.v[C*3 + Row] = M.m[C*4 + Row];
	return R;
}

inline ufbxw_matrix Affine(const ufbx_matrix& M)
{
	ufbxw_matrix R = ufbxw_identity_matrix;
	for (int C = 0; C < 4; ++C)
		for (int Row = 0; Row < 3; ++Row)
			R.m[C*4 + Row] = M.v[C*3 + Row];
	return R;
}

inline ufbxw_node AddBone(ufbxw_scene* Scene, ufbxw_node Parent, bool Root, const char* Name,
	ufbxw_vec3 Location, ufbxw_vec3 Euler)
{
	const ufbxw_node Node = ufbxw_create_node(Scene);
	const ufbxw_bone Bone = ufbxw_create_bone(Scene, Root ? UFBXW_BONE_ROOT : UFBXW_BONE_LIMB_NODE, Node);
	ufbxw_set_name(Scene, Node.id, Name);
	ufbxw_set_name(Scene, Bone.id, Name);
	if (Parent.id) ufbxw_node_set_parent(Scene, Node, Parent);
	Location.y = -Location.y;
	Euler.y = -Euler.y;
	Euler.z = -Euler.z;
	ufbxw_node_set_translation(Scene, Node, Location);
	ufbxw_node_set_rotation(Scene, Node, Euler);
	return Node;
}

inline void AddCluster(ufbxw_scene* Scene, ufbxw_skin_deformer Skin, ufbxw_bind_pose Pose,
	ufbxw_node Bone, const ufbx_matrix& MeshBind, const int32_t* Indices, const double* Weights, int Count)
{
	const ufbxw_matrix BoneBind = ufbxw_node_get_global_transform(Scene, Bone);
	const ufbx_matrix BoneWorld = Affine(BoneBind);
	const ufbx_matrix WorldToBone = ufbx_matrix_invert(&BoneWorld);
	const ufbx_matrix MeshToBone = ufbx_matrix_mul(&WorldToBone, &MeshBind);
	const ufbxw_skin_cluster Cluster = ufbxw_create_skin_cluster(Scene, Skin, Bone);
	ufbxw_skin_cluster_set_link_mode(Scene, Cluster, UFBXW_CLUSTER_LINK_TOTAL_ONE);
	ufbxw_skin_cluster_set_weights(Scene, Cluster, ufbxw_copy_int_array(Scene, Indices, Count),
		ufbxw_copy_real_array(Scene, Weights, Count));
	ufbxw_skin_cluster_set_transform(Scene, Cluster, Affine(MeshToBone));
	ufbxw_skin_cluster_set_link_transform(Scene, Cluster, BoneBind);
	ufbxw_bind_pose_add_node(Scene, Pose, Bone, BoneBind);
}
}
