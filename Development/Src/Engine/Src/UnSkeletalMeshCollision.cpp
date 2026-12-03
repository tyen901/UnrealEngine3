/*=============================================================================
	UnSkeletalMeshCollision.cpp: Skeletal mesh per-bone collision data
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
static_assert(sizeof(TSkeletalKDOPTree::NodeType) == 0x20);
static_assert(sizeof(FkDOPCollisionTriangle<WORD>) == 0x08);
#endif

/** Utility to find which bone in ParentBones is the 'best' (ie closest) parent to BoneName. */
static INT FindBestParent(FName BoneName, const TArray<FName>& ParentBones, const USkeletalMesh& SkelMesh)
{
	// If bone is in parent array, ignore it
	if(ParentBones.ContainsItem(BoneName))
	{
		return INDEX_NONE;
	}

	// Find the index of the child bone
	INT BoneIndex = SkelMesh.MatchRefBone(BoneName);
	if(BoneIndex == INDEX_NONE)
	{
		return INDEX_NONE;
	}

	// Walk up from that bone, seeing if a parent is in the ParentBones array, and returning that Parent bones index when found.
	INT TestIndex = SkelMesh.RefSkeleton(BoneIndex).ParentIndex;
	while(1)
	{
		FName TestName = SkelMesh.RefSkeleton(TestIndex).Name;
		if( ParentBones.ContainsItem(TestName) )
		{
			return TestIndex;
		}

		if( TestIndex == 0 )
		{
			return INDEX_NONE;
		}
		TestIndex = SkelMesh.RefSkeleton(TestIndex).ParentIndex;
	}
}

