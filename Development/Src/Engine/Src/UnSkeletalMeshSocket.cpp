#include "EnginePrivate.h"
#include "EngineSkeletalMeshClasses.h"

IMPLEMENT_CLASS(USkeletalMeshSocket);

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
static_assert(sizeof(USkeletalMeshSocket) == 0x7c);
static_assert(offsetof(USkeletalMeshSocket, SocketName) == 0x3c);
static_assert(offsetof(USkeletalMeshSocket, BoneName) == 0x44);
static_assert(offsetof(USkeletalMeshSocket, RelativeLocation) == 0x4c);
static_assert(offsetof(USkeletalMeshSocket, RelativeRotation) == 0x58);
static_assert(offsetof(USkeletalMesh, Sockets) == 0xf0);
#endif

USkeletalMeshSocket* USkeletalMesh::FindSocket(FName InSocketName)
{
	if(InSocketName == NAME_None)
	{
		return NULL;
	}

	for(INT i=0; i<Sockets.Num(); i++)
	{
		USkeletalMeshSocket* Socket = Sockets(i);
		if(Socket && Socket->SocketName == InSocketName)
		{
			return Socket;
		}
	}

	return NULL;
}

UBOOL USkeletalMeshSocket::GetSocketMatrix(FMatrix& OutMatrix, class USkeletalMeshComponent* SkelComp) const
{
	INT BoneIndex = SkelComp->MatchRefBone(BoneName);
	if(BoneIndex != INDEX_NONE)
	{
		FMatrix BoneMatrix = SkelComp->GetBoneMatrix(BoneIndex);
		FRotationTranslationMatrix RelSocketMatrix( RelativeRotation, RelativeLocation );
		OutMatrix = RelSocketMatrix * BoneMatrix;
		return TRUE;
	}

	return FALSE;
}

/** 
*	Utility that returns the current matrix for this socket with an offset. Returns false if socket was not valid (bone not found etc) 
 *	
 *	@param	OutMatrix		The resulting socket matrix
 *	@param	SkelComp		The skeletal mesh component that the socket comes from
 *	@param	InOffset		The additional offset to apply to the socket location
 *	@param	InRotation		The additional rotation to apply to the socket rotation
 *
 *	@return	UBOOL			TRUE if successful, FALSE if not
 */
UBOOL USkeletalMeshSocket::GetSocketMatrixWithOffset(FMatrix& OutMatrix, class USkeletalMeshComponent* SkelComp, const FVector& InOffset, const FRotator& InRotation) const
{
	INT BoneIndex = SkelComp->MatchRefBone(BoneName);
	if(BoneIndex != INDEX_NONE)
	{
		FMatrix BoneMatrix = SkelComp->GetBoneMatrix(BoneIndex);
		FRotationTranslationMatrix RelSocketMatrix(RelativeRotation, RelativeLocation);
		FRotationTranslationMatrix RelOffsetMatrix(InRotation, InOffset);
		OutMatrix = RelOffsetMatrix * RelSocketMatrix * BoneMatrix;
		return TRUE;
	}

	return FALSE;
}

/** 
 *	Utility that returns the current position of this socket with an offset. Returns false if socket was not valid (bone not found etc)
 *	
 *	@param	OutPosition		The resulting position
 *	@param	SkelComp		The skeletal mesh component that the socket comes from
 *	@param	InOffset		The additional offset to apply to the socket location
 *	@param	InRotation		The additional rotation to apply to the socket rotation
 *
 *	@return	UBOOL			TRUE if successful, FALSE if not
 */
UBOOL USkeletalMeshSocket::GetSocketPositionWithOffset(FVector& OutPosition, class USkeletalMeshComponent* SkelComp, const FVector& InOffset, const FRotator& InRotation) const
{
	INT BoneIndex = SkelComp->MatchRefBone(BoneName);
	if(BoneIndex != INDEX_NONE)
	{
		FMatrix BoneMatrix = SkelComp->GetBoneMatrix(BoneIndex);
		FRotationTranslationMatrix RelSocketMatrix(RelativeRotation, RelativeLocation);
		FRotationTranslationMatrix RelOffsetMatrix(InRotation, InOffset);
		FMatrix SocketMatrix = RelOffsetMatrix * RelSocketMatrix * BoneMatrix;
		OutPosition = SocketMatrix.GetOrigin();
		return TRUE;
	}

	return FALSE;
}
