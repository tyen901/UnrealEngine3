#pragma once

#include "UnFbxMeshDocument.h"

namespace UnFbx
{
	UBOOL AddSkeleton(FMeshDocument& Document, const USkeletalMesh& Mesh, ufbxw_node Parent, TArray<ufbxw_node>& Bones);
	class FAssetDocument;
	UBOOL AddSkinnedGeometry(FAssetDocument& Document, const USkeletalMesh& Mesh, ufbxw_node Parent, const TArray<ufbxw_node>& Bones);
}