/** Re-generate the per-poly collision data in the PerPolyBoneKDOPs array, based on names in the PerPolyCollisionBones array. */
void USkeletalMesh::UpdatePerPolyKDOPs()
{
	if( GetOutermost()->PackageFlags & PKG_Cooked )
	{
		// Can't re-generate this for cooked content because the chunk rigid and soft verts are cleared.
		return;
	}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (LODModels(0).MultiSizeIndexContainer.GetDataTypeSize() != sizeof(WORD))
	{
		// We don't currently support KDOPs for meshes using 32 bit indices
		return;
	}
#endif

	// Empty and resize array of kdops.
	PerPolyBoneKDOPs.Empty();
	PerPolyBoneKDOPs.AddZeroed(PerPolyCollisionBones.Num());

	// Build vertex buffer with _all_ verts in skeletal mesh.
	FStaticLODModel* LODModel = &LODModels(0);
	TArray<FVector>	AllVerts;
	for(INT ChunkIndex = 0;ChunkIndex < LODModel->Chunks.Num();ChunkIndex++)
	{
		FSkelMeshChunk& Chunk = LODModel->Chunks(ChunkIndex);

		if(Chunk.GetNumRigidVertices() > 0)
		{
			for(INT VertIdx=0; VertIdx<Chunk.GetNumRigidVertices(); VertIdx++)
			{
				AllVerts.AddItem( LODModel->VertexBufferGPUSkin.GetVertexPosition(Chunk.GetRigidVertexBufferIndex()+VertIdx));
			}
		}

		if(Chunk.GetNumSoftVertices() > 0)
		{
			for(INT VertIdx=0; VertIdx<Chunk.GetNumSoftVertices(); VertIdx++)
			{
				AllVerts.AddItem( LODModel->VertexBufferGPUSkin.GetVertexPosition(Chunk.GetSoftVertexBufferIndex()+VertIdx));
			}
		}
	}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	if(PerPolyCollisionBones.Num() > 0)
	{
		debugf(TEXT("Building per-poly collision kDOP trees for '%s'"), *GetPathName());
	}
#endif

	for(INT i=0; i<PerPolyCollisionBones.Num(); i++)
	{
		FPerPolyBoneCollisionData& Data = PerPolyBoneKDOPs(i);

		INT BoneIndex = MatchRefBone(PerPolyCollisionBones(i));
		if(BoneIndex != INDEX_NONE)
		{
			// Make a list of all bones that are 'relevant' to this one
			TArray<INT> RelevantBones;
			// Add itself of course
			RelevantBones.AddItem(BoneIndex);
			// Now look through AddToParentPerPolyCollisionBone to find any bones whose best parent is this one
			for(INT j=0; j<AddToParentPerPolyCollisionBone.Num(); j++)
			{
				FName ChildName = AddToParentPerPolyCollisionBone(j);
				if(FindBestParent(ChildName, PerPolyCollisionBones, *this) == BoneIndex)
				{
					INT ChildIndex = MatchRefBone(ChildName);
					if(ChildIndex != INDEX_NONE)
					{
						RelevantBones.AddItem(ChildIndex);
					}
				}
			}

			// Get the transform from mesh space to bone space
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
			const FMatrix& MeshToBone = RefBasesInvMatrix(BoneIndex);
#else
			const FBoneAtom& MeshToBone = RefBasesInvMatrix(BoneIndex);
#endif

			// Verts to use for collision for this bone
			TArray<INT> CollisionToGraphicsVertMap;
			// Current position in AllVerts
			INT VertIndex = 0;
			for(INT ChunkIndex = 0;ChunkIndex < LODModel->Chunks.Num();ChunkIndex++)
			{
				FSkelMeshChunk& Chunk = LODModel->Chunks(ChunkIndex);

				// Only consider rigidly weighted verts for this kind of collision
				for(INT i=0; i<Chunk.RigidVertices.Num(); i++)
				{
					FRigidSkinVertex& RV = Chunk.RigidVertices(i);
					if( RelevantBones.ContainsItem( Chunk.BoneMap(RV.Bone) ) )
					{
						CollisionToGraphicsVertMap.AddItem(VertIndex);
					}

					VertIndex++;
				}

				// If desired, consider soft verts with any weighting to specified bone
				if(bPerPolyUseSoftWeighting)
				{
					for(INT i=0; i<Chunk.SoftVertices.Num(); i++)
					{
						FSoftSkinVertex& SV = Chunk.SoftVertices(i);
						if( (SV.InfluenceWeights[0] > 0 && RelevantBones.ContainsItem(Chunk.BoneMap(SV.InfluenceBones[0]) ))||
							(SV.InfluenceWeights[1] > 0 && RelevantBones.ContainsItem(Chunk.BoneMap(SV.InfluenceBones[1]) ))||
							(SV.InfluenceWeights[2] > 0 && RelevantBones.ContainsItem(Chunk.BoneMap(SV.InfluenceBones[2]) ))||
							(SV.InfluenceWeights[3] > 0 && RelevantBones.ContainsItem(Chunk.BoneMap(SV.InfluenceBones[3]) )) )
						{
							CollisionToGraphicsVertMap.AddItem(VertIndex);
						}

						VertIndex++;
					}
				}
				else
				{
					// Wind on VertIndex over all the soft verts in this chunk.
					VertIndex += Chunk.SoftVertices.Num();
				}
			}

			// For all the verts that are rigidly weighted to this bone, transform them into 'bone space'
			Data.CollisionVerts.Add(CollisionToGraphicsVertMap.Num());
			for(INT VertIdx=0; VertIdx<CollisionToGraphicsVertMap.Num(); VertIdx++)
			{
				Data.CollisionVerts(VertIdx) = MeshToBone.TransformFVector( AllVerts(CollisionToGraphicsVertMap(VertIdx)) );
			}

			// Now make triangles for building kDOP
			// Find all triangles where all 3 verts are rigidly weighted to bone (ie all three verts are in CollisionToGraphicsVertMap)
			TArray<FkDOPBuildCollisionTriangle<WORD> > KDOPTriangles;
			for(INT j=0; j<LODModel->MultiSizeIndexContainer.GetIndexBuffer()->Num(); j+=3)
			{
				WORD Index0 = (WORD)LODModel->MultiSizeIndexContainer.GetIndexBuffer()->Get(j+0);
				WORD Index1 = (WORD)LODModel->MultiSizeIndexContainer.GetIndexBuffer()->Get(j+1);
				WORD Index2 = (WORD)LODModel->MultiSizeIndexContainer.GetIndexBuffer()->Get(j+2);

				INT CollisionIndex0 = CollisionToGraphicsVertMap.FindItemIndex(Index0);
				INT CollisionIndex1 = CollisionToGraphicsVertMap.FindItemIndex(Index1);
				INT CollisionIndex2 = CollisionToGraphicsVertMap.FindItemIndex(Index2);

				if(	CollisionIndex0 != INDEX_NONE && 
					CollisionIndex1 != INDEX_NONE && 
					CollisionIndex2 != INDEX_NONE )
				{
					// Build a new kDOP collision triangle
					new (KDOPTriangles) FkDOPBuildCollisionTriangle<WORD>(CollisionIndex0, CollisionIndex1, CollisionIndex2,
						0,
						Data.CollisionVerts(CollisionIndex0), Data.CollisionVerts(CollisionIndex1), Data.CollisionVerts(CollisionIndex2));
				}
			}

			Data.KDOPTree.Build(KDOPTriangles);
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
			debugf(TEXT("--- Bone: %s  Tris: %d"), *PerPolyCollisionBones(i).ToString(), Data.KDOPTree.Triangles.Num());
#endif
		}
	}
}
