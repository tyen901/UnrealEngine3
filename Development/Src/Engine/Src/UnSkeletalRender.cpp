/*=============================================================================
	UnSkeletalRender.cpp: Skeletal mesh skinning/rendering code.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "EnginePhysicsClasses.h"
#include "UnSkeletalRender.h"

/*-----------------------------------------------------------------------------
Globals
-----------------------------------------------------------------------------*/

// smallest blend weight for morph targets
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
void FSkeletalMeshShadowVertexBuffer::InitDynamicRHI()
{
	if (NumVertices)
	{
		VertexBufferRHI = RHICreateVertexBuffer(2 * NumVertices * sizeof(FVector4), NULL, RUF_Dynamic);
	}
}

void FSkeletalMeshShadowVertexBuffer::ReleaseDynamicRHI()
{
	VertexBufferRHI.SafeRelease();
}

void FSkeletalMeshShadowVertexBuffer::Update(const void* Positions, UINT Stride) const
{
	if (NumVertices)
	{
		const BYTE* Source = static_cast<const BYTE*>(Positions);
		FVector4* Vertices = static_cast<FVector4*>(
			RHILockVertexBuffer(VertexBufferRHI, 0, 2 * NumVertices * sizeof(FVector4), FALSE));
		for (UINT Index = 0; Index < NumVertices; ++Index)
		{
			const FVector& Position = *reinterpret_cast<const FVector*>(Source + Index * Stride);
			Vertices[Index] = FVector4(Position, 0.f);
			Vertices[Index + NumVertices] = FVector4(Position, 1.f);
		}
		RHIUnlockVertexBuffer(VertexBufferRHI);
	}
}

void CalcSkeletalShadowPlaneDots(FLOAT* PlaneDots, const FStaticLODModel& Model,
	const FVector4& LocalLightPosition, const void* Positions, UINT Stride)
{
	const BYTE* Source = static_cast<const BYTE*>(Positions);
	const FVector LightPosition(LocalLightPosition.X, LocalLightPosition.Y, LocalLightPosition.Z);
	for (INT FirstIndex = 0; FirstIndex < Model.ShadowIndices.Num(); FirstIndex += 3)
	{
		const FVector& A = *reinterpret_cast<const FVector*>(Source + Stride * Model.ShadowIndices(FirstIndex));
		const FVector& B = *reinterpret_cast<const FVector*>(Source + Stride * Model.ShadowIndices(FirstIndex + 1));
		const FVector& C = *reinterpret_cast<const FVector*>(Source + Stride * Model.ShadowIndices(FirstIndex + 2));
		const FVector Normal = (B - C) ^ (A - C);
		const FVector ToLight = LightPosition - A * LocalLightPosition.W;
		*PlaneDots++ = (Normal.Z * ToLight.Z + Normal.Y * ToLight.Y) + Normal.X * ToLight.X;
	}
}

static UBOOL IsShadowFacing(FLOAT PlaneDot)
{
	DWORD Bits;
	appMemcpy(&Bits, &PlaneDot, sizeof(Bits));
	return Bits >> 31;
}

void BuildSkeletalShadowVolumeIndices(TArray<WORD>& Indices, const FStaticLODModel& Model,
	const FLOAT* PlaneDots)
{
	const WORD ExtrudeOffset = static_cast<WORD>(Model.NumVertices);
	Indices.Empty(Model.ShadowIndices.Num() * 2);
	for (INT Triangle = 0; Triangle < Model.ShadowIndices.Num() / 3; ++Triangle)
	{
		if (IsShadowFacing(PlaneDots[Triangle]))
		{
			const WORD A = Model.ShadowIndices(Triangle * 3);
			const WORD B = Model.ShadowIndices(Triangle * 3 + 1);
			const WORD C = Model.ShadowIndices(Triangle * 3 + 2);
			const INT Base = Indices.Add(6);
			Indices(Base) = C + ExtrudeOffset;
			Indices(Base + 1) = B + ExtrudeOffset;
			Indices(Base + 2) = A + ExtrudeOffset;
			Indices(Base + 3) = A;
			Indices(Base + 4) = B;
			Indices(Base + 5) = C;
		}
	}
	for (INT EdgeIndex = 0; EdgeIndex < Model.Edges.Num(); ++EdgeIndex)
	{
		const FMeshEdge& Edge = Model.Edges(EdgeIndex);
		const UBOOL bFront = IsShadowFacing(PlaneDots[Edge.Faces[0]]);
		const UBOOL bOpposite = Edge.Faces[1] != INDEX_NONE && IsShadowFacing(PlaneDots[Edge.Faces[1]]);
		if (bFront != bOpposite)
		{
			const WORD A = static_cast<WORD>(Edge.Vertices[bFront ? 0 : 1]);
			const WORD B = static_cast<WORD>(Edge.Vertices[bFront ? 1 : 0]);
			const INT Base = Indices.Add(6);
			Indices(Base) = B;
			Indices(Base + 1) = B + ExtrudeOffset;
			Indices(Base + 2) = A + ExtrudeOffset;
			Indices(Base + 3) = A + ExtrudeOffset;
			Indices(Base + 4) = A;
			Indices(Base + 5) = B;
		}
	}
}
#endif

