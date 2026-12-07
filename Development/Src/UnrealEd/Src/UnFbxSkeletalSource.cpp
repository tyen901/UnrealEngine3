#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "UnSkeletalMesh.h"
#else
#include "UnrealEd.h"
#endif

#if WITH_FBX || UE3_RETAIL_TD

#include "EngineAnimClasses.h"
#include "AnimationEncodingFormat.h"
#include "SkelImport.h"
#include "UnFbxStaticImport.h"
#include "UnFbxSkeletalSource.h"
#include "UnFbxSourceTransform.h"

namespace UnFbx
{
namespace
{
UBOOL IsBoneNode(const ufbx_node& Node)
{
	return Node.bone != NULL || Node.mesh != NULL || Node.attrib_type == UFBX_ELEMENT_EMPTY;
}

const ufbx_node* FindRoot(const ufbx_node* Node)
{
	while (Node->parent != NULL && !Node->parent->is_root && IsBoneNode(*Node->parent))
	{
		if (Node->parent->mesh != NULL && Node->parent->mesh->skin_deformers.count != 0)
		{
			break;
		}
		Node = Node->parent;
	}
	return Node;
}

void GatherBones(const ufbx_node& Node, TArray<const ufbx_node*>& Bones, TMap<const ufbx_node*, INT>& Indices)
{
	if (!IsBoneNode(Node) || Indices.Find(&Node) != NULL)
	{
		return;
	}
	Indices.Set(&Node, Bones.AddItem(&Node));
	for (size_t Index = 0; Index < Node.children.count; ++Index)
	{
		GatherBones(*Node.children.data[Index], Bones, Indices);
	}
}

const ufbx_skin_deformer* Skin(const ufbx_node& Node)
{
	return Node.mesh != NULL && Node.mesh->skin_deformers.count != 0 ? Node.mesh->skin_deformers.data[0] : NULL;
}

UBOOL MatricesMatch(const ufbx_matrix& A, const ufbx_matrix& B, DOUBLE Tolerance)
{
	for (INT Index = 0; Index < ARRAY_COUNT(A.v); ++Index)
	{
		if (Abs(A.v[Index] - B.v[Index]) > Tolerance)
		{
			return FALSE;
		}
	}
	return TRUE;
}

UBOOL HasPoseParents(const ufbx_pose& Pose, const ufbx_node& Node, const ufbx_node& Stop)
{
	for (const ufbx_node* Parent = Node.parent; Parent != NULL && !Parent->is_root; Parent = Parent->parent)
	{
		if (ufbx_get_bone_pose(&Pose, Parent) == NULL)
		{
			return FALSE;
		}
		if (Parent == &Stop)
		{
			break;
		}
	}
	return TRUE;
}

UBOOL IsMeshBindPose(const ufbx_pose& Pose, const TArray<const ufbx_node*>& Meshes)
{
	if (!Pose.is_bind_pose)
	{
		return FALSE;
	}
	const ufbx_node& Stop = *Meshes(0);
	for (size_t Index = 0; Index < Pose.bone_poses.count; ++Index)
	{
		if (!HasPoseParents(Pose, *Pose.bone_poses.data[Index].bone_node, Stop))
		{
			return FALSE;
		}
	}
	const DOUBLE BindMatrixTolerance = 0.0001;
	for (INT Index = 0; Index < Meshes.Num(); ++Index)
	{
		const ufbx_node& Mesh = *Meshes(Index);
		const ufbx_bone_pose* MeshPose = ufbx_get_bone_pose(&Pose, &Mesh);
		if (MeshPose == NULL)
		{
			return FALSE;
		}
		for (size_t SkinIndex = 0; SkinIndex < Mesh.mesh->skin_deformers.count; ++SkinIndex)
		{
			const ufbx_skin_deformer& Deformer = *Mesh.mesh->skin_deformers.data[SkinIndex];
			for (size_t ClusterIndex = 0; ClusterIndex < Deformer.clusters.count; ++ClusterIndex)
			{
				const ufbx_skin_cluster& Cluster = *Deformer.clusters.data[ClusterIndex];
				const ufbx_bone_pose* BonePose = ufbx_get_bone_pose(&Pose, Cluster.bone_node);
				if (BonePose == NULL)
				{
					return FALSE;
				}
				const ufbx_matrix WorldToBone = ufbx_matrix_invert(&BonePose->bone_to_world);
				const ufbx_matrix Relative = ufbx_matrix_mul(&WorldToBone, &MeshPose->bone_to_world);
				if (!MatricesMatch(Relative, Cluster.mesh_node_to_bone, BindMatrixTolerance))
				{
					return FALSE;
				}
			}
		}
	}
	return TRUE;
}

const ufbx_matrix* GetBindMatrix(const TArray<const ufbx_pose*>& ValidPoses, const ufbx_node& Bone)
{
	for (INT Index = 0; Index < ValidPoses.Num(); ++Index)
	{
		if (const ufbx_bone_pose* Found = ufbx_get_bone_pose(ValidPoses(Index), &Bone))
		{
			return &Found->bone_to_world;
		}
	}
	return NULL;
}

}

FSourceSkeleton::FSourceSkeleton()
	: FrameZero(NULL)
{
}

FSourceSkeleton::~FSourceSkeleton()
{
	ufbx_free_scene(FrameZero);
}

const ufbx_node* FindSourceSkeletonRoot(const ufbx_node& Node)
{
	return FindRoot(&Node);
}

void GatherSourceBones(const ufbx_node& Root, TArray<const ufbx_node*>& Bones)
{
	TMap<const ufbx_node*, INT> Indices;
	for (INT Index = 0; Index < Bones.Num(); ++Index)
	{
		Indices.Set(Bones(Index), Index);
	}
	GatherBones(Root, Bones, Indices);
}

FString GetSourceBoneName(const ufbx_node& Node)
{
	#if UE3_RETAIL_TD
	const FString CleanName = UTF8_TO_TCHAR(Node.name.data);
#else
	const FString CleanName = MakeImportName(Node.name.data);
#endif
	ANSICHAR Raw[ARRAY_COUNT(((VBone*)NULL)->Name)];
	appStrcpyANSI(Raw, ARRAY_COUNT(Raw), TCHAR_TO_ANSI(*CleanName));
	return FSkeletalMeshBinaryImport::FixupBoneName(Raw);
}

UBOOL FSourceSkeleton::Build(const ufbx_scene& Scene, const TArray<const ufbx_node*>& Meshes,
	UBOOL bUseT0AsRefPose, UBOOL bImportRigidAnimation, FSkeletalMeshBinaryImport& Output, UBOOL& bChangedReferencePose,
	UBOOL bSuppressMissingBindPose)
{
	ufbx_free_scene(FrameZero);
	FrameZero = NULL;
	Bones.Empty();
	BoneIndices.Empty();
	bChangedReferencePose = FALSE;
	if (Meshes.Num() == 0 || Output.RefBonesBinary.Num() != 0)
	{
		return FALSE;
	}

	for (INT Index = 0; Index < Meshes.Num(); ++Index)
	{
		if (Meshes(Index) == NULL || Meshes(Index)->mesh == NULL)
		{
			return FALSE;
		}
	}
	TArray<const ufbx_node*> Roots;
	TArray<const ufbx_pose*> ValidPoses;
	TMap<const ufbx_node*, const ufbx_skin_cluster*> Clusters;
	if (Skin(*Meshes(0)) == NULL)
	{
		Roots.AddItem(FindRoot(Meshes(0)));
	}
	else
	{
		for (INT MeshIndex = 0; MeshIndex < Meshes.Num(); ++MeshIndex)
		{
			const ufbx_node& Mesh = *Meshes(MeshIndex);
			for (size_t SkinIndex = 0; SkinIndex < Mesh.mesh->skin_deformers.count; ++SkinIndex)
			{
				const ufbx_skin_deformer& Deformer = *Mesh.mesh->skin_deformers.data[SkinIndex];
				for (size_t Index = 0; Index < Deformer.clusters.count; ++Index)
				{
					const ufbx_skin_cluster* Cluster = Deformer.clusters.data[Index];
					if (Cluster->bone_node != NULL)
					{
						if (Clusters.Find(Cluster->bone_node) == NULL)
						{
							Clusters.Set(Cluster->bone_node, Cluster);
						}
						Roots.AddUniqueItem(FindRoot(Cluster->bone_node));
					}
				}
			}
		}
		if (Roots.Num() == 0)
		{
			warnf(NAME_Error, TEXT("The imported FBX skeletal mesh has no associated clusters."));
			return FALSE;
		}
		for (size_t Index = 0; Index < Scene.poses.count; ++Index)
		{
			const ufbx_pose* Pose = Scene.poses.data[Index];
			if (IsMeshBindPose(*Pose, Meshes))
			{
				ValidPoses.AddItem(Pose);
			}
		}
	}
	for (INT Root = 0; Root < Roots.Num(); ++Root)
	{
		GatherBones(*Roots(Root), Bones, BoneIndices);
	}
	#if UE3_RETAIL_TD
	if (Bones.Num() && ufbx_find_prop(&Bones(0)->props, "UE3_BoneIndex"))
	{
		TArray<const ufbx_node*> Ordered;
		Ordered.AddZeroed(Bones.Num());
		for (INT B = 0; B < Bones.Num(); ++B)
		{
			const INT Index = INT(ufbx_find_int(&Bones(B)->props, "UE3_BoneIndex", -1));
			if (!Ordered.IsValidIndex(Index) || Ordered(Index)) return FALSE;
			Ordered(Index) = Bones(B);
			BoneIndices.Set(Bones(B), Index);
		}
		for (INT B = 1; B < Ordered.Num(); ++B)
		{
			const INT* Parent = BoneIndices.Find(Ordered(B)->parent);
			if (!Parent || *Parent >= B) return FALSE;
		}
		Exchange(Bones, Ordered);
	}
#endif
	if (Bones.Num() == 0 || Bones.Num() > MAX_BONES)
	{
		warnf(NAME_Error, LocalizeSecure(LocalizeUnrealEd("SkelMeshImporter_MaxBonesExceededError"),
			UTF8_TO_TCHAR(Meshes(0)->name.data), Bones.Num(), MAX_BONES));
		return FALSE;
	}

	if (bUseT0AsRefPose)
	{
		ufbx_error Error;
		FrameZero = ufbx_evaluate_scene(&Scene, Scene.anim, 0, NULL, &Error);
		if (FrameZero == NULL)
		{
			char Message[1024];
			ufbx_format_error(Message, sizeof(Message), &Error);
			warnf(NAME_Error, TEXT("Could not evaluate the FBX reference pose: %s"), UTF8_TO_TCHAR(Message));
			return FALSE;
		}
	}

	TArray<ufbx_matrix> ReferenceWorld;
	TArray<VBone> OutputBones;
	TArray<FString> Names;
	FString MissingBindPoses;
	UBOOL bNonIdentityScale = FALSE;
	for (INT Index = 0; Index < Bones.Num(); ++Index)
	{
		const ufbx_node& Node = *Bones(Index);
		const ufbx_matrix* Bind = GetBindMatrix(ValidPoses, Node);
		if (Bind == NULL)
		{
			if (!bUseT0AsRefPose && !bSuppressMissingBindPose && Clusters.Num() != 0)
			{
				MissingBindPoses += FString(UTF8_TO_TCHAR(Node.name.data)) + TEXT("\n");
			}
			if (const ufbx_skin_cluster* const* Found = Clusters.Find(&Node))
			{
				Bind = &(*Found)->bind_to_world;
			}
			else
			{
				Bind = &Node.node_to_world;
			}
		}
		ufbx_matrix World = *Bind;
		if (FrameZero != NULL)
		{
			World = FrameZero->nodes.data[Node.typed_id]->node_to_world;
			bChangedReferencePose |= !MatricesMatch(World, *Bind, 0.0);
		}
		ReferenceWorld.AddItem(World);
		const INT* Lookup = BoneIndices.Find(Node.parent);
		const INT Parent = Index != 0 && Lookup != NULL ? *Lookup : 0;
		ufbx_matrix Local = World;
		if (Index != 0)
		{
			const ufbx_matrix Inverse = ufbx_matrix_invert(&ReferenceWorld(Parent));
			Local = ufbx_matrix_mul(&Inverse, &World);
		}
		ufbx_transform Transform = ufbx_matrix_to_transform(&Local);
		bNonIdentityScale |= ApplySourceParentScale(Transform, World, ReferenceWorld(Parent),
			Index != 0, bImportRigidAnimation != FALSE);

		VBone Bone = {};
		const FString Name = GetSourceBoneName(Node);
		if (Names.ContainsItem(Name))
		{
			warnf(NAME_Error, TEXT("Duplicate FBX bone name '%s'."), *Name);
			return FALSE;
		}
		Names.AddItem(Name);
		appStrcpyANSI(Bone.Name, ARRAY_COUNT(Bone.Name), TCHAR_TO_ANSI(*Name));
		Bone.ParentIndex = Parent;
		for (size_t Child = 0; Child < Node.children.count; ++Child)
		{
			if (IsBoneNode(*Node.children.data[Child]))
			{
				++Bone.NumChildren;
			}
		}
		const FLOAT Size = Node.bone == NULL ? 100.0f
			: FLOAT(ufbx_find_real(&Node.bone->props, "Size", 100.0));
		Bone.BonePos.Length = Node.bone == NULL ? 1.0f
			: FLOAT(ufbx_find_real(&Node.bone->props, "LimbLength", 1.0));
		Bone.BonePos.XSize = Bone.BonePos.YSize = Bone.BonePos.ZSize = Size;
		Bone.BonePos.Position = FVector(FLOAT(Transform.translation.x), -FLOAT(Transform.translation.y), FLOAT(Transform.translation.z));
		Bone.BonePos.Orientation = FQuat(FLOAT(Transform.rotation.x), -FLOAT(Transform.rotation.y),
			FLOAT(Transform.rotation.z), -FLOAT(Transform.rotation.w));
		OutputBones.AddItem(Bone);
	}
	if (MissingBindPoses.Len() != 0)
	{
		warnf(LocalizeSecure(LocalizeUnrealEd("Prompt_FBXImportBonesMissingFromBindPose"), *MissingBindPoses));
	}
	if (bNonIdentityScale)
	{
		warnf(LocalizeSecure(LocalizeUnrealEd("Prompt_NoIdentityScaleForBone"), UTF8_TO_TCHAR(Bones(0)->name.data)));
	}
	Output.RefBonesBinary = OutputBones;
	return TRUE;
}

UBOOL FSourceSkeleton::AppendInfluences(const ufbx_node& Node, INT BaseVertex, FSkeletalMeshBinaryImport& Output) const
{
	if (Node.mesh == NULL || BaseVertex < 0 || Node.mesh->num_vertices > size_t(MAXINT - BaseVertex))
	{
		return FALSE;
	}
	const ufbx_skin_deformer* Deformer = Skin(Node);
	if (Deformer == NULL)
	{
		const INT* Bone = BoneIndices.Find(&Node);
		if (Bone == NULL)
		{
			return FALSE;
		}
		for (size_t Index = 0; Index < Node.mesh->num_vertices; ++Index)
		{
			const VRawBoneInfluence Influence = { 1.0f, BaseVertex + INT(Index), *Bone };
			Output.Influences.AddItem(Influence);
		}
		return TRUE;
	}
	for (size_t Index = 0; Index < Deformer->clusters.count; ++Index)
	{
		const ufbx_skin_cluster& Cluster = *Deformer->clusters.data[Index];
		if (Cluster.user_data_id.length != 0 && Cluster.user_data.length != 0 &&
			appStrcmpANSI(Cluster.user_data_id.data, "Maya_ClusterHint") == 0 &&
			appStrcmpANSI(Cluster.user_data.data, "CompensationCluster") == 0)
		{
			continue;
		}
		const INT* Bone = BoneIndices.Find(Cluster.bone_node);
		if (Bone == NULL)
		{
			return FALSE;
		}
		for (size_t Weight = 0; Weight < Cluster.num_weights; ++Weight)
		{
			const uint32_t Vertex = Cluster.vertices.data[Weight];
			if (Vertex < Node.mesh->num_vertices)
			{
				const VRawBoneInfluence Influence = { FLOAT(Cluster.weights.data[Weight]), BaseVertex + INT(Vertex), *Bone };
				Output.Influences.AddItem(Influence);
			}
		}
	}
	return TRUE;
}
namespace
{
ufbx_vec3 GetShapePoint(const ufbx_mesh& Mesh, size_t Index, const ufbx_blend_shape* Shape)
{
	ufbx_vec3 Point = Mesh.vertices.data[Index];
	if (Shape != NULL)
	{
		const ufbx_vec3 Offset = ufbx_get_blend_shape_vertex_offset(Shape, Index);
		Point.x += Offset.x;
		Point.y += Offset.y;
		Point.z += Offset.z;
	}
	return Point;
}

ufbx_matrix LerpSkinLink(const ufbx_matrix& Link, DOUBLE Weight)
{
	ufbx_matrix Result;
	for (size_t Part = 0; Part < ARRAY_COUNT(Result.v); ++Part)
	{
		Result.v[Part] = ufbx_identity_matrix.v[Part] * (1.0 - Weight) + Link.v[Part] * Weight;
	}
	return Result;
}

FVector ConvertSkinPoint(const ufbx_vec3& Point)
{
	return FVector(FLOAT(Point.x), -FLOAT(Point.y), FLOAT(Point.z));
}
}

UBOOL FSourceSkeleton::ApplyFrameZeroToPoints(const ufbx_node& Node, const ufbx_blend_shape* Shape,
	INT BaseVertex, FSkeletalMeshBinaryImport& Output) const
{
	const ufbx_skin_deformer* First = Skin(Node);
	if (FrameZero == NULL || First == NULL || First->clusters.count == 0)
	{
		return TRUE;
	}

	const ufbx_skin_link_mode Mode = First->clusters.data[0]->link_mode;
	if (Mode == UFBX_SKIN_LINK_UNKNOWN)
	{
		warnf(NAME_Error, TEXT("Unrecognised FBX skin link mode in '%s'."), UTF8_TO_TCHAR(Node.name.data));
		return FALSE;
	}
	const ufbx_mesh& Mesh = *Node.mesh;
	const UBOOL bAdditive = Mode == UFBX_SKIN_LINK_ADDITIVE;
	TArray<ufbx_matrix> Product;
	TArray<ufbx_vec3> PositionSum;
	TArray<DOUBLE> Weights;
	Weights.AddZeroed(INT(Mesh.num_vertices));
	if (bAdditive)
	{
		Product.Add(INT(Mesh.num_vertices));
		for (INT Point = 0; Point < Product.Num(); ++Point)
		{
			Product(Point) = ufbx_identity_matrix;
		}
	}
	else
	{
		PositionSum.AddZeroed(INT(Mesh.num_vertices));
	}

	const ufbx_matrix MeshWorldInverse = bAdditive ? ufbx_matrix_invert(&Node.geometry_to_world) : ufbx_identity_matrix;
	for (size_t SkinIndex = 0; SkinIndex < Mesh.skin_deformers.count; ++SkinIndex)
	{
		const ufbx_skin_deformer& Deformer = *Mesh.skin_deformers.data[SkinIndex];
		for (size_t ClusterIndex = 0; ClusterIndex < Deformer.clusters.count; ++ClusterIndex)
		{
			const ufbx_skin_cluster& Cluster = *Deformer.clusters.data[ClusterIndex];
			if (Cluster.bone_node == NULL)
			{
				continue;
			}
			const ufbx_node& AnimatedBone = *FrameZero->nodes.data[Cluster.bone_node->typed_id];
			ufbx_matrix ToBindBone = ufbx_matrix_mul(&Cluster.mesh_node_to_bone, &Node.geometry_to_node);
			ufbx_matrix WorldToReference = MeshWorldInverse;
			if (bAdditive && Cluster.has_associate_bind_matrix)
			{
				if (Cluster.associate_node == NULL)
				{
					warnf(NAME_Error, TEXT("The FBX additive cluster for '%s' does not identify its associate model."),
						UTF8_TO_TCHAR(Cluster.bone_node->name.data));
					return FALSE;
				}
				const ufbx_node& AnimatedAssociate = *FrameZero->nodes.data[Cluster.associate_node->typed_id];
				WorldToReference = ufbx_matrix_invert(&AnimatedAssociate.geometry_to_world);
				const ufbx_matrix WorldToBindBone = ufbx_matrix_invert(&Cluster.bind_to_world);
				ToBindBone = ufbx_matrix_mul(&WorldToBindBone, &Cluster.associate_bind_to_world);
			}
			const ufbx_matrix GeometryToWorld = ufbx_matrix_mul(&AnimatedBone.node_to_world, &ToBindBone);
			const ufbx_matrix GeometryToReference = bAdditive ? ufbx_matrix_mul(&WorldToReference, &GeometryToWorld) : ufbx_identity_matrix;
			for (size_t Index = 0; Index < Cluster.num_weights; ++Index)
			{
				const uint32_t Vertex = Cluster.vertices.data[Index];
				const DOUBLE Weight = Cluster.weights.data[Index];
				if (Vertex >= Mesh.num_vertices || Weight == 0.0)
				{
					continue;
				}
				if (bAdditive)
				{
					const ufbx_matrix Influence = LerpSkinLink(GeometryToReference, Weight);
					Product(Vertex) = ufbx_matrix_mul(&Influence, &Product(Vertex));
					Weights(Vertex) = 1;
				}
				else
				{
					const ufbx_vec3 Point = GetShapePoint(Mesh, Vertex, Shape);
					const ufbx_vec3 Deformed = ufbx_transform_position(&GeometryToWorld, Point);
					ufbx_vec3& Sum = PositionSum(Vertex);
					Sum.x += Deformed.x * Weight;
					Sum.y += Deformed.y * Weight;
					Sum.z += Deformed.z * Weight;
					Weights(Vertex) += Weight;
				}
			}
		}
	}
	for (INT Index = 0; Index < Weights.Num(); ++Index)
	{
		const DOUBLE Weight = Weights(Index);
		if (Weight == 0.0)
		{
			continue;
		}
		ufbx_vec3 Deformed;
		if (bAdditive)
		{
			const ufbx_vec3 Point = GetShapePoint(Mesh, Index, Shape);
			const ufbx_matrix World = ufbx_matrix_mul(&Node.geometry_to_world, &Product(Index));
			Deformed = ufbx_transform_position(&World, Point);
		}
		else if (Mode == UFBX_SKIN_LINK_TOTAL_ONE)
		{
			const ufbx_vec3 Point = GetShapePoint(Mesh, Index, Shape);
			const ufbx_vec3 World = ufbx_transform_position(&Node.geometry_to_world, Point);
			Deformed.x = PositionSum(Index).x + World.x * (1.0 - Weight);
			Deformed.y = PositionSum(Index).y + World.y * (1.0 - Weight);
			Deformed.z = PositionSum(Index).z + World.z * (1.0 - Weight);
		}
		else
		{
			Deformed.x = PositionSum(Index).x / Weight;
			Deformed.y = PositionSum(Index).y / Weight;
			Deformed.z = PositionSum(Index).z / Weight;
		}
		Output.Points(BaseVertex + Index) = ConvertSkinPoint(Deformed);
	}
	return TRUE;
}
}

#endif
