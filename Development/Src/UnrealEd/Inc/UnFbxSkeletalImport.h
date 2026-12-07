#pragma once

#include "UnFbxSource.h"
#include "UnFbxSkeletalScene.h"

class UFbxImportUI;
class UMorphTargetSet;
class USkeletalMesh;
class FSkelMeshOptionalImportData;

namespace UnFbx
{
#if UE3_RETAIL_TD
USkeletalMesh* ImportAuthoredSkeletalMesh(UObject* Outer, FName Name, EObjectFlags Flags,
	const FString& Filename, INT LODCount, FFeedbackContext& Warn);
UBOOL ImportAuthoredMorphTargets(UMorphTargetSet& Set, FFeedbackContext& Warn);
#endif

UObject* ImportSkeletalScene(const TCHAR* Filename, UObject* Parent, FName Name, EObjectFlags Flags,
	const UFbxImportUI& Options, FFeedbackContext& Warn);
UBOOL ReimportSkeletalScene(USkeletalMesh& Mesh, const TCHAR* Filename, const UFbxImportUI& Options,
	FFeedbackContext& Warn);

class FSkeletalLODSource
{
public:
	UBOOL Load(const FFilename& Filename, const UFbxImportUI& Options, FFeedbackContext& Warn,
		UBOOL bExpandLOD = FALSE, UBOOL bIncludeRigid = FALSE);
	INT NumGroups() const { return Groups.Num(); }
	INT NumSourceLODs() const { return Groups.Num() != 0 ? Groups(0).NumLODs() : 0; }
	UBOOL ReadWeightData(const UFbxImportUI& Options, FSkeletalMeshBinaryImport& Weights) const;
	USkeletalMesh* BuildTransientLOD(INT SourceIndex, const UFbxImportUI& Options,
		FSkelMeshOptionalImportData* ExtraWeights = NULL) const;

private:
	FSourceScene Source;
	FFilename Filename;
	TArray<FSkeletalSourceGroup> Groups;
};
}
