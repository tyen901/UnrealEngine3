/*=============================================================================
	UnSkeletalTools.cpp: Skeletal mesh helper classes.

	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/  

#include "EnginePrivate.h"
#include "UnMeshBuild.h"

#if WITH_NOVODEX
#include "UnNovodexSupport.h"
#endif

#include "TessellationRendering.h"

/** 
 *	Utility for finding the chunk that a particular vertex is in.
 */
void FStaticLODModel::GetChunkAndSkinType(INT InVertIndex, INT& OutChunkIndex, INT& OutVertIndex, UBOOL& bOutSoftVert) const
{
	OutChunkIndex = 0;
	OutVertIndex = 0;
	bOutSoftVert = FALSE;

	INT VertCount = 0;

	// Iterate over each chunk
	for(INT ChunkCount = 0; ChunkCount < Chunks.Num(); ChunkCount++)
	{
		const FSkelMeshChunk& Chunk = Chunks(ChunkCount);
		OutChunkIndex = ChunkCount;

		// Is it in Rigid vertex range?
		if(InVertIndex < VertCount + Chunk.GetNumRigidVertices())
		{
			OutVertIndex = InVertIndex - VertCount;
			bOutSoftVert = FALSE;
			return;
		}
		VertCount += Chunk.GetNumRigidVertices();

		// Is it in Soft vertex range?
		if(InVertIndex < VertCount + Chunk.GetNumSoftVertices())
		{
			OutVertIndex = InVertIndex - VertCount;
			bOutSoftVert = TRUE;
			return;
		}
		VertCount += Chunk.GetNumSoftVertices();
	}

	// InVertIndex should always be in some chunk!
	//check(FALSE);
	return;
}

// Find the most dominant bone for each vertex
static INT GetDominantBoneIndex(FSoftSkinVertex* SoftVert)
{
	BYTE MaxWeightBone = 0;
	BYTE MaxWeightWeight = 0;

	for(INT i=0; i<MAX_INFLUENCES; i++)
	{
		if(SoftVert->InfluenceWeights[i] > MaxWeightWeight)
		{
			MaxWeightWeight = SoftVert->InfluenceWeights[i];
			MaxWeightBone = SoftVert->InfluenceBones[i];
		}
	}

	return MaxWeightBone;
}

/**
 *	Calculate the verts associated weighted to each bone of the skeleton.
 *	The vertices returned are in the local space of the bone.
 *
 *	@param	Infos	The output array of vertices associated with each bone.
 *	@param	bOnlyDominant	Controls whether a vertex is added to the info for a bone if it is most controlled by that bone, or if that bone has ANY influence on that vert.
 */
void USkeletalMesh::CalcBoneVertInfos( TArray<FBoneVertInfo>& Infos, UBOOL bOnlyDominant )
{
	if( LODModels.Num() == 0)
		return;

	CalculateInvRefMatrices();
	check( RefSkeleton.Num() == RefBasesInvMatrix.Num() );

	Infos.Empty();
	Infos.AddZeroed( RefSkeleton.Num() );

	FStaticLODModel* LODModel = &LODModels(0);
	for(INT ChunkIndex = 0;ChunkIndex < LODModel->Chunks.Num();ChunkIndex++)
	{
		FSkelMeshChunk& Chunk = LODModel->Chunks(ChunkIndex);
		for(INT i=0; i<Chunk.RigidVertices.Num(); i++)
		{
			FRigidSkinVertex* RigidVert = &Chunk.RigidVertices(i);
			INT BoneIndex = Chunk.BoneMap(RigidVert->Bone);

			FVector LocalPos = RefBasesInvMatrix(BoneIndex).TransformFVector(RigidVert->Position);
			Infos(BoneIndex).Positions.AddItem(LocalPos);

			FVector LocalNormal = RefBasesInvMatrix(BoneIndex).TransformNormal(RigidVert->TangentZ);
			Infos(BoneIndex).Normals.AddItem(LocalNormal);
		}

		for(INT i=0; i<Chunk.SoftVertices.Num(); i++)
		{
			FSoftSkinVertex* SoftVert = &Chunk.SoftVertices(i);

			if(bOnlyDominant)
			{
				INT BoneIndex = Chunk.BoneMap(GetDominantBoneIndex(SoftVert));

				FVector LocalPos = RefBasesInvMatrix(BoneIndex).TransformFVector(SoftVert->Position);
				Infos(BoneIndex).Positions.AddItem(LocalPos);

				FVector LocalNormal = RefBasesInvMatrix(BoneIndex).TransformNormal(SoftVert->TangentZ);
				Infos(BoneIndex).Normals.AddItem(LocalNormal);
			}
			else
			{
				for(INT j=0; j<MAX_INFLUENCES; j++)
				{
					if(SoftVert->InfluenceWeights[j] > 0.01f)
					{
						INT BoneIndex = Chunk.BoneMap(SoftVert->InfluenceBones[j]);

						FVector LocalPos = RefBasesInvMatrix(BoneIndex).TransformFVector(SoftVert->Position);
						Infos(BoneIndex).Positions.AddItem(LocalPos);

						FVector LocalNormal = RefBasesInvMatrix(BoneIndex).TransformNormal(SoftVert->TangentZ);
						Infos(BoneIndex).Normals.AddItem(LocalNormal);
					}
				}
			}
		}
	}
}

