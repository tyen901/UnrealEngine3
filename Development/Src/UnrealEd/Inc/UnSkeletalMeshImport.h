#pragma once

class FSkeletalMeshBinaryImport;
class FSkelMeshOptionalImportData;
class UMaterialInterface;
class USkeletalMesh;

UBOOL BuildSkeletalMeshFromImportData(USkeletalMesh* Mesh, FSkeletalMeshBinaryImport& ImportData,
	FSkelMeshOptionalImportData* OptionalImportData, UBOOL bYUp,
	const TArray<UMaterialInterface*>* Materials = NULL, const TArray<FName>* BoneNames = NULL, INT RootDepth = 1);

void FinalizeSkeletalMeshImport(USkeletalMesh* Mesh);

namespace UE3::RetailEditor
{
// Transfer the single LOD built by a native import factory into an existing edit.
UBOOL AppendSkeletalMeshLOD(USkeletalMesh& Mesh, USkeletalMesh& ImportedLOD, const TArray<INT>& MaterialMap);
}
