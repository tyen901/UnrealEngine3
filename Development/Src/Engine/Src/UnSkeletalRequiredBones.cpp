/*=============================================================================
	UnSkeletalRequiredBones.cpp: Skeletal mesh LOD bone requirements.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

#if !UE3_RETAIL_TD
IMPLEMENT_COMPARE_CONSTREF(BYTE, SkeletalRequiredBones, { return A - B; })
#endif

/** Calculate the required bones for this LOD, including possible extra influences */
void USkeletalMesh::CalculateRequiredBones(INT LODIdx)
{
	// RequiredBones for base model includes all bones.
	FStaticLODModel& LODModel = LODModels(LODIdx);
	const INT RequiredBoneCount = RefSkeleton.Num();
	LODModel.RequiredBones.Add(RequiredBoneCount);
	for(INT i=0; i<RequiredBoneCount; i++)
	{
		LODModel.RequiredBones(i) = static_cast<BYTE>(i);
	}

#if !UE3_RETAIL_TD
	// If this is the extra weights import, add "special" bones to the list (IK/etc)
	if (LODModel.VertexInfluences.Num() > 0)
	{
		// Determine the unique bones required for animation by the main model (only the skinned bones)
		TSet<BYTE> LODModelUniqueBones;
		for (INT ChunkIdx = 0; ChunkIdx < LODModel.Chunks.Num(); ChunkIdx++)
		{
			const FSkelMeshChunk& Chunk = LODModel.Chunks(ChunkIdx);
			for (INT BoneIdx = 0; BoneIdx < Chunk.BoneMap.Num(); BoneIdx++)
			{
				LODModelUniqueBones.Add(Chunk.BoneMap(BoneIdx));
			}
		}

		for (INT VertInfluenceIdx=0; VertInfluenceIdx<LODModel.VertexInfluences.Num(); VertInfluenceIdx++)
		{
			// Determine the unique bones required for animation by the alternate weights model (only the skinned bones)
			FSkeletalMeshVertexInfluences& VertexInf = LODModel.VertexInfluences(VertInfluenceIdx);
			// Only keep track of reduce set of required bones when doing a full weight swap
			if (VertexInf.Usage != IWU_FullSwap)
			{
				continue;
			}

			TSet<BYTE> ExtraInfUniqueBones;
			for (INT ChunkIdx = 0; ChunkIdx < VertexInf.Chunks.Num(); ChunkIdx++)
			{
				const FSkelMeshChunk& Chunk = VertexInf.Chunks(ChunkIdx);
				for (INT BoneIdx = 0; BoneIdx < Chunk.BoneMap.Num(); BoneIdx++)
				{
					ExtraInfUniqueBones.Add(Chunk.BoneMap(BoneIdx));
				}
			}

			// Find difference between the two models (one is always a superset of the other)
			TSet<BYTE> ChangedBones;
			if (LODModelUniqueBones.Num() > ExtraInfUniqueBones.Num())
			{
				ChangedBones = LODModelUniqueBones.Difference(ExtraInfUniqueBones);
			}
			else
			{
				// Have to update the LODModel.RequiredBones because its suboptimal
				// Its using all bones when it could be using "LODModelUniqueBones + (Total - ExtraInfUniqueBones)"
				ChangedBones = ExtraInfUniqueBones.Difference(LODModelUniqueBones);
			}
			VertexInf.RequiredBones = LODModel.RequiredBones;

			// Remove the difference
			TArray<BYTE>& RequiredBones = LODModelUniqueBones.Num() > ExtraInfUniqueBones.Num() ? VertexInf.RequiredBones : LODModel.RequiredBones;
			for(TSet<BYTE>::TIterator BoneIt = TSet<BYTE>::TIterator(ChangedBones); BoneIt; ++BoneIt)
			{
				RequiredBones.RemoveItem(*BoneIt);
			}

			// Sort ascending for parent child relationship
			Sort<USE_COMPARE_CONSTREF(BYTE, SkeletalRequiredBones)>( RequiredBones.GetData(), RequiredBones.Num() );
		}
	}
#endif
}