/**
 * Find if one bone index is a child of another.
 * Note - will return FALSE if ChildBoneIndex is the same as ParentBoneIndex ie. must be strictly a child.
 */
UBOOL USkeletalMesh::BoneIsChildOf(INT ChildBoneIndex, INT ParentBoneIndex) const
{
	// Bones are in strictly increasing order.
	// So child must have an index greater than his parent.
	if( ChildBoneIndex <= ParentBoneIndex )
	{
		return FALSE;
	}

	INT BoneIndex = RefSkeleton(ChildBoneIndex).ParentIndex;
	while(1)
	{
		if( BoneIndex == ParentBoneIndex )
		{
			return TRUE;
		}

		if( BoneIndex == 0 )
		{
			return FALSE;
		}
		BoneIndex = RefSkeleton(BoneIndex).ParentIndex;
	}
}

/** Allocate and initialise bone mirroring table for this skeletal mesh. Default is source = destination for each bone. */
void USkeletalMesh::InitBoneMirrorInfo()
{
	SkelMirrorTable.Empty(RefSkeleton.Num());
	SkelMirrorTable.AddZeroed(RefSkeleton.Num());

	// By default, no bone mirroring, and source is ourself.
	for(INT i=0; i<SkelMirrorTable.Num(); i++)
	{
		SkelMirrorTable(i).SourceIndex = i;
	}
}

/** Utility for copying and converting a mirroring table from another SkeletalMesh. */
void USkeletalMesh::CopyMirrorTableFrom(USkeletalMesh* SrcMesh)
{
	// Do nothing if no mirror table in source mesh
	if(SrcMesh->SkelMirrorTable.Num() == 0)
	{
		return;
	}

	// First, allocate and default mirroring table.
	InitBoneMirrorInfo();

	// Keep track of which entries in the source we have already copied
	TArray<UBOOL> EntryCopied;
	EntryCopied.AddZeroed( SrcMesh->SkelMirrorTable.Num() );

	// Mirror table must always be size of ref skeleton.
	check(SrcMesh->SkelMirrorTable.Num() == SrcMesh->RefSkeleton.Num());

	// Iterate over each entry in the source mesh mirror table.
	// We assume that the src table is correct, and don't check for errors here (ie two bones using the same one as source).
	for(INT i=0; i<SrcMesh->SkelMirrorTable.Num(); i++)
	{
		if(!EntryCopied(i))
		{
			// Get name of source and dest bone for this entry in the source table.
			FName DestBoneName = SrcMesh->RefSkeleton(i).Name;
			INT SrcBoneIndex = SrcMesh->SkelMirrorTable(i).SourceIndex;
			FName SrcBoneName = SrcMesh->RefSkeleton(SrcBoneIndex).Name;
			BYTE FlipAxis = SrcMesh->SkelMirrorTable(i).BoneFlipAxis;

			// Look up bone names in target mesh (this one)
			INT DestBoneIndexTarget = MatchRefBone(DestBoneName);
			INT SrcBoneIndexTarget = MatchRefBone(SrcBoneName);

			// If both bones found, copy data to this mesh's mirror table.
			if( DestBoneIndexTarget != INDEX_NONE && SrcBoneIndexTarget != INDEX_NONE )
			{
				SkelMirrorTable(DestBoneIndexTarget).SourceIndex = SrcBoneIndexTarget;
				SkelMirrorTable(DestBoneIndexTarget).BoneFlipAxis = FlipAxis;


				SkelMirrorTable(SrcBoneIndexTarget).SourceIndex = DestBoneIndexTarget;
				SkelMirrorTable(SrcBoneIndexTarget).BoneFlipAxis = FlipAxis;

				// Flag entries as copied, so we don't try and do it again.
				EntryCopied(i) = TRUE;
				EntryCopied(SrcBoneIndex) = TRUE;
			}
		}
	}
}

/** Utility for copying and converting a mirroring table from another SkeletalMesh. */
void USkeletalMesh::ExportMirrorTable(TArray<FBoneMirrorExport> &MirrorExportInfo)
{
	// Do nothing if no mirror table in source mesh
	if( SkelMirrorTable.Num() == 0 )
	{
		return;
	}
	
	// Mirror table must always be size of ref skeleton.
	check(SkelMirrorTable.Num() == RefSkeleton.Num());

	MirrorExportInfo.Empty(SkelMirrorTable.Num());
	MirrorExportInfo.AddZeroed(SkelMirrorTable.Num());

	// Iterate over each entry in the source mesh mirror table.
	// We assume that the src table is correct, and don't check for errors here (ie two bones using the same one as source).
	for(INT i=0; i<SkelMirrorTable.Num(); i++)
	{
		MirrorExportInfo(i).BoneName		= RefSkeleton(i).Name;
		MirrorExportInfo(i).SourceBoneName	= RefSkeleton(SkelMirrorTable(i).SourceIndex).Name;
		MirrorExportInfo(i).BoneFlipAxis	= SkelMirrorTable(i).BoneFlipAxis;
	}
}


