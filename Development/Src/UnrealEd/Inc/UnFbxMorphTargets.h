#pragma once

struct ufbx_blend_shape;
struct ufbx_blend_channel;
struct ufbx_blend_deformer;
struct ufbx_node;
struct ufbx_scene;
class UFbxImportUI;

namespace UnFbx
{
struct FSourceMorphTarget
{
	FName Name;
	TArray<const ufbx_blend_shape*> Shapes;
};

FName GetMorphChannelName(const ufbx_blend_deformer& Deformer, const ufbx_blend_channel& Channel);
UBOOL GatherMorphTargets(const TArray<const ufbx_node*>& Meshes, TArray<FSourceMorphTarget>& Targets,
	FFeedbackContext& Warn);
UBOOL BuildMorphTargets(const ufbx_scene& Scene, const TArray<const ufbx_node*>& Meshes, UMorphTargetSet& Set,
	const FFilename& Filename, const UFbxImportUI& Options, INT Lod, const TArray<FSourceMorphTarget>& Targets,
	FFeedbackContext& Warn);
}
