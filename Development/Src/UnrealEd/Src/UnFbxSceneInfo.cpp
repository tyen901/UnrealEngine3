#include "UnrealEd.h"

#if WITH_FBX && UE3_GENERIC_EDITOR
#include "UnFbxSource.h"
#include "UnFbxSourceData.h"

namespace UnFbx
{
namespace
{
INT AddSkeletonNodes(const ufbx_node& Root, TSet<const ufbx_element*>& SkeletonNodes)
{
	TArray<const ufbx_node*> Nodes;
	Nodes.AddItem(&Root);
	for (INT Index = 0; Index < Nodes.Num(); ++Index)
	{
		const ufbx_node& Node = *Nodes(Index);
		SkeletonNodes.Add(&Node.element);
		for (const ufbx_node* Child : Node.children)
		{
			Nodes.AddItem(Child);
		}
	}
	return Nodes.Num() - 1;
}

DOUBLE GetAnimationFrames(const ufbx_anim_stack& Take, const TSet<const ufbx_element*>& SkeletonNodes, DOUBLE FrameRate)
{
	if (!Take.layers.count)
	{
		return 0;
	}

	// The legacy scene dialog used the first take's first layer and its skeleton intervals.
	DOUBLE Begin = BIG_NUMBER;
	DOUBLE End = -BIG_NUMBER;
	for (const ufbx_anim_prop& Property : Take.layers.data[0]->anim_props)
	{
		if (!SkeletonNodes.Contains(Property.element))
		{
			continue;
		}
		for (const ufbx_anim_curve* Curve : Property.anim_value->curves)
		{
			if (Curve && Curve->keyframes.count)
			{
				Begin = Min(Begin, Curve->keyframes.data[0].time);
				End = Max(End, Curve->keyframes.data[Curve->keyframes.count - 1].time);
			}
		}
	}
	return End > Begin ? static_cast<FLOAT>(static_cast<INT64>((End - Begin) * 1000.0)) / 1000.f * FrameRate : 0;
}
}

void DescribeSourceScene(const FSourceScene& Source, FbxSceneInfo& Info)
{
	const ufbx_scene& Scene = *Source.Get();
	Info = FbxSceneInfo();
	Info.TotalMaterialNum = static_cast<INT>(Scene.materials.count);
	Info.TotalTextureNum = static_cast<INT>(Scene.textures.count);
	Info.FrameRate = Scene.settings.frames_per_second;

	TSet<const ufbx_element*> SkeletonNodes;
	for (const ufbx_mesh* Mesh : Scene.meshes)
	{
		if (!Mesh->instances.count)
		{
			continue;
		}

		const ufbx_node& Node = *Mesh->instances.data[0];
		FbxMeshInfo MeshInfo = {};
		MeshInfo.Name = UTF8_TO_TCHAR(Node.name.data);
		MeshInfo.FaceNum = static_cast<INT>(Mesh->num_faces);
		MeshInfo.VertexNum = static_cast<INT>(Mesh->num_vertices);
		MeshInfo.MaterialNum = static_cast<INT>(Node.materials.count);
		MeshInfo.bTriangulated = TRUE;
		for (const ufbx_face& Face : Mesh->faces)
		{
			if (Face.num_indices != 3)
			{
				MeshInfo.bTriangulated = FALSE;
				break;
			}
		}

		if (Node.parent && Node.parent->attrib && Node.parent->attrib->type == UFBX_ELEMENT_LOD_GROUP)
		{
			MeshInfo.LODGroup = UTF8_TO_TCHAR(Node.parent->name.data);
			for (size_t Index = 0; Index < Node.parent->children.count; ++Index)
			{
				if (Node.parent->children.data[Index] == &Node)
				{
					MeshInfo.LODLevel = static_cast<INT>(Index);
					break;
				}
			}
		}

		if (Mesh->skin_deformers.count)
		{
			++Info.SkinnedMeshNum;
			MeshInfo.bIsSkelMesh = TRUE;
			for (const ufbx_blend_deformer* Blend : Mesh->blend_deformers)
			{
				for (const ufbx_blend_channel* Channel : Blend->channels)
				{
					MeshInfo.MorphNum += static_cast<INT>(Channel->keyframes.count);
				}
			}

			const ufbx_skin_deformer& Skin = *Mesh->skin_deformers.data[0];
			const ufbx_node* Root = Skin.clusters.count ? Skin.clusters.data[0]->bone_node : NULL;
			if (Root)
			{
				while (Root->parent && Root->parent->bone)
				{
					Root = Root->parent;
				}
				MeshInfo.SkeletonRoot = UTF8_TO_TCHAR(Root->name.data);
				MeshInfo.SkeletonElemNum = AddSkeletonNodes(*Root, SkeletonNodes);
			}
		}
		else
		{
			++Info.NonSkinnedMeshNum;
		}
		Info.MeshInfo.AddItem(MeshInfo);
	}
	Info.TotalGeometryNum = Info.MeshInfo.Num();

	if (Scene.anim_stacks.count)
	{
		const ufbx_anim_stack& Take = *Scene.anim_stacks.data[0];
		Info.TakeName = UTF8_TO_TCHAR(Take.name.data);
		Info.TotalTime = GetAnimationFrames(Take, SkeletonNodes, Info.FrameRate);
	}
}
}
#endif