/** Utility for copying and converting a mirroring table from another SkeletalMesh. */
void USkeletalMesh::ImportMirrorTable(TArray<FBoneMirrorExport> &MirrorExportInfo)
{
	// Do nothing if no mirror table in source mesh
	if( MirrorExportInfo.Num() == 0 )
	{
		return;
	}

	// First, allocate and default mirroring table.
	InitBoneMirrorInfo();

	// Keep track of which entries in the source we have already copied
	TArray<UBOOL> EntryCopied;
	EntryCopied.AddZeroed( RefSkeleton.Num() );

	// Mirror table must always be size of ref skeleton.
	check(SkelMirrorTable.Num() == RefSkeleton.Num());

	// Iterate over each entry in the source mesh mirror table.
	// We assume that the src table is correct, and don't check for errors here (ie two bones using the same one as source).
	for(INT i=0; i<MirrorExportInfo.Num(); i++)
	{
		FName DestBoneName	= MirrorExportInfo(i).BoneName;
		INT DestBoneIndex	= MatchRefBone(DestBoneName);

		if( DestBoneIndex != INDEX_NONE && !EntryCopied(DestBoneIndex) )
		{
			FName SrcBoneName	= MirrorExportInfo(i).SourceBoneName;
			INT SrcBoneIndex	= MatchRefBone(SrcBoneName);
			BYTE FlipAxis		= MirrorExportInfo(i).BoneFlipAxis;

			// If both bones found, copy data to this mesh's mirror table.
			if( SrcBoneIndex != INDEX_NONE )
			{
				SkelMirrorTable(DestBoneIndex).SourceIndex = SrcBoneIndex;
				SkelMirrorTable(DestBoneIndex).BoneFlipAxis = FlipAxis;

				SkelMirrorTable(SrcBoneIndex).SourceIndex = DestBoneIndex;
				SkelMirrorTable(SrcBoneIndex).BoneFlipAxis = FlipAxis;

				// Flag entries as copied, so we don't try and do it again.
				EntryCopied(DestBoneIndex)	= TRUE;
				EntryCopied(SrcBoneIndex)	= TRUE;
			}
		}
	}
}

/** 
 *	Utility for checking that the bone mirroring table of this mesh is good.
 *	Return TRUE if mirror table is OK, false if there are problems.
 *	@param	ProblemBones	Output string containing information on bones that are currently bad.
 */
UBOOL USkeletalMesh::MirrorTableIsGood(FString& ProblemBones)
{
	TArray<INT>	BadBoneMirror;

	for(INT i=0; i<SkelMirrorTable.Num(); i++)
	{
		INT SrcIndex = SkelMirrorTable(i).SourceIndex;
		if( SkelMirrorTable(SrcIndex).SourceIndex != i)
		{
			BadBoneMirror.AddItem(i);
		}
	}

	if(BadBoneMirror.Num() > 0)
	{
		for(INT i=0; i<BadBoneMirror.Num(); i++)
		{
			INT BoneIndex = BadBoneMirror(i);
			FName BoneName = RefSkeleton(BoneIndex).Name;

			ProblemBones += FString::Printf( TEXT("%s (%d)\n"), *BoneName.ToString(), BoneIndex );
		}

		return FALSE;
	}
	else
	{
		return TRUE;
	}
}

#if WITH_EDITOR

/**
 * Retrieves the source model for this skeletal mesh.
 */
FStaticLODModel& USkeletalMesh::GetSourceModel()
{
	check( LODModels.Num() );
	if ( SourceData.IsInitialized() )
	{
		return *SourceData.GetModel();
	}
	return LODModels(0);
}

/**
 * Copies off the source model for this skeletal mesh if necessary and returns it. This function should always be called before
 * making destructive changes to the mesh's geometry, e.g. simplification.
 */
FStaticLODModel& USkeletalMesh::PreModifyMesh()
{
	if ( !SourceData.IsInitialized() && LODModels.Num() )
	{
		SourceData.Init( this, LODModels(0) );
	}
	check( SourceData.IsInitialized() );
	return GetSourceModel();
}

#endif // #if WITH_EDITOR

#if !UE3_RETAIL_TD
void USkeletalMesh::GenerateClothMovementScale()
{
	if(ClothMovementScaleGenMode == ECMDM_DistToFixedVert)
	{
		GenerateClothMovementScaleFromDistToFixed();
	}
	else if(ClothMovementScaleGenMode == ECMDM_VertexBoneWeight)
	{
		GenerateClothMovementScaleFromBoneWeight();
	}
	else if(ClothMovementScaleGenMode == ECMDM_Empty)
	{
		ClothMovementScale.Empty();
	}
}