const FLOAT MinMorphBlendWeight = 0.01f;
// largest blend weight for morph targets
const FLOAT MaxMorphBlendWeight = 5.0f;

/*-----------------------------------------------------------------------------
FSkeletalMeshObject
-----------------------------------------------------------------------------*/

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
UBOOL USkeletalMeshComponent::UpdateLODStatus()
{
	const INT MaxLOD = SkeletalMesh->LODModels.Num() - 1;
	if (ForcedLodModel > 0)
	{
		PredictedLODLevel = Clamp(ForcedLodModel - 1,0,MaxLOD);
	}
	else
	{
		PredictedLODLevel = MeshObject ? Clamp(MeshObject->MinDesiredLODLevel + GSystemSettings.SkeletalMeshLODBias,0,MaxLOD) : MaxLOD;
	}

	const UBOOL bChanged = PredictedLODLevel != OldPredictedLODLevel;
	OldPredictedLODLevel = PredictedLODLevel;
	if (bChanged)
	{
		bRequiredBonesUpToDate = FALSE;
		if (Animations)
		{
			TArray<UAnimNodeSequence*> Nodes;
			Animations->GetAnimSeqNodes(Nodes);
			for (INT Index = 0; Index < Nodes.Num(); ++Index)
			{
				Nodes(Index)->CachedBoneAtoms.Empty();
			}
		}
	}

	if (MeshObject)
	{
		MaxDistanceFactor = MeshObject->MaxDistanceFactor;
		if (ClothSim && ClothMaxBlendDistance >= 0.f)
		{
			const FLOAT Distance = (MeshObject->LatestViewOrigin - LocalToWorld.GetOrigin()).Size();
			if (Distance > ClothMaxBlendDistance)
			{
				ClothDynamicBlendWeight = 0.f;
			}
			else if (Distance > ClothMinBlendDistance)
			{
				ClothDynamicBlendWeight = ClothBlendWeight *
					(1.f - (Distance - ClothMinBlendDistance) / (ClothMaxBlendDistance - ClothMinBlendDistance));
			}
			else
			{
				ClothDynamicBlendWeight = ClothBlendWeight;
			}
		}
	}

	return bChanged;
}
#else
UBOOL USkeletalMeshComponent::UpdateLODStatus()
{
	// Predict the best (min) LOD level we are going to need. Basically we use the Min (best) LOD the renderer desired last frame.
	// Because we update bones based on this LOD level, we have to update bones to this LOD before we can allow rendering at it.

	// Support forcing to a particular LOD.
	if(ForcedLodModel > 0)
	{
		PredictedLODLevel = ::Clamp(ForcedLodModel - 1, 0, SkeletalMesh->LODModels.Num()-1);
	}
	else
	{
		// If no MeshObject - just assume lowest LOD.
		if(MeshObject)
		{
			PredictedLODLevel = ::Clamp(MeshObject->MinDesiredLODLevel + GSystemSettings.SkeletalMeshLODBias, 0, SkeletalMesh->LODModels.Num()-1);
		}
		else
		{
			PredictedLODLevel = SkeletalMesh->LODModels.Num()-1;
		}
	}

	// now check to see if we have a MinLODLevel
	if( ( MinLodModel > 0 ) && ( MinLodModel <= SkeletalMesh->LODModels.Num()-1 ) )
	{
		PredictedLODLevel = ::Clamp(PredictedLODLevel, MinLodModel, SkeletalMesh->LODModels.Num()-1);
	}

	// See if LOD has changed. 
	UBOOL bLODChanged = (PredictedLODLevel != OldPredictedLODLevel);
	OldPredictedLODLevel = PredictedLODLevel;

	//If so, we need to recalc required bones.	
	if( bLODChanged )
	{
		bRequiredBonesUpToDate = FALSE;
	}

	// Read back MaxDistanceFactor from the render object.
	if(MeshObject)
	{
		MaxDistanceFactor = MeshObject->MaxDistanceFactor;

#if CHART_DISTANCE_FACTORS
		// Only chart DistanceFactor if it was actually rendered recently
		if(bChartDistanceFactor && ((LastRenderTime > GWorld->GetWorldInfo()->TimeSeconds - 1.0f) || bUpdateSkelWhenNotRendered))
		{
			AddDistanceFactorToChart(MaxDistanceFactor);
		}
#endif // CHART_DISTANCE_FACTORS

		// Cloth LOD
		if ( ClothSim )
		{
			ClothDynamicBlendWeight = ClothBlendWeight;

			// If using cloth distance factor
			if(ClothBlendMinDistanceFactor >= 0.0f)
			{
				if ( MaxDistanceFactor < ClothBlendMinDistanceFactor )
				{
					ClothDynamicBlendWeight = 0.0f;
				}
				else if ( MaxDistanceFactor < ClothBlendMaxDistanceFactor )
				{
					ClothDynamicBlendWeight = (MaxDistanceFactor - ClothBlendMinDistanceFactor) / (ClothBlendMaxDistanceFactor - ClothBlendMinDistanceFactor);
					ClothDynamicBlendWeight *= ClothBlendWeight;
				}
			}
		}

#if WITH_APEX
		if(bLODChanged)
		{
			FIApexClothing *Clothing = GetApexClothing();
			if ( Clothing )
			{
				Clothing->SetGraphicalLod(PredictedLODLevel);
			}
		}
#endif

	}

	return bLODChanged;
}
#endif

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
static_assert(sizeof(FSkeletalMeshObject) == 0x34);
static_assert(offsetof(FSkeletalMeshObject,MinDesiredLODLevel) == 0x04);
static_assert(offsetof(FSkeletalMeshObject,MaxDistanceFactor) == 0x08);
static_assert(offsetof(FSkeletalMeshObject,LatestViewOrigin) == 0x0c);
#endif

