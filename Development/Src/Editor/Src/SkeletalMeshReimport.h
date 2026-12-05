#pragma once

struct FSkeletalMeshReimport
{
	void Capture(USkeletalMesh& Mesh);
	void Restore(USkeletalMesh& Mesh);

private:
	TArray<UMaterialInterface*> Materials;
	FVector Origin;
	FRotator RotOrigin;
	TArray<USkeletalMeshSocket*> Sockets;
	TIndirectArray<FStaticLODModel> LODModels;
	TArray<FSkeletalMeshLODInfo> LODInfo;
	TArray<FMeshBone> Skeleton;
	UFaceFXAsset* FaceFX;
	UPhysicsAsset* BoundsPreview;
	UBOOL ForceCPU;
	TArray<FName> PerPolyBones, ParentPerPolyBones, ClothBones;
	FGuid Guid;
	UBOOL BendConstraints, Damping, COMDamping;
	FLOAT StretchStiffness, BendStiffness, Density, Thickness, ClothDamping, Friction;
	INT Iterations;
};