/** Util to fill in the ClothMovementScale automatially based on how far a vertex is from a fixed one  */
void USkeletalMesh::GenerateClothMovementScaleFromDistToFixed()
{
	INT NumClothVerts = ClothToGraphicsVertMap.Num();
	INT NumFixedVerts = (NumClothVerts - NumFreeClothVerts);

	// No point doing this if no fixed verts!
	if(NumFixedVerts == 0)
	{
		return;
	}

	// Allocate info array
	ClothMovementScale.Empty();
	ClothMovementScale.AddZeroed(NumClothVerts);

	TArray<FVector> VertexPos;
	VertexPos.AddZeroed(NumClothVerts);

	FStaticLODModel& Model = LODModels(0);

	// Get all the positions for cloth verts (free and fixed)
	for(INT VertIdx=0; VertIdx<NumClothVerts; VertIdx++)
	{
		// Find the index of the graphics vertex that corresponds to this cloth vertex
		INT GraphicsIndex = ClothToGraphicsVertMap(VertIdx);

		// Find the chunk and vertex within that chunk, and skinning type, for this vertex.
		INT ChunkIndex;
		INT VertIndex;
		UBOOL bSoftVertex;
		Model.GetChunkAndSkinType(GraphicsIndex, ChunkIndex, VertIndex, bSoftVertex);

		check(ChunkIndex < Model.Chunks.Num());
		const FSkelMeshChunk& Chunk = Model.Chunks(ChunkIndex);

		// Get the position
		if(bSoftVertex)
		{
			VertexPos(VertIdx) = Model.VertexBufferGPUSkin.GetVertexPosition(Chunk.GetSoftVertexBufferIndex()+VertIndex);
		}
		else
		{
			VertexPos(VertIdx) = Model.VertexBufferGPUSkin.GetVertexPosition(Chunk.GetRigidVertexBufferIndex()+VertIndex);
		}
	}

	// Furthest distance between any free vert and a fixed vert
	FLOAT FurthestDist = -BIG_NUMBER;

	// For each free vert..
	for(INT FreeVertIdx=0; FreeVertIdx<NumFreeClothVerts; FreeVertIdx++)
	{
		FVector& FreePos = VertexPos(FreeVertIdx);

		// Find closest distance to a fixed vert
		FLOAT ClosestDistSqr = BIG_NUMBER;
		for(INT FixedVertIdx=NumFreeClothVerts; FixedVertIdx<NumClothVerts; FixedVertIdx++)
		{
			FVector& FixedPos = VertexPos(FixedVertIdx);
			FLOAT DistSqr = (FixedPos - FreePos).SizeSquared();
			ClosestDistSqr = Min(DistSqr, ClosestDistSqr);
		}

		// Update table with this info
		ClothMovementScale(FreeVertIdx) = appSqrt(ClosestDistSqr);

		// Also update overall furthest distance between free and fixed vert
		FurthestDist = Max(ClothMovementScale(FreeVertIdx), FurthestDist);
	}

	// Finally rescale all ClothMovementScale entries to 0..1 range
	for(INT FreeVertIdx=0; FreeVertIdx<NumFreeClothVerts; FreeVertIdx++)
	{
		ClothMovementScale(FreeVertIdx) /= FurthestDist;
	}
}

/** Util to fill in the ClothMovementScale automatically based on how verts are weighted to cloth bones  */
void USkeletalMesh::GenerateClothMovementScaleFromBoneWeight()
{
	INT NumClothVerts = ClothToGraphicsVertMap.Num();
	INT NumFixedVerts = (NumClothVerts - NumFreeClothVerts);

	const INT RigidInfluenceIndex = SkinningTools::GetRigidInfluenceIndex();

	// Allocate info array
	ClothMovementScale.Empty();
	ClothMovementScale.AddZeroed(NumClothVerts);

	FStaticLODModel& Model = LODModels(0);

	// For each free vert..
	for(INT FreeVertIdx=0; FreeVertIdx<NumFreeClothVerts; FreeVertIdx++)
	{
		// Find the index of the graphics vertex that corresponds to this cloth vertex
		INT GraphicsIndex = ClothToGraphicsVertMap(FreeVertIdx);

		// Find the chunk and vertex within that chunk, and skinning type, for this vertex.
		INT ChunkIndex;
		INT VertIndex;
		UBOOL bSoftVertex;
		Model.GetChunkAndSkinType(GraphicsIndex, ChunkIndex, VertIndex, bSoftVertex);

		check(ChunkIndex < Model.Chunks.Num());
		const FSkelMeshChunk& Chunk = Model.Chunks(ChunkIndex);

		// Get weight info from this vertex
		if(bSoftVertex)
		{
			const FGPUSkinVertexBase* SrcSoftVertex = Model.VertexBufferGPUSkin.GetVertexPtr(Chunk.GetSoftVertexBufferIndex()+VertIndex);

#if !__INTEL_BYTE_ORDER__
			// BYTE[] elements in LOD.VertexBufferGPUSkin have been swapped for VET_UBYTE4 vertex stream use
			for(INT InfluenceIndex = MAX_INFLUENCES-1;InfluenceIndex >=  MAX_INFLUENCES-Chunk.MaxBoneInfluences;InfluenceIndex--)
#else
			for(INT InfluenceIndex = 0;InfluenceIndex < Chunk.MaxBoneInfluences;InfluenceIndex++)
#endif
			{
				BYTE BoneIndex = Chunk.BoneMap(SrcSoftVertex->InfluenceBones[InfluenceIndex]);
				FName BoneName = RefSkeleton(BoneIndex).Name;
				if(ClothBones.ContainsItem(BoneName))
				{
					// Accumulate for each cloth bone vert is weighted to
					ClothMovementScale(FreeVertIdx) += (FLOAT)SrcSoftVertex->InfluenceWeights[InfluenceIndex] / 255.0f;
				}
			}
		}
		else
		{
			const FGPUSkinVertexBase* SrcRigidVertex = Model.VertexBufferGPUSkin.GetVertexPtr(Chunk.GetRigidVertexBufferIndex()+VertIndex);

			BYTE BoneIndex = Chunk.BoneMap(SrcRigidVertex->InfluenceBones[RigidInfluenceIndex]);
			FName BoneName = RefSkeleton(BoneIndex).Name;
			if(ClothBones.ContainsItem(BoneName))
			{
				ClothMovementScale(FreeVertIdx) += 1.f;
			}
		}
	}
}
#endif