/** 
*	Given a set of views, update the MinDesiredLODLevel member to indicate the minimum (ie best) LOD we would like to use to render this mesh. 
*	This is called from the rendering thread (PreRender) so be very careful what you read/write to.
*	If this is the first render for the frame, will just set MinDesiredLODLevel - otherwise will set it to min of current MinDesiredLODLevel and calculated value.
*/
void FSkeletalMeshObject::UpdateMinDesiredLODLevel(const FSceneView* View, const FBoxSphereBounds& Bounds, INT FrameNumber)
{
	const FVector4 ScreenPosition( View->WorldToScreen(Bounds.Origin) );
	const FLOAT ScreenRadius = Max((FLOAT)View->SizeX / 2.0f * View->ProjectionMatrix.M[0][0],
		(FLOAT)View->SizeY / 2.0f * View->ProjectionMatrix.M[1][1]) * Bounds.SphereRadius / Max(ScreenPosition.W,1.0f);
	const FLOAT LODFactor = ScreenRadius / 320.0f;

	check( SkeletalMesh->LODInfo.Num() == SkeletalMesh->LODModels.Num() );

	// Need the current LOD
	const INT CurrentLODLevel = GetLOD();
	const FLOAT HysteresisOffset = 0.f;

	INT NewLODLevel = 0;
	// Iterate from worst to best LOD
	for(INT LODLevel = SkeletalMesh->LODModels.Num()-1; LODLevel > 0; LODLevel--) 
	{
		// Get DistanceFactor for this LOD
		FLOAT LODDistanceFactor = SkeletalMesh->LODInfo(LODLevel).DisplayFactor;

		// If we are considering shifting to a better (lower) LOD, bias with hysteresis.
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
		if(LODLevel < CurrentLODLevel)
#else
		if(LODLevel <= CurrentLODLevel)
#endif
		{
			LODDistanceFactor += SkeletalMesh->LODInfo(LODLevel).LODHysteresis;
		}

		// If have passed this boundary, use this LOD
		if(LODDistanceFactor > LODFactor)
		{
			NewLODLevel = LODLevel;
			break;
		}
	}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	LatestViewOrigin = FVector(View->ViewOrigin);
#endif

	// Different path for first-time vs subsequent-times in this function (ie splitscreen)
	if(FrameNumber != LastFrameNumber)
	{
		// Copy last frames value to the version that will be read by game thread
		MaxDistanceFactor = WorkingMaxDistanceFactor;
		MinDesiredLODLevel = WorkingMinDesiredLODLevel;
		LastFrameNumber = FrameNumber;

		WorkingMaxDistanceFactor = LODFactor;
		WorkingMinDesiredLODLevel = NewLODLevel;
	}
	else
	{
		WorkingMaxDistanceFactor = ::Max(WorkingMaxDistanceFactor, LODFactor);
		WorkingMinDesiredLODLevel = ::Min(WorkingMinDesiredLODLevel, NewLODLevel);
	}
}

