#include "UnFbxSource.h"
#include "UnFbxSourceData.h"

namespace UnFbx
{
FSourceScene::~FSourceScene()
{
	Reset();
}

bool FSourceScene::Load(const char* Utf8Filename, ESceneContent Content, ufbx_error* OutError)
{
	Reset();
	ufbx_load_opts Options = {};
	Options.file_format = UFBX_FILE_FORMAT_FBX;
	if (Content == ESceneContent::MetadataOnly)
	{
		Options.ignore_geometry = true;
		Options.ignore_animation = true;
		Options.ignore_embedded = true;
		Options.skip_skin_vertices = true;
	}
	else
	{
		// Match the editor's MayaZUp conversion before its handedness flip.
		Options.target_axes = ufbx_axes_right_handed_z_up;
	}

	Scene = ufbx_load_file(Utf8Filename, &Options, OutError);
	return Scene != nullptr;
}

void FSourceScene::Reset()
{
	ufbx_free_scene(Scene);
	Scene = nullptr;
}

ESourceMeshKind DetectSourceMesh(const char* Utf8Filename)
{
	FSourceScene Source;
	if (!Source.Load(Utf8Filename, ESceneContent::MetadataOnly))
	{
		return ESourceMeshKind::Invalid;
	}

	const ufbx_scene& Scene = *Source.Get();
	const bool bHasDeformer = Scene.skin_deformers.count != 0 || Scene.skin_clusters.count != 0 ||
		Scene.blend_deformers.count != 0 || Scene.blend_channels.count != 0 ||
		Scene.cache_deformers.count != 0;
	return bHasDeformer ? ESourceMeshKind::Deformed : ESourceMeshKind::Static;
}
}