/** Uses the ClothBones array to analyze the graphics mesh and generate informaton needed to construct simulation mesh (ClothToGraphicsVertMap etc). */
void USkeletalMesh::BuildClothMapping()
{
	ClothToGraphicsVertMap.Empty();
	ClothIndexBuffer.Empty();

	FStaticLODModel* LODModel = &LODModels(0);

	// Make array of indices of bones whose verts are to be considered 'cloth'
	TArray<BYTE> ClothBoneIndices;
	for(INT i=0; i<ClothBones.Num(); i++)
	{
		INT BoneIndex = MatchRefBone(ClothBones(i));
		if(BoneIndex != INDEX_NONE)
		{
			check(BoneIndex < 255);
			ClothBoneIndices.AddItem( (BYTE)BoneIndex );
		}
	}
	
	// Add 'special' cloth bones. eg bones which are fixed to the physics asset
	for(INT i=0; i<ClothSpecialBones.Num(); i++)
	{
		INT BoneIndex = MatchRefBone(ClothSpecialBones(i).BoneName);
		if(BoneIndex != INDEX_NONE)
		{
			check(BoneIndex < 255);
			ClothBoneIndices.AddItem( (BYTE)BoneIndex );
		}
	}

	// Fail if no bones defined.
	if( ClothBoneIndices.Num() == 0)
	{
		return;
	}

	TArray<FVector> AllClothVertices;
	ClothWeldingMap.Empty();
	ClothWeldingDomain = 0;

	// Now we find all the verts that are part of the cloth (ie weighted at all to cloth bones)
	// and add them to the ClothToGraphicsVertMap.
	INT VertIndex = 0;
	for(INT ChunkIndex = 0;ChunkIndex < LODModel->Chunks.Num();ChunkIndex++)
	{
		FSkelMeshChunk& Chunk = LODModel->Chunks(ChunkIndex);

		for(INT i=0; i<Chunk.RigidVertices.Num(); i++)
		{
			FRigidSkinVertex& RV = Chunk.RigidVertices(i);
			if( ClothBoneIndices.ContainsItem(Chunk.BoneMap(RV.Bone)) )
			{
				ClothToGraphicsVertMap.AddItem(VertIndex);
				INT NewIndex = AllClothVertices.AddUniqueItem(RV.Position);
				ClothWeldingDomain = Max(ClothWeldingDomain, NewIndex+1);
				ClothWeldingMap.AddItem(NewIndex);
			}

			VertIndex++;
		}

		for(INT i=0; i<Chunk.SoftVertices.Num(); i++)
		{
			FSoftSkinVertex& SV = Chunk.SoftVertices(i);
			if( (SV.InfluenceWeights[0] > 0 && ClothBoneIndices.ContainsItem(Chunk.BoneMap(SV.InfluenceBones[0]))) ||
				(SV.InfluenceWeights[1] > 0 && ClothBoneIndices.ContainsItem(Chunk.BoneMap(SV.InfluenceBones[1]))) ||
				(SV.InfluenceWeights[2] > 0 && ClothBoneIndices.ContainsItem(Chunk.BoneMap(SV.InfluenceBones[2]))) ||
				(SV.InfluenceWeights[3] > 0 && ClothBoneIndices.ContainsItem(Chunk.BoneMap(SV.InfluenceBones[3]))) )
			{
				ClothToGraphicsVertMap.AddItem(VertIndex);
				INT NewIndex = AllClothVertices.AddUniqueItem(SV.Position);
				ClothWeldingDomain = Max(ClothWeldingDomain, NewIndex+1);
				ClothWeldingMap.AddItem(NewIndex);
			}

			VertIndex++;
		}
	}

	// This is the divider between the 'free' vertices, and those that will be fixed.
	NumFreeClothVerts = ClothToGraphicsVertMap.Num();

	// Bail out if no cloth verts found.
	if(NumFreeClothVerts == 0)
	{
		return;
	}

	// The vertex buffer will have all the cloth verts, and then all the fixed verts.

	// Iterate over triangles, finding connected non-cloth verts
	for(INT i=0; i<LODModel->MultiSizeIndexContainer.GetIndexBuffer()->Num(); i+=3)
	{
		DWORD Index0 = LODModel->MultiSizeIndexContainer.GetIndexBuffer()->Get(i+0);
		DWORD Index1 = LODModel->MultiSizeIndexContainer.GetIndexBuffer()->Get(i+1);
		DWORD Index2 = LODModel->MultiSizeIndexContainer.GetIndexBuffer()->Get(i+2);

		// Its a 'free' vert if its in the array, and before NumFreeClothVerts.
		INT Index0InClothVerts = ClothToGraphicsVertMap.FindItemIndex(Index0);
		UBOOL Index0IsCloth = (Index0InClothVerts != INDEX_NONE) && (Index0InClothVerts < NumFreeClothVerts);

		INT Index1InClothVerts = ClothToGraphicsVertMap.FindItemIndex(Index1);
		UBOOL Index1IsCloth = (Index1InClothVerts != INDEX_NONE) && (Index1InClothVerts < NumFreeClothVerts);

		INT Index2InClothVerts = ClothToGraphicsVertMap.FindItemIndex(Index2);
		UBOOL Index2IsCloth = (Index2InClothVerts != INDEX_NONE) && (Index2InClothVerts < NumFreeClothVerts);

		// If this is a triangle that should be part of the cloth mesh (at least one vert is 'free'), 
		// add it to the cloth index buffer.
		if( Index0IsCloth || Index1IsCloth || Index2IsCloth )
		{
			// If this vert is not free ...
			if(!Index0IsCloth)
			{
				// Add to ClothToGraphicsVertMap (if not already present), and then to index buffer.
				const INT VIndex = ClothToGraphicsVertMap.AddUniqueItem(Index0);		
				ClothIndexBuffer.AddItem(VIndex);

				if (ClothToGraphicsVertMap.Num() > ClothWeldingMap.Num())
				{
					ClothWeldingMap.AddItem(ClothWeldingDomain++);
				}
			}
			// If this vert is part of the cloth, we have its location in the overall vertex buffer
			else
			{
				ClothIndexBuffer.AddItem(Index0InClothVerts);
			}

			// We do vertex 2 now, to change the winding order (Novodex likes it this way).
			if(!Index2IsCloth)
			{
				INT VertIndex = ClothToGraphicsVertMap.AddUniqueItem(Index2);		
				ClothIndexBuffer.AddItem(VertIndex);

				if (ClothToGraphicsVertMap.Num() > ClothWeldingMap.Num())
				{
					ClothWeldingMap.AddItem(ClothWeldingDomain++);
				}

			}
			else
			{
				ClothIndexBuffer.AddItem(Index2InClothVerts);
			}

			// Repeat for vertex 1
			if(!Index1IsCloth)
			{
				INT VertIndex = ClothToGraphicsVertMap.AddUniqueItem(Index1);		
				ClothIndexBuffer.AddItem(VertIndex);

				if (ClothToGraphicsVertMap.Num() > ClothWeldingMap.Num())
				{
					ClothWeldingMap.AddItem(ClothWeldingDomain++);
				}
			}
			else
			{
				ClothIndexBuffer.AddItem(Index1InClothVerts);
			}
		}
	}

#if !UE3_RETAIL_TD
	GenerateClothMovementScale();
#endif

	// Check Welding map, if it's the identity then we don't need it at all
	// If it's not the identity then it means that the domain is bigger than range and thus the last value can't be the size of the domain
	if (bForceNoWelding || (ClothWeldingMap(ClothWeldingMap.Num()-1) == ClothWeldingMap.Num() - 1))
	{
		if (!bForceNoWelding)
		{
			check(ClothWeldingDomain == ClothWeldingMap.Num());
		}
		ClothWeldingMap.Empty();
		ClothWeldedIndices.Empty();
	}

	if (ClothWeldingMap.Num() > 0)
	{
		ClothWeldedIndices = ClothIndexBuffer;
		for (INT i = 0; i < ClothWeldedIndices.Num(); i++)
		{
			check(ClothWeldedIndices(i) < ClothWeldingMap.Num());
			ClothWeldedIndices(i) = ClothWeldingMap(ClothWeldedIndices(i));
		}
	}

	//Build tables of cloth vertices which are to be attached to bodies associated with the PhysicsAsset

	for(INT i=0; i<ClothSpecialBones.Num(); i++)
	{
		ClothSpecialBones(i).AttachedVertexIndices.Empty();

		INT BoneIndex = MatchRefBone(ClothSpecialBones(i).BoneName);
		if(BoneIndex != INDEX_NONE)
		{
			check(BoneIndex < 255);

			INT VertIndex = 0;
			for(INT ChunkIndex = 0;ChunkIndex < LODModel->Chunks.Num();ChunkIndex++)
			{
				FSkelMeshChunk& Chunk = LODModel->Chunks(ChunkIndex);

				for(INT j=0; j<Chunk.GetNumRigidVertices(); j++)
				{
					FRigidSkinVertex& RV = Chunk.RigidVertices(j);

					if(Chunk.BoneMap(RV.Bone) == BoneIndex)
					{
						//Map the graphics index to the unwelded cloth index.
						INT ClothVertexIndex = ClothToGraphicsVertMap.FindItemIndex(VertIndex);
						
						if(ClothVertexIndex != INDEX_NONE)
						{
							//We want the welded vertex index...
							if (ClothWeldingMap.Num() > 0)
							{
								ClothVertexIndex = ClothWeldingMap(ClothVertexIndex);
							}
							
							ClothSpecialBones(i).AttachedVertexIndices.AddItem(ClothVertexIndex);
						}
						//else the vertex is not in the cloth.
					}


					VertIndex++; 
				}

				//Only allow attachment to rigid skinned vertices.
				VertIndex += Chunk.GetNumSoftVertices();
			}
		}
	}
}

