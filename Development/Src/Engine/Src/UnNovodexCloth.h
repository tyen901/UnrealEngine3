#ifndef _INC_UNNOVODEXCLOTH
#define _INC_UNNOVODEXCLOTH

#if WITH_NOVODEX && !NX_DISABLE_CLOTH
class NxClothMesh;
class USkeletalMeshComponent;
struct FCheckResult;

UBOOL ClothLineCheck(USkeletalMeshComponent* SkelComp, FCheckResult& Result,
    const FVector& End, const FVector& Start, const FVector& Extent, DWORD TraceFlags);
UBOOL ClothPointCheck(FCheckResult& Result, USkeletalMeshComponent* SkelComp,
    const FVector& Location, const FVector& Extent);

// Wait for dependent cloth instances to be released before destroying their meshes.
extern TArray<NxClothMesh*> GNovodexPendingKillClothMesh;
#endif

#endif
