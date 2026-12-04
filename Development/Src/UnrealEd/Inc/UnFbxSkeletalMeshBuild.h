#pragma once

class FSkeletalMeshBinaryImport;
class FSkelMeshOptionalImportData;
class USkeletalMesh;
class UMaterialInterface;
struct ExistingSkelMeshData;

namespace UnFbx
{
USkeletalMesh* CreateSkeletalMeshImportTarget(UObject* Parent, FName Name, EObjectFlags Flags,
	const TCHAR* Filename, UBOOL bPreserveExisting, ExistingSkelMeshData*& ExistingData);
UBOOL BuildSkeletalMeshFromImportData(USkeletalMesh& Mesh, FSkeletalMeshBinaryImport& ImportData,
	ExistingSkelMeshData* ExistingData, FSkelMeshOptionalImportData* OptionalImportData, UBOOL bCreateRenderData,
	const TArray<UMaterialInterface*>* Materials = NULL);

UBOOL SkeletalFacesShareSmoothing(FSkeletalMeshBinaryImport& ImportData, INT Face1, INT Face2);
INT SplitSkeletalSmoothingGroups(FSkeletalMeshBinaryImport& ImportData);
UBOOL InstallSkeletalMeshLOD(USkeletalMesh* LodMesh, USkeletalMesh* BaseMesh, INT LodIndex);
}