/* Build a mapping from a set of 3 indices(a triangle) to the location in the index buffer */
void USkeletalMesh::BuildClothTornTriMap()
{
	UBOOL bNeedsTornTriMap = bEnableClothTearing;
#if !UE3_RETAIL_TD
	bNeedsTornTriMap |= bEnableValidBounds;
#endif
	if (!bNeedsTornTriMap || ClothTornTriMap.Num() || ClothWeldingMap.Num())
	{
		return;
	}
	
	if( NumFreeClothVerts == 0 )
	{
		return;
	}

	FStaticLODModel* LODModel = &LODModels(0);

	GraphicsIndexIsCloth.Empty(LODModel->NumVertices);
	GraphicsIndexIsCloth.Add(LODModel->NumVertices);

	for(INT i=0; i<LODModel->MultiSizeIndexContainer.GetIndexBuffer()->Num(); i+=3)
	{
		DWORD Index0 = LODModel->MultiSizeIndexContainer.GetIndexBuffer()->Get(i+0);
		DWORD Index1 = LODModel->MultiSizeIndexContainer.GetIndexBuffer()->Get(i+1);
		DWORD Index2 = LODModel->MultiSizeIndexContainer.GetIndexBuffer()->Get(i+2);

		// Its a 'free' vert if its in the array, and before NumFreeClothVerts.
		INT Index0InClothVerts = ClothToGraphicsVertMap.FindItemIndex(Index0);
		UBOOL Index0IsCloth = (Index0InClothVerts != INDEX_NONE) && (Index0InClothVerts < NumFreeClothVerts);

		INT Index1InClothVerts = ClothToGraphicsVertMap.FindItemIndex(Index1);
		UBOOL Index1IsCloth = (Index1InClothVerts != INDEX_NONE) && (Index1InClothVerts < NumFreeClothVerts);

		INT Index2InClothVerts = ClothToGraphicsVertMap.FindItemIndex(Index2);
		UBOOL Index2IsCloth = (Index2InClothVerts != INDEX_NONE) && (Index2InClothVerts < NumFreeClothVerts);

		// save if vertices are cloth or not for rendering (FSkeletalMeshObjectCPUSkin::CacheVertices)
		GraphicsIndexIsCloth(Index0) = Index0IsCloth;
		GraphicsIndexIsCloth(Index1) = Index1IsCloth;
		GraphicsIndexIsCloth(Index2) = Index2IsCloth;

		if(Index0IsCloth || Index1IsCloth || Index2IsCloth)
		{
			check(Index0InClothVerts < 0xffFF);
			check(Index1InClothVerts < 0xffFF);
			check(Index2InClothVerts < 0xffFF);

			QWORD i0 = Index0InClothVerts;
			QWORD i1 = Index1InClothVerts;
			QWORD i2 = Index2InClothVerts;

			QWORD PackedTri = i0 + (i1 << 16) + (i2 << 32);

			//check(!ClothTornTriMap.HasKey(PackedTri));
			ClothTornTriMap.Set(PackedTri, i);
		}
	}

}

