#pragma once

void DrawSkeletalMeshDebugBones(FPrimitiveDrawInterface* PDI, const FMatrix& LocalToWorld,
	const USkeletalMesh& SkeletalMesh, const TArray<FMatrix>& SpaceBases, const FStaticLODModel& LODModel);
