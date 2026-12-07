#pragma once

class UMorphTargetSet;

namespace UnFbx
{
#if UE3_RETAIL_TD
	inline UBOOL IsSkeletalInterchangeProperty(UObject* Owner, UProperty* Property)
	{
		if (!Owner || !Owner->IsA(USkeletalMesh::StaticClass()) || Property->GetOuter() != USkeletalMesh::StaticClass())
			return FALSE;
		const FName Name = Property->GetFName();
		static const FName Materials(TEXT("Materials")), Origin(TEXT("Origin")), Rotation(TEXT("RotOrigin"));
		return Name == Materials || Name == Origin || Name == Rotation;
	}

	class FAuthoredSkeletalSources
	{
		TMultiMap<USkeletalMesh*, UMorphTargetSet*> Sets;
		UBOOL bIndexed;
	public:
		FAuthoredSkeletalSources() : bIndexed(FALSE) {}
		UBOOL Write(USkeletalMesh& Mesh, const FString& Filename, FFeedbackContext& Warn);
	};

	inline FString SkeletalLODFile(const FString& Filename, INT LOD)
	{
		return LOD ? FFilename(Filename).GetBaseFilename(FALSE) + FString::Printf(TEXT(".LOD%d.fbx"), LOD) : Filename;
	}
	UBOOL ExportAuthoredStaticSources(UStaticMesh& Mesh, const FString& TextFilename,
		FOutputDevice& Out, INT Indent, FFeedbackContext& Warn);
#endif
	UBOOL WriteStaticMesh(FArchive& Destination, UStaticMesh& Mesh, INT LODIndex, INT UVChannel, FFeedbackContext& Warn);
	UBOOL WriteSkeletalMesh(FArchive& Destination, const USkeletalMesh& Mesh, FFeedbackContext& Warn);
}