UBOOL USkeletalMesh::IsOnlyClothMesh() const
{
	const FStaticLODModel* LODModel = &LODModels(0);
	if(LODModel == NULL)
		return FALSE;

	//Cache this?
	INT VertexCount = 0;
	for(INT ChunkIndex = 0;ChunkIndex < LODModel->Chunks.Num();ChunkIndex++)
	{
		const FSkelMeshChunk& Chunk = LODModel->Chunks(ChunkIndex);

		VertexCount += Chunk.GetNumRigidVertices();
		VertexCount += Chunk.GetNumSoftVertices();
	}

	if(VertexCount == NumFreeClothVerts)
		return TRUE;
	else
		return FALSE;
}

#if WITH_NOVODEX && !NX_DISABLE_CLOTH

/**
 * We must factor out the retrieval of the cloth positions so that we can use it to initialize the 
 * cloth buffers on cloth creation. Sadly we cant just use saveToDesc() on the cloth mesh because
 * it returns permuted cloth vertices.
*/
UBOOL USkeletalMesh::ComputeClothSectionVertices(TArray<FVector>& ClothSectionVerts, FLOAT InScale, UBOOL ForceNoWelding)
{
		// Build vertex buffer with _all_ verts in skeletal mesh.
	FStaticLODModel* LODModel = &LODModels(0);
	TArray<FVector>	ClothVerts;

	for(INT ChunkIndex = 0;ChunkIndex < LODModel->Chunks.Num();ChunkIndex++)
	{
		FSkelMeshChunk& Chunk = LODModel->Chunks(ChunkIndex);

		if(Chunk.GetNumRigidVertices() > 0)
		{
			for(INT VertIdx=0; VertIdx<Chunk.GetNumRigidVertices(); VertIdx++)
			{
				FGPUSkinVertexBase* SrcRigidVertex = LODModel->VertexBufferGPUSkin.GetVertexPtr(Chunk.GetRigidVertexBufferIndex()+VertIdx);
				ClothVerts.AddItem( LODModel->VertexBufferGPUSkin.GetVertexPosition(SrcRigidVertex)* InScale * U2PScale );
			}
		}

		if(Chunk.GetNumSoftVertices() > 0)
		{
			for(INT VertIdx=0; VertIdx<Chunk.GetNumSoftVertices(); VertIdx++)
			{
				ClothVerts.AddItem( LODModel->VertexBufferGPUSkin.GetVertexPosition(Chunk.GetSoftVertexBufferIndex()+VertIdx)* InScale * U2PScale );
			}
		}
	}

	if (ClothVerts.Num() == 0)
	{
		return FALSE;
	}

	// Build initial vertex buffer for cloth section - pulling in just the verts we want.

	if (ClothWeldingMap.Num() == 0 || ForceNoWelding)
	{
		if(ClothSectionVerts.Num() < ClothToGraphicsVertMap.Num())
		{
			ClothSectionVerts.Empty();
			ClothSectionVerts.AddZeroed(ClothToGraphicsVertMap.Num());
		}

		for(INT i=0; i<ClothToGraphicsVertMap.Num(); i++)
		{
			ClothSectionVerts(i) = ClothVerts(ClothToGraphicsVertMap(i));
		}
	}
	else
	{
		if(ClothSectionVerts.Num() < ClothWeldingMap.Num())
		{
			ClothSectionVerts.Empty();
			ClothSectionVerts.AddZeroed(ClothWeldingDomain);
		}

		for(INT i=0; i<ClothWeldingMap.Num(); i++)
		{
			INT Mapped = ClothWeldingMap(i);
			ClothSectionVerts(Mapped) = ClothVerts(ClothToGraphicsVertMap(i));
		}
	}

	return TRUE;
}