/**
 * List of chunks to be rendered based on instance weight usage. Full swap of weights will render with its own chunks.
 * @return Chunks to iterate over for rendering
 */
const TArray<FSkelMeshChunk>& FSkeletalMeshObject::GetRenderChunks(INT InLODIndex) const
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	return SkeletalMesh->LODModels(InLODIndex).Chunks;
#else
	const FStaticLODModel& LOD = SkeletalMesh->LODModels(InLODIndex);
	const FSkelMeshObjectLODInfo& MeshLODInfo = LODInfo(InLODIndex);
	const UBOOL bUseInstance = MeshLODInfo.bUseInstancedVertexInfluences && 
		MeshLODInfo.InstanceWeightUsage == IWU_FullSwap && 
		LOD.VertexInfluences.IsValidIndex(MeshLODInfo.InstanceWeightIdx) &&
		LOD.VertexInfluences(MeshLODInfo.InstanceWeightIdx).Chunks.Num() > 0;
	return bUseInstance ? LOD.VertexInfluences(MeshLODInfo.InstanceWeightIdx).Chunks : LOD.Chunks;
#endif
}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
/**
 * Update the hidden material section flags for an LOD entry
 *
 * @param InLODIndex - LOD entry to update hidden material flags for
 * @param HiddenMaterials - array of hidden material sections
 */
void FSkeletalMeshObject::SetHiddenMaterials(INT InLODIndex,const TArray<UBOOL>& HiddenMaterials)
{
	check(LODInfo.IsValidIndex(InLODIndex));
	LODInfo(InLODIndex).HiddenMaterials = HiddenMaterials;		
}

/**
 * Determine if the material section entry for an LOD is hidden or not
 *
 * @param InLODIndex - LOD entry to get hidden material flags for
 * @param MaterialIdx - index of the material section to check
 */
UBOOL FSkeletalMeshObject::IsMaterialHidden(INT InLODIndex,INT MaterialIdx) const
{
	check(LODInfo.IsValidIndex(InLODIndex));
	return LODInfo(InLODIndex).HiddenMaterials.IsValidIndex(MaterialIdx) && LODInfo(InLODIndex).HiddenMaterials(MaterialIdx);
}
/**
 * Initialize the array of LODInfo based on the settings of the current skel mesh component
 */
void FSkeletalMeshObject::InitLODInfos(const USkeletalMeshComponent* SkelComponent)
{
	LODInfo.Empty(SkeletalMesh->LODInfo.Num());
	for (INT Idx=0; Idx < SkeletalMesh->LODInfo.Num(); Idx++)
	{
		FSkelMeshObjectLODInfo& MeshLODInfo = *new(LODInfo) FSkelMeshObjectLODInfo();
		if (SkelComponent->LODInfo.IsValidIndex(Idx))
		{
			const FSkelMeshComponentLODInfo &Info = SkelComponent->LODInfo(Idx);

			MeshLODInfo.HiddenMaterials = Info.HiddenMaterials;
			MeshLODInfo.InstanceWeightIdx = Info.InstanceWeightIdx;
			MeshLODInfo.InstanceWeightUsage = (EInstanceWeightUsage)Info.InstanceWeightUsage;

			// force toggle instance weight usage before skeletal mesh gets reinitialized
			MeshLODInfo.bUseInstancedVertexInfluences = Info.bAlwaysUseInstanceWeights && !GSystemSettings.bDisableSkeletalInstanceWeights;
		}		
	}
}
#endif

