#pragma once

#include "UnFbxMeshDocument.h"

namespace UnFbx
{
	inline ufbxw_vec3 ToWriteVector(FVector V)
	{
		const ufbxw_vec3 Result = { V.X, V.Y, V.Z };
		return Result;
	}

	FVector GetExportMaterialColor(FColorMaterialInput& Input);
	class FAssetDocument : public FMeshDocument
	{
		TMap<UMaterial*, ufbxw_material> SharedMaterials;
	public:
		ufbxw_material Material(UMaterial* Source, const char* NumberedFallback = NULL);
	};
	UBOOL AddStaticGeometry(FAssetDocument& Document, UStaticMesh& Mesh, INT LODIndex, INT UVChannel,
		ufbxw_node ExistingNode = ufbxw_null_node, FColorVertexBuffer* OverrideColor = NULL,
		const TArray<UMaterialInterface*>* MaterialOrder = NULL, UBOOL bSectionSlots = FALSE);
	UBOOL SaveDocument(FMeshDocument& Document, FArchive& Destination, const FString& Name, FFeedbackContext& Warn);
}
