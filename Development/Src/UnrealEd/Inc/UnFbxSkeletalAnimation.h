#pragma once

struct ufbx_node;
struct ufbx_scene;
class UFbxImportUI;

namespace UnFbx
{
UBOOL ImportSkeletalAnimations(const ufbx_scene& Scene, USkeletalMesh& Mesh,
	const TArray<const ufbx_node*>& OrderedBones, const TArray<const ufbx_node*>& MeshNodes,
	UObject* Parent, const FFilename& Filename, UBOOL bResample, UBOOL bImportMorphTracks,
	FFeedbackContext& Warn, UAnimSet* AnimSet = NULL);
UBOOL ImportSkeletalMorphTargets(const ufbx_scene& Scene, const TArray<const ufbx_node*>& Meshes,
	USkeletalMesh& Base, const FFilename& Filename, const UFbxImportUI& Options, INT Lod, FFeedbackContext& Warn);
}