/*-----------------------------------------------------------------------------
Global functions
-----------------------------------------------------------------------------*/

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
void UpdateRefToLocalMatrices(TArray<FMatrix>& ReferenceToLocal,const USkeletalMeshComponent* Component,INT LODIndex)
{
	const USkeletalMesh* const Mesh = Component->SkeletalMesh;
	const USkeletalMeshComponent* const Parent = Component->ParentAnimComponent;
	const TArray<FMatrix>& RefBases = Mesh->RefBasesInvMatrix;
	const TArray<WORD>& ActiveBones = Mesh->LODModels(LODIndex).ActiveBoneIndices;
	if (ReferenceToLocal.Num() != RefBases.Num())
	{
		ReferenceToLocal.Empty(RefBases.Num());
		ReferenceToLocal.Add(RefBases.Num());
	}

	const UBOOL bUseParent = Parent && Component->ParentBoneMap.Num() == Mesh->RefSkeleton.Num();
	const TArray<FMatrix>& Bases = bUseParent ? Parent->SpaceBases : Component->SpaceBases;
	for (INT Index = 0; Index < ActiveBones.Num(); ++Index)
	{
		const INT BoneIndex = ActiveBones(Index);
		const INT SourceIndex = bUseParent ? Component->ParentBoneMap(BoneIndex) : BoneIndex;
		ReferenceToLocal(BoneIndex) = RefBases.IsValidIndex(BoneIndex) && Bases.IsValidIndex(SourceIndex)
		                            ? RefBases(BoneIndex) * Bases(SourceIndex) : FMatrix::Identity;
	}
}
#else
/**
 * Utility function that fills in the array of ref-pose to local-space matrices using 
 * the mesh component's updated space bases
 * @param	ReferenceToLocal - matrices to update
 * @param	SkeletalMeshComponent - mesh primitive with updated bone matrices
 * @param	LODIndex - each LOD has its own mapping of bones to update
 * @param	ExtraRequiredBoneIndices - any extra bones apart from those active in the LOD that we'd like to update
 */
void UpdateRefToLocalMatrices( TArray<FBoneAtom>& ReferenceToLocal, const USkeletalMeshComponent* SkeletalMeshComponent, INT LODIndex, const TArray<WORD>* ExtraRequiredBoneIndices )
{
	const USkeletalMesh* const ThisMesh = SkeletalMeshComponent->SkeletalMesh;
	const USkeletalMeshComponent* const ParentComp = SkeletalMeshComponent->ParentAnimComponent;
	const FStaticLODModel& LOD = ThisMesh->LODModels(LODIndex);

	if(ReferenceToLocal.Num() != ThisMesh->RefBasesInvMatrix.Num())
	{
		ReferenceToLocal.Empty(ThisMesh->RefBasesInvMatrix.Num());
		ReferenceToLocal.Add(ThisMesh->RefBasesInvMatrix.Num());
	}

	const UBOOL bIsParentValid = ParentComp && SkeletalMeshComponent->ParentBoneMap.Num() == ThisMesh->RefSkeleton.Num();
	const TArray<WORD>* RequiredBoneSets[3] = { &LOD.ActiveBoneIndices, ExtraRequiredBoneIndices, NULL };

	// Handle case of using ParentAnimComponent for SpaceBases.
	for( INT RequiredBoneSetIndex = 0; RequiredBoneSets[RequiredBoneSetIndex]!=NULL; RequiredBoneSetIndex++ )
	{
		const TArray<WORD>& RequiredBoneIndices = *RequiredBoneSets[RequiredBoneSetIndex];

		// Get the index of the bone in this skeleton, and loop up in table to find index in parent component mesh.
		for(INT BoneIndex = 0;BoneIndex < RequiredBoneIndices.Num();BoneIndex++)
		{
			const INT ThisBoneIndex = RequiredBoneIndices(BoneIndex);

			if ( ThisMesh->RefBasesInvMatrix.IsValidIndex(ThisBoneIndex) )
			{
				FBoneAtom const *ParentMatrix = NULL;

				if( bIsParentValid)
				{
					// If valid, use matrix from parent component.
					const INT ParentBoneIndex = SkeletalMeshComponent->ParentBoneMap(ThisBoneIndex);
					if ( ParentComp->SpaceBases.IsValidIndex(ParentBoneIndex) )
					{
						ParentMatrix = &ParentComp->SpaceBases(ParentBoneIndex);
					}
				}
				else
				{
					// If we can't find this bone in the parent, we just use the reference pose.
					ParentMatrix = &SkeletalMeshComponent->SpaceBases(ThisBoneIndex);
				}

				if ( ParentMatrix )
				{
					ReferenceToLocal(ThisBoneIndex) = ThisMesh->RefBasesInvMatrix(ThisBoneIndex) * *ParentMatrix;
					checkSlow( ParentMatrix->IsRotationNormalized() );
					checkSlow( ThisMesh->RefBasesInvMatrix(ThisBoneIndex).IsRotationNormalized() );
					checkSlow( ReferenceToLocal(ThisBoneIndex).IsRotationNormalized() );
				}
				else
				{
					// On the off chance the parent matrix isn't valid, revert to identity.
					ReferenceToLocal(ThisBoneIndex) = FBoneAtom::Identity;
				}
			}
			else
			{
				// In this case we basically want Reference->Reference ie identity.
				ReferenceToLocal(ThisBoneIndex) = FBoneAtom::Identity;
			}
		}
	}
}