/** Get the cooked NxClothMesh for this mesh at the given scale. */
NxClothMesh* USkeletalMesh::GetClothMeshForScale(FLOAT InScale)
{
#if WITH_PHYSX_COOKING
	check(ClothMesh.Num() == ClothMeshScale.Num());

	// Look to see if we already have this mesh at this scale.
	for(INT i=0; i<ClothMesh.Num(); i++)
	{
		if( Abs(InScale - ClothMeshScale(i)) < KINDA_SMALL_NUMBER )
		{
			return (NxClothMesh*)ClothMesh(i);
		}
	}

	// If we have no info about cloth mesh - we can't do anything.
	// This would be generated using BuildClothMapping.
	if(ClothToGraphicsVertMap.Num() == 0)
	{
		return NULL;
	}

	TArray<FVector> ClothSectionVerts;

	if(!ComputeClothSectionVertices(ClothSectionVerts, InScale))
	{
		return NULL;
	}

	// Fill in cloth description
	NxClothMeshDesc Desc;
	Desc.points = ClothSectionVerts.GetData();
	Desc.numVertices = ClothSectionVerts.Num();
	Desc.pointStrideBytes = sizeof(FVector);

	if (ClothWeldingMap.Num() == 0)
	{
		Desc.triangles = ClothIndexBuffer.GetData();
		Desc.numTriangles = ClothIndexBuffer.Num()/3;
		Desc.triangleStrideBytes = 3*sizeof(INT);
	}
	else
	{
		check(ClothWeldedIndices.Num() > 0);
		Desc.triangles = ClothWeldedIndices.GetData();
		Desc.numTriangles = ClothWeldedIndices.Num()/3;
		Desc.triangleStrideBytes = 3*sizeof(INT);
	}
	
#if !UE3_RETAIL_TD
	TArray<INT> ClothVertFlags;
#endif

	if(bEnableClothTearing && (ClothWeldingMap.Num() == 0))
	{	
		Desc.flags |= NX_CLOTH_MESH_TEARABLE;

#if !UE3_RETAIL_TD
		bool bTearableBonesFound = false;

		//Size to the number of verts
		ClothVertFlags.AddZeroed( ClothSectionVerts.Num() );

		for(INT i=0; i<ClothSpecialBones.Num(); i++)
		{
			if( ClothSpecialBones(i).BoneType == CLOTHBONE_TearLine )
			{
				//We have found bones marked as tearlines, if they are empty, no verts will tear
				bTearableBonesFound = true;

				//Spin through the verts and mark them as tearable
				for(INT j=0; j<ClothSpecialBones(i).AttachedVertexIndices.Num(); j++)
				{
					INT VertexIndex = ClothSpecialBones(i).AttachedVertexIndices(j);
					ClothVertFlags(VertexIndex) = NX_CLOTH_VERTEX_TEARABLE;
				}
			}
		}
		if( bTearableBonesFound )
		{
			Desc.vertexFlagStrideBytes = sizeof(NxU32);
			Desc.vertexFlags = ClothVertFlags.GetData();
		}
#endif
	}

#if !UE3_RETAIL_TD
	Desc.numHierarchyLevels = Max(ClothHierarchyLevels, 0);
#endif

	// Cook mesh
	TArray<BYTE> TempData;
	FNxMemoryBuffer Buffer(&TempData);
	GNovodexCooking->NxCookClothMesh(Desc, Buffer);
	NxClothMesh* NewClothMesh = GNovodexSDK->createClothMesh(Buffer);

	ClothMesh.AddItem( NewClothMesh );
	ClothMeshScale.AddItem( InScale );

	//Make sure we have built the data needed for tearing.
	//Could do this during editing if we had proper serialization for TMaps(ie in BuildClothMapping().

	BuildClothTornTriMap();

	return NewClothMesh;
#else
	return NULL;
#endif
}
#endif

////// SKELETAL MESH THUMBNAIL SUPPORT ////////

/** 
 * Returns a one line description of an object for viewing in the thumbnail view of the generic browser
 */
/** 
 * Returns detailed info to populate listview columns
 */
