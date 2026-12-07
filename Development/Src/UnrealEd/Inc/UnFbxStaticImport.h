#pragma once

#include "UnFbxSource.h"

struct ufbx_node;
class UFbxImportUI;
class UStaticMesh;
class FStaticMeshElement;

namespace UnFbx
{
#if UE3_RETAIL_TD
// Manifest-owned slots stay distinct even when the FBX has empty sections or repeated materials.
struct FAuthoredStaticLOD
{
	FString Filename;
	INT UVChannels;
	TArray<FStaticMeshElement> Sections;
};

UBOOL ImportAuthoredStaticMesh(UStaticMesh& Mesh, const TArray<FAuthoredStaticLOD>& Sources,
	FFeedbackContext& Warn);
UBOOL ReadStaticLOD(const TCHAR* Text, const FString& TextFilename, TArray<FAuthoredStaticLOD>& Sources);
UBOOL ReadStaticSection(const TCHAR* Text, TArray<FAuthoredStaticLOD>& Sources);
#endif

UObject* ImportStaticScene(const TCHAR* Filename, UObject* InParent, FName InName,
	EObjectFlags Flags, const UFbxImportUI& Options, FFeedbackContext& Warn);
UBOOL ReimportStaticScene(UStaticMesh& Mesh, const TCHAR* Filename, const UFbxImportUI& Options,
	FFeedbackContext& Warn);

class FStaticLodSource
{
public:
	UBOOL Load(const FFilename& Filename, FFeedbackContext& Warn);
	INT NumSourceLODs() const { return RenderByLOD.Num(); }
	UStaticMesh* BuildTransientLOD(INT SourceIndex, const UFbxImportUI& Options) const;

private:
	FSourceScene Scene;
	FFilename SourceFilename;
	TArray<TArray<const ufbx_node*> > RenderByLOD;
	TArray<const ufbx_node*> Collision;
};

FString MakeImportName(const char* Utf8Name);
void CreateSourceNodeMaterials(const ufbx_node& Node, UObject* Parent, const FFilename& Filename,
	const UFbxImportUI& Options, const TArray<FString>& UVNames, TArray<FString>& Names,
	TArray<UMaterialInterface*>& Materials, UBOOL bAllowNewAssets);
}