/**
 * Utility function that calculates the local-space origin and bone direction vectors for the
 * current pose for any TRISORT_CustomLeftRight sections.
 * @param	OutVectors - origin and direction vectors to update
 * @param	SkeletalMeshComponent - mesh primitive with updated bone matrices
 * @param	LODIndex - current LOD
 */
void UpdateCustomLeftRightVectors( TArray<FTwoVectors>& OutVectors, const USkeletalMeshComponent* SkeletalMeshComponent, INT LODIndex )
{
	const USkeletalMesh* const ThisMesh = SkeletalMeshComponent->SkeletalMesh;
	const USkeletalMeshComponent* const ParentComp = SkeletalMeshComponent->ParentAnimComponent;
	const FStaticLODModel& LOD = ThisMesh->LODModels(LODIndex);
	const FSkeletalMeshLODInfo& LODInfo = ThisMesh->LODInfo(LODIndex);

	if(OutVectors.Num() != LODInfo.TriangleSortSettings.Num())
	{
		OutVectors.Empty(LODInfo.TriangleSortSettings.Num());
		OutVectors.Add(LODInfo.TriangleSortSettings.Num());
	}

	const FVector AxisDirections[] = { FVector(1.f,0.f,0.f), FVector(0.f,1.f,0.f), FVector(0.f,0.f,1.f) };

	for ( INT SectionIndex = 0 ; SectionIndex < LOD.Sections.Num() ; ++SectionIndex )
	{
		if( LOD.Sections(SectionIndex).TriangleSorting == TRISORT_CustomLeftRight )
		{
			FName CustomLeftRightBoneName = LODInfo.TriangleSortSettings(SectionIndex).CustomLeftRightBoneName;
			if( CustomLeftRightBoneName == NAME_None )
			{
				OutVectors(SectionIndex).v1 = FVector(0,0,0);
				OutVectors(SectionIndex).v2 = AxisDirections[LODInfo.TriangleSortSettings(SectionIndex).CustomLeftRightAxis];
			}
			else
			{
				INT SpaceBasesBoneIndex = ThisMesh->MatchRefBone(CustomLeftRightBoneName);
				const USkeletalMeshComponent* SpaceBasesComp = SkeletalMeshComponent;
				
				// Handle case of using ParentAnimComponent for SpaceBases.
				if( ParentComp && SkeletalMeshComponent->ParentBoneMap.Num() == ThisMesh->RefSkeleton.Num() && SpaceBasesBoneIndex != INDEX_NONE )
				{
					// If valid, use matrix from parent component.
					SpaceBasesBoneIndex = SkeletalMeshComponent->ParentBoneMap(SpaceBasesBoneIndex);
					SpaceBasesComp = ParentComp;
				}

				if ( SpaceBasesComp->SpaceBases.IsValidIndex(SpaceBasesBoneIndex) )
				{
					const FMatrix BoneMatrix = SpaceBasesComp->SpaceBases(SpaceBasesBoneIndex).ToMatrix();
					OutVectors(SectionIndex).v1 = BoneMatrix.GetOrigin();
					OutVectors(SectionIndex).v2 = BoneMatrix.GetAxis(LODInfo.TriangleSortSettings(SectionIndex).CustomLeftRightAxis);
				}
				else
				{
					OutVectors(SectionIndex).v1 = FVector(0,0,0);
					OutVectors(SectionIndex).v2 = AxisDirections[LODInfo.TriangleSortSettings(SectionIndex).CustomLeftRightAxis];
				}
			}
		}
	}
}
#endif
