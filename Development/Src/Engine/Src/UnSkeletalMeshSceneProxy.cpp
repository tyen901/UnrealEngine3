/*=============================================================================
	UnSkeletalMeshSceneProxy.cpp: Skeletal mesh drawing and scene submission.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
#include "UnSkeletalDebugDraw.h"
#endif
#include "EngineAnimClasses.h"
#include "EnginePhysicsClasses.h"
#include "GPUSkinVertexFactory.h"
#include "UnSkeletalMeshSorting.h"
#if WITH_APEX
#include "UnNovodexSupport.h"
#include "NvApexRender.h"
#endif

/*-----------------------------------------------------------------------------
FSkeletalMeshSceneProxy
-----------------------------------------------------------------------------*/
#include "LevelUtils.h"
#include "UnSkeletalRender.h"
#include "ShadowVolumeRendering.h"

#include "ScenePrivate.h"

/**
 * Constructor.
 * @param	Component - skeletal mesh primitive being added
 */
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
static INT GetSkeletalSectionMaterialIndex(const USkeletalMesh& Mesh, INT LODIndex, const FSkelMeshSection& Section)
{
	if (LODIndex > 0 && Mesh.LODInfo(LODIndex).LODMaterialMap.IsValidIndex(Section.MaterialIndex))
	{
		return Clamp<INT>(Mesh.LODInfo(LODIndex).LODMaterialMap(Section.MaterialIndex), 0, Mesh.Materials.Num());
	}
	return Section.MaterialIndex;
}

FSkeletalMeshSceneProxy::FSkeletalMeshSceneProxy(const USkeletalMeshComponent* Component, const FColor& InBoneColor)
	: FPrimitiveSceneProxy(Component)
	, Owner(Component->GetOwner())
	, SkeletalMesh(Component->SkeletalMesh)
	, MeshObject(Component->MeshObject)
	, PhysicsAsset(Component->PhysicsAsset)
	, LevelColor(FColor(255, 255, 255))
	, PropertyColor(FColor(255, 255, 255))
	, bCastShadow(Component->CastShadow)
	, bShouldCollide(Component->ShouldCollide())
	, bDisplayBones(Component->bDisplayBones)
	, bForceWireframe(Component->bForceWireframe)
	, bMaterialsNeedMorphUsage(FALSE)
	, bIsCPUSkinned(SkeletalMesh->IsCPUSkinned())
	, MaterialViewRelevance(Component->GetMaterialViewRelevance())
	, BoneColor(InBoneColor)
{
	LODSections.AddZeroed(SkeletalMesh->LODModels.Num());
	for (INT LODIndex = 0; LODIndex < LODSections.Num(); ++LODIndex)
	{
		const FStaticLODModel& LODModel = SkeletalMesh->LODModels(LODIndex);
		const FSkeletalMeshLODInfo& LODInfo = SkeletalMesh->LODInfo(LODIndex);
		TArray<FSectionElementInfo>& Elements = LODSections(LODIndex).SectionElements;
		Elements.Reserve(LODModel.Sections.Num());
		for (INT SectionIndex = 0; SectionIndex < LODModel.Sections.Num(); ++SectionIndex)
		{
			const FSkelMeshSection& Section = LODModel.Sections(SectionIndex);
			const INT MaterialIndex = GetSkeletalSectionMaterialIndex(*SkeletalMesh, LODIndex, Section);
			UMaterialInterface* Material = Component->GetMaterial(MaterialIndex);
			if (!Material || !Material->CheckMaterialUsage(MATUSAGE_SkeletalMesh))
			{
				Material = GEngine->DefaultMaterial;
			}
			Elements.AddItem(FSectionElementInfo(Material, bCastShadow && LODInfo.bEnableShadowCasting(SectionIndex)));
		}
	}
	if (Owner)
	{
		if (const ULevelStreaming* LevelStreaming = FLevelUtils::FindStreamingLevel(Owner->GetLevel()))
		{
			LevelColor = LevelStreaming->DrawColor;
		}
	}
	GEngine->GetPropertyColorationColor(const_cast<USkeletalMeshComponent*>(Component), PropertyColor);
}
#else
FSkeletalMeshSceneProxy::FSkeletalMeshSceneProxy(const USkeletalMeshComponent* Component, const FColor& InBoneColor)
 		:	FPrimitiveSceneProxy(Component, Component->SkeletalMesh->GetFName())
		,	Owner(Component->GetOwner())
		,	SkeletalMesh(Component->SkeletalMesh)
		,	MeshObject(Component->MeshObject)
 		,	PhysicsAsset(Component->PhysicsAsset)
 		,	LevelColor(255,255,255)
		,	PropertyColor(255,255,255)
 		,	bCastShadow(Component->CastShadow)
 		,	bShouldCollide(Component->ShouldCollide())
 		,	bDisplayBones(Component->bDisplayBones)
		,	bForceWireframe(Component->bForceWireframe)
		,	bMaterialsNeedMorphUsage(FALSE)
		,	MaterialViewRelevance(Component->GetMaterialViewRelevance())
		,	BoneColor(InBoneColor)
		,   WireframeOverlayColor(255, 255, 255, 255)
{
	check(MeshObject);
	check(SkeletalMesh);

	bIsCPUSkinned = SkeletalMesh->IsCPUSkinned();

	// Don't show bones if we have a parent anim component - would be invalid refpose in that case
	if(Component->ParentAnimComponent)
	{
		bDisplayBones = FALSE;
	}

	// setup materials and performance classification for each LOD.
	LODSections.Reserve(SkeletalMesh->LODModels.Num());
	LODSections.AddZeroed(SkeletalMesh->LODModels.Num());
	for(INT LODIdx=0; LODIdx < SkeletalMesh->LODModels.Num(); LODIdx++)
	{
		const FStaticLODModel& LODModel = SkeletalMesh->LODModels(LODIdx);
		const FSkeletalMeshLODInfo& Info = SkeletalMesh->LODInfo(LODIdx);
		check( Info.bEnableShadowCasting.Num() == LODModel.Sections.Num() );
		FLODSectionElements& LODSection = LODSections(LODIdx);

		// Presize the array
		LODSection.SectionElements.Empty( LODModel.Sections.Num() );
		for(INT SectionIndex = 0;SectionIndex < LODModel.Sections.Num();SectionIndex++)
		{
			const FSkelMeshSection& Section = LODModel.Sections(SectionIndex);

			// If we are at a dropped LOD, route material index through the LODMaterialMap in the LODInfo struct.
			INT UseMaterialIndex = Section.MaterialIndex;
			if(LODIdx > 0)
			{
				if(Section.MaterialIndex < Info.LODMaterialMap.Num())
				{
					UseMaterialIndex = Info.LODMaterialMap(Section.MaterialIndex);
					UseMaterialIndex = ::Clamp( UseMaterialIndex, 0, SkeletalMesh->Materials.Num() );
				}
			}

			// If Section is hidden, do not cast shadow
			const UBOOL bSectionHidden = MeshObject->IsMaterialHidden(LODIdx,UseMaterialIndex);
            // If the material is NULL, or isn't flagged for use with skeletal meshes, it will be replaced by the default material.
			UMaterialInterface* Material = Component->GetMaterial(UseMaterialIndex);

			if (!Material || !Material->CheckMaterialUsage(MATUSAGE_SkeletalMesh))
			{
				Material = GEngine->DefaultMaterial;
				MaterialViewRelevance |= GEngine->DefaultMaterial->GetViewRelevance();
			}

#if WITH_D3D11_TESSELLATION && !defined(UE3_RETAIL_NATIVE_LOOKUP)
			const UBOOL bRequiresAdjacencyInformation = FTessellationMaterialPolicy::RequiresAdjacencyInformation( Material, &FGPUSkinVertexFactory::StaticType );
			if ( bRequiresAdjacencyInformation && LODModel.AdjacencyMultiSizeIndexContainer.IsIndexBufferValid() == FALSE )
			{
				warnf( NAME_Warning,
					TEXT("Material %s requires adjacency information, but skeletal mesh %s does not have adjacency information built. The mesh must be rebuilt to be used with this material. The mesh will be rendered with DefaultMaterial."),
					*Material->GetPathName(),
					*Component->SkeletalMesh->GetPathName() );
				Material = GEngine->DefaultMaterial;
				MaterialViewRelevance |= GEngine->DefaultMaterial->GetViewRelevance();
			}
#endif // #if WITH_D3D11_TESSELLATION && !defined(UE3_RETAIL_NATIVE_LOOKUP)
			INT ClothingIndex = -1;
#if WITH_APEX
			UBOOL SectionMatched = FALSE;
			// for every clothing asset
			for(INT ClothingAssetIdx=0; ClothingAssetIdx < SkeletalMesh->ClothingLodMap.Num(); ++ClothingAssetIdx)
			{
				if(LODIdx < SkeletalMesh->ClothingLodMap(ClothingAssetIdx).ClothingLODInfo.Num())
				{
					// for the every section in this LOD level in the asset
					const FApexClothingLodInfo& ClothingLODInfo = SkeletalMesh->ClothingLodMap(ClothingAssetIdx).ClothingLODInfo(LODIdx);
					for(INT ClothingIdx=0; ClothingIdx <ClothingLODInfo.ClothingSectionInfo.Num(); ++ClothingIdx)
					{
						if(SectionIndex == ClothingLODInfo.ClothingSectionInfo(ClothingIdx))
						{
							ClothingIndex = ClothingAssetIdx;
							SectionMatched = TRUE;
							break;
						}
					}
				}
				if(SectionMatched == TRUE)
				{
					break;
				}
			}
#endif

			LODSection.SectionElements.AddItem(
				FSectionElementInfo(
					Material,
					!bSectionHidden && bCastShadow && Info.bEnableShadowCasting( SectionIndex ),
					UseMaterialIndex,
					ClothingIndex
					));
		}
		// mapping from new sections used when swapping to instance weights to the SectionElements already setup for the base mesh
		for (INT InfluenceIdx=0; InfluenceIdx < LODModel.VertexInfluences.Num(); InfluenceIdx++)
		{
			const FSkeletalMeshVertexInfluences& VertInfluences = LODModel.VertexInfluences(InfluenceIdx);
			if (VertInfluences.Sections.Num() > 0)
			{
				// Add a new mapping since there are unique sections for the instance weights
				TArray<INT>& NewMapping = *new(LODSection.InstanceWeightsSectionElementsMapping) TArray<INT>();
				NewMapping.Empty(VertInfluences.Sections.Num());
				for (INT InstSectionIndex=0; InstSectionIndex < VertInfluences.Sections.Num(); InstSectionIndex++)
				{
					const FSkelMeshSection& InstSection = VertInfluences.Sections(InstSectionIndex);
					// find an existing entry with a matching material id
					INT FoundIdx = 0/*INDEX_NONE*/;
					for (INT SectionIndex=0; SectionIndex < LODModel.Sections.Num(); SectionIndex++)
					{
						const FSkelMeshSection& BaseSection = LODModel.Sections(SectionIndex);
						if (BaseSection.MaterialIndex == InstSection.MaterialIndex)
						{
							FoundIdx = SectionIndex;
							break;
						}
					}
					//@todo sz - need some warnings/logs when not found
					check(FoundIdx != INDEX_NONE);
					NewMapping.AddItem(FoundIdx);
				}
			}
		}
		LODSection.InstanceWeightsSectionElementsMapping.Shrink();
	}

	// Try to find a color for level coloration.
	if( Owner )
	{
		ULevel* Level = Owner->GetLevel();
		ULevelStreaming* LevelStreaming = FLevelUtils::FindStreamingLevel( Level );
		if ( LevelStreaming )
		{
			LevelColor = LevelStreaming->DrawColor;
		}
	}

	// Get a color for property coloration
	GEngine->GetPropertyColorationColor( (UObject*)Component, PropertyColor );
}
#endif

// FPrimitiveSceneProxy interface.

/**
 * Adds a decal interaction to the primitive.  This is called in the rendering thread by AddDecalInteraction_GameThread.
 */
void FSkeletalMeshSceneProxy::AddDecalInteraction_RenderingThread(const FDecalInteraction& DecalInteraction)
{
	FPrimitiveSceneProxy::AddDecalInteraction_RenderingThread( DecalInteraction );
	if ( MeshObject )
	{
		MeshObject->AddDecalInteraction_RenderingThread( DecalInteraction );
	}
}

/**
 * Removes a decal interaction from the primitive.  This is called in the rendering thread by RemoveDecalInteraction_GameThread.
 */
void FSkeletalMeshSceneProxy::RemoveDecalInteraction_RenderingThread(UDecalComponent* DecalComponent)
{
	FPrimitiveSceneProxy::RemoveDecalInteraction_RenderingThread( DecalComponent );
	if ( MeshObject )
	{
		MeshObject->RemoveDecalInteraction_RenderingThread( DecalComponent );
	}
}

/**
 *	Called during FSceneRenderer::InitViews for view processing on scene proxies before rendering them
 *  Only called for primitives that are visible and have bDynamicRelevance
 *
 *	@param	ViewFamily		The ViewFamily to pre-render for
 *	@param	VisibilityMap	A BitArray that indicates whether the primitive was visible in that view (index)
 *	@param	FrameNumber		The frame number of this pre-render
 */
void FSkeletalMeshSceneProxy::PreRenderView(const FSceneViewFamily* ViewFamily, const DWORD VisibilityMap, INT FrameNumber)
{
	/** Update the LOD level we want for this skeletal mesh (back on the game thread). */
	if (MeshObject)
	{
		for (INT ViewIndex = 0; ViewIndex < ViewFamily->Views.Num(); ViewIndex++)
		{
			if (VisibilityMap & (1<<ViewIndex))
			{
				const FSceneView* View = ViewFamily->Views(ViewIndex);
				MeshObject->UpdateMinDesiredLODLevel(View, PrimitiveSceneInfo->Bounds, FrameNumber);
			}
		}
	}
}

/**
 * Iterates over sections,chunks,elements based on current instance weight usage
 */
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
class FSkeletalMeshSectionIter
{
public:
	FSkeletalMeshSectionIter(INT, const FSkeletalMeshObject&, const FStaticLODModel& InLOD,
		const FSkeletalMeshSceneProxy::FLODSectionElements& InElements, const TArray<FSkeletalMeshLODInfo>&)
		: LOD(InLOD), Elements(InElements), SectionIndex(0)
	{
	}

	operator UBOOL() const { return SectionIndex < LOD.Sections.Num(); }
	void operator++() { ++SectionIndex; }
	const FSkelMeshSection& GetSection() const { return LOD.Sections(SectionIndex); }
	const FSkelMeshChunk& GetChunk() const { return LOD.Chunks(GetSection().ChunkIndex); }
	const FSkeletalMeshSceneProxy::FSectionElementInfo& GetSectionElementInfo() const
	{
		return Elements.SectionElements(SectionIndex);
	}

private:
	const FStaticLODModel& LOD;
	const FSkeletalMeshSceneProxy::FLODSectionElements& Elements;
	INT SectionIndex;
};
#else
class FSkeletalMeshSectionIter
{
public:
	FSkeletalMeshSectionIter(const INT InLODIdx, const FSkeletalMeshObject& InMeshObject, const FStaticLODModel& InLODModel, const FSkeletalMeshSceneProxy::FLODSectionElements& InLODSectionElements, const TArray<FSkeletalMeshLODInfo>& InLODInfo)
		: bUseInstance(
			InMeshObject.LODInfo(InLODIdx).bUseInstancedVertexInfluences &&
			InMeshObject.LODInfo(InLODIdx).InstanceWeightUsage == IWU_FullSwap &&
			InLODModel.VertexInfluences.IsValidIndex(InMeshObject.LODInfo(InLODIdx).InstanceWeightIdx) &&
			InLODModel.VertexInfluences(InMeshObject.LODInfo(InLODIdx).InstanceWeightIdx).Sections.Num() > 0)
		, LODIdx(InLODIdx)
		, InstanceWeightIdx(InMeshObject.LODInfo(InLODIdx).InstanceWeightIdx)
		, SectionIndex(0)
		, MeshObject(InMeshObject)
		, LODSectionElements(InLODSectionElements)
		, VertexInfluences(InLODModel.VertexInfluences)
		, Sections(bUseInstance ? InLODModel.VertexInfluences(InMeshObject.LODInfo(InLODIdx).InstanceWeightIdx).Sections : InLODModel.Sections)
		, Chunks(bUseInstance ? InLODModel.VertexInfluences(InMeshObject.LODInfo(InLODIdx).InstanceWeightIdx).Chunks : InLODModel.Chunks)
#if WITH_EDITORONLY_DATA
		, ChunkIndexPreview(InMeshObject.ChunkIndexPreview)
		, SectionIndexPreview(InMeshObject.SectionIndexPreview)
#endif
	{
		while (NotValidPreviewSection())
		{
			SectionIndex++;
		}
	}
	FORCEINLINE FSkeletalMeshSectionIter& operator++()
	{
		do
		{
		SectionIndex++;
		} while (NotValidPreviewSection());
		return *this;
	}
	FORCEINLINE operator bool() const
	{
		return ((SectionIndex < Sections.Num()) && LODSectionElements.SectionElements.IsValidIndex(GetSectionElementIndex()));
	}
	FORCEINLINE const FSkelMeshChunk& GetChunk() const
	{
		return Chunks(GetSection().ChunkIndex);
	}
	FORCEINLINE const FSkelMeshSection& GetSection() const
	{
		return Sections(SectionIndex);
	}
	FORCEINLINE const FTwoVectors& GetCustomLeftRightVectors() const
	{
		return MeshObject.GetCustomLeftRightVectors(
			bUseInstance && VertexInfluences(InstanceWeightIdx).CustomLeftRightSectionMap.Num() ?
				VertexInfluences(InstanceWeightIdx).CustomLeftRightSectionMap(SectionIndex) :
				SectionIndex
		);
	}
	FORCEINLINE const INT GetSectionElementIndex() const
	{
		return bUseInstance ?
			LODSectionElements.InstanceWeightsSectionElementsMapping(InstanceWeightIdx)(SectionIndex) :
			SectionIndex;
	}
	FORCEINLINE const FSkeletalMeshSceneProxy::FSectionElementInfo& GetSectionElementInfo() const
	{
		INT SectionElementInfoIndex = GetSectionElementIndex();
		return LODSectionElements.SectionElements(SectionElementInfoIndex);
	}
	FORCEINLINE UBOOL NotValidPreviewSection()
	{
#if WITH_EDITORONLY_DATA
		return	(SectionIndex < Sections.Num()) &&
				(((ChunkIndexPreview >= 0) && (ChunkIndexPreview != Sections(SectionIndex).ChunkIndex)) ||
				((SectionIndexPreview >= 0) && (SectionIndexPreview != SectionIndex)));
#else
		return FALSE;
#endif
	}
private:
	const UBOOL bUseInstance;
	const INT LODIdx;
	const INT InstanceWeightIdx;
	INT SectionIndex;
	const FSkeletalMeshObject& MeshObject;
	const FSkeletalMeshSceneProxy::FLODSectionElements& LODSectionElements;
	const TArray<FSkeletalMeshVertexInfluences>& VertexInfluences;
	const TArray<FSkelMeshSection>& Sections;
	const TArray<FSkelMeshChunk>& Chunks;
#if WITH_EDITORONLY_DATA
	const INT ChunkIndexPreview;
	const INT SectionIndexPreview;
#endif
};
#endif

/**
* Draw the scene proxy as a dynamic element
*
* @param	PDI - draw interface to render to
* @param	View - current view
* @param	DPGIndex - current depth priority
* @param	Flags - optional set of flags from EDrawDynamicElementFlags
*/
void FSkeletalMeshSceneProxy::DrawDynamicElements(FPrimitiveDrawInterface* PDI,const FSceneView* View,UINT DPGIndex,DWORD Flags)
{
	if( !MeshObject )
	{
		return;
	}

	const INT LODIndex = MeshObject->GetLOD();
	check(LODIndex < SkeletalMesh->LODModels.Num());
	const FStaticLODModel& LODModel = SkeletalMesh->LODModels(LODIndex);

	// Determine the DPG the primitive should be drawn in for this view.
	if (GetDepthPriorityGroup(View) == DPGIndex)
	{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
		if (!IsCollisionView(View) && LODSections.Num() > 0)
#else
		if(IsCollisionView(View))
		{
			//JTODO: Hook up drawing physics asset under correct circumstances
		}
		else if ( LODSections.Num() > 0 )
#endif
		{
			const FLODSectionElements& LODSection = LODSections(LODIndex);

			check(SkeletalMesh->LODInfo.Num() == SkeletalMesh->LODModels.Num());
			check(LODSection.SectionElements.Num()==LODModel.Sections.Num());

			for (FSkeletalMeshSectionIter Iter(LODIndex,*MeshObject,LODModel,LODSection,SkeletalMesh->LODInfo); Iter; ++Iter)
			{
				const FSkelMeshSection& Section = Iter.GetSection();
				const FSkelMeshChunk& Chunk = Iter.GetChunk();
				const FSectionElementInfo& SectionElementInfo = Iter.GetSectionElementInfo();
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
				DrawDynamicElementsSection(PDI, View, DPGIndex, LODModel, LODIndex, Section, Chunk, SectionElementInfo);
#else
				const FTwoVectors& CustomLeftRightVectors = Iter.GetCustomLeftRightVectors();

				// If hidden skip the draw
				if (MeshObject->IsMaterialHidden(LODIndex,SectionElementInfo.UseMaterialIndex))
				{
					continue;
				}

				DrawDynamicElementsSection(PDI, View, DPGIndex, LODModel, LODIndex, Section, Chunk, SectionElementInfo, CustomLeftRightVectors );
#endif
			}
		}
	}

#if !FINAL_RELEASE && !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// debug drawing
	TArray<FBoneAtom>* BoneSpaceBases = MeshObject->GetSpaceBases();

	if( bDisplayBones )
	{
		if(BoneSpaceBases)
		{
#if WITH_EDITORONLY_DATA
			DebugDrawBones(PDI,View,*BoneSpaceBases, LODModel, BoneColor, MeshObject->ChunkIndexPreview);
#else
			DebugDrawBones(PDI,View,*BoneSpaceBases, LODModel, BoneColor, -1);
#endif
		}
	}
	if( PhysicsAsset )
	{
		DebugDrawPhysicsAsset(PDI,View);
	}

	// Draw per-poly collision data.
	if((View->Family->ShowFlags & SHOW_Collision) && BoneSpaceBases)
	{
		DebugDrawPerPolyCollision(PDI, *BoneSpaceBases);
	}

	if (View->Family->ShowFlags & SHOW_SkeletalMeshes)
	{
		RenderBounds(PDI, DPGIndex, View->Family->ShowFlags, PrimitiveSceneInfo->Bounds, !Owner || Owner->IsSelected());
	}
#endif
}

/**
* Draw only one section of the scene proxy as a dynamic element
*
* @param	PDI - draw interface to render to
* @param	View - current view
* @param	DPGIndex - current depth priority
* @param	Flags - optional set of flags from EDrawDynamicElementFlags
* @param 	ForceLOD - Force this LOD. If -1, use current LOD of mesh.
* @param	InMaterial - which material section to draw
*/
void FSkeletalMeshSceneProxy::DrawDynamicElementsByMaterial(FPrimitiveDrawInterface* PDI,const FSceneView* View,UINT DPGIndex,DWORD Flags, INT ForceLOD, INT InMaterial)
{
	// Check if this has valid DynamicData
	if( !MeshObject || !MeshObject->HaveValidDynamicData())
	{
		return;
	}

	const INT LODIndex = ( ForceLOD<0 )? MeshObject->GetLOD() : ForceLOD;
	check(LODIndex < SkeletalMesh->LODModels.Num());
	const FStaticLODModel& LODModel = SkeletalMesh->LODModels(LODIndex);
	const FLODSectionElements& LODSection = LODSections(LODIndex);

	// Determine the DPG the primitive should be drawn in for this view.
	if (GetDepthPriorityGroup(View) == DPGIndex)
	{
		if(IsCollisionView(View))
		{
			//JTODO: Hook up drawing physics asset under correct circumstances
		}
		else
		{
			check(SkeletalMesh->LODInfo.Num() == SkeletalMesh->LODModels.Num());
			check(LODSection.SectionElements.Num()==LODModel.Sections.Num());

			for (FSkeletalMeshSectionIter Iter(LODIndex,*MeshObject,LODModel,LODSection,SkeletalMesh->LODInfo); Iter; ++Iter)
			{
				const FSkelMeshSection& Section = Iter.GetSection();
				const FSkelMeshChunk& Chunk = Iter.GetChunk();
				const FSectionElementInfo& SectionElementInfo = Iter.GetSectionElementInfo();
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
				const FTwoVectors& CustomLeftRightVectors = Iter.GetCustomLeftRightVectors();
#endif

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
				if (GetSkeletalSectionMaterialIndex(*SkeletalMesh, LODIndex, Section) != InMaterial)
#else
				if (SectionElementInfo.UseMaterialIndex != InMaterial)
#endif
				{
					continue;
				}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
				DrawDynamicElementsSection(PDI, View, DPGIndex, LODModel, LODIndex, Section, Chunk, SectionElementInfo );
#else
				DrawDynamicElementsSection(PDI, View, DPGIndex, LODModel, LODIndex, Section, Chunk, SectionElementInfo, CustomLeftRightVectors );
#endif
			}
		}
	}
}
void FSkeletalMeshSceneProxy::DrawDynamicElementsSection(FPrimitiveDrawInterface* PDI,const FSceneView* View,UINT DPGIndex,
														const FStaticLODModel& LODModel, const INT LODIndex, const FSkelMeshSection& Section,
														#if defined(UE3_RETAIL_NATIVE_LOOKUP)
const FSkelMeshChunk& Chunk, const FSectionElementInfo& SectionElementInfo)
#else
const FSkelMeshChunk& Chunk, const FSectionElementInfo& SectionElementInfo, const FTwoVectors& CustomLeftRightVectors )
#endif
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	const UBOOL bIsSelected = bSelected;
	const FLinearColor WireframeLinearColor = FLinearColor::White;
#else
#if CONSOLE
	const UBOOL bIsSelected = FALSE;
#else // #if CONSOLE
	UBOOL bIsSelected = bSelected;

	// if the mesh isn't selected but the mesh section is selected in the AnimSetViewer, find the mesh component and make sure that it can be highlighted (ie. are we rendering for the AnimSetViewer or not?)
	if( !bIsSelected && Section.bSelected )
	{
		USkeletalMeshComponent* SkelMeshComp = (USkeletalMeshComponent*)PrimitiveSceneInfo->Component;
		if( SkelMeshComp )
		{
			if( SkelMeshComp->bCanHighlightSelectedSections )
			{
				bIsSelected = TRUE;
			}
		}
	}
#endif // #if CONSOLE

	FLinearColor WireframeLinearColor(WireframeOverlayColor);

	// If hidden skip the draw
	if (MeshObject->IsMaterialHidden(LODIndex,SectionElementInfo.UseMaterialIndex))
	{
		return;
	}

#endif

	FMeshBatch Mesh;
	FMeshBatchElement& BatchElement = Mesh.Elements(0);
	Mesh.DynamicVertexData = NULL;
	Mesh.UseDynamicData = FALSE;
	Mesh.LCI = NULL;
	Mesh.bWireframe |= bForceWireframe;
	Mesh.Type = PT_TriangleList;
	Mesh.DepthPriorityGroup = (ESceneDepthPriorityGroup)DPGIndex;
	Mesh.bUsePreVertexShaderCulling = FALSE;
	Mesh.PlatformMeshData = NULL;
	Mesh.VertexFactory = MeshObject->GetVertexFactory(LODIndex,Section.ChunkIndex);
	BatchElement.FirstIndex = Section.BaseIndex;

	const FIndexBuffer* DynamicIndexBuffer = MeshObject->GetDynamicIndexBuffer(LODIndex);
	//Tearing is only enabled when we are not welding the mesh.
	if(SkeletalMesh->bEnableClothTearing && (DynamicIndexBuffer != NULL) && (SkeletalMesh->ClothWeldingMap.Num() == 0))
	{
		BatchElement.IndexBuffer = DynamicIndexBuffer;
		BatchElement.MaxVertexIndex = LODModel.NumVertices + SkeletalMesh->ClothTearReserve - 1;
	}
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	else if(SkeletalMesh->bEnableValidBounds && (DynamicIndexBuffer != NULL) && (SkeletalMesh->ClothWeldingMap.Num() == 0))
	{
		BatchElement.IndexBuffer = DynamicIndexBuffer;
		BatchElement.MaxVertexIndex = LODModel.NumVertices - 1;
	}
#endif
	else
	{
		BatchElement.IndexBuffer = LODModel.MultiSizeIndexContainer.GetIndexBuffer();
		BatchElement.MaxVertexIndex = LODModel.NumVertices - 1;

#if WITH_D3D11_TESSELLATION && !defined(UE3_RETAIL_NATIVE_LOOKUP)
		const UBOOL bRequiresAdjacencyInformation = FTessellationMaterialPolicy::RequiresAdjacencyInformation( SectionElementInfo.Material, Mesh.VertexFactory->GetType() );
		if ( bRequiresAdjacencyInformation )
		{
			check( LODModel.AdjacencyMultiSizeIndexContainer.IsIndexBufferValid() );
			BatchElement.IndexBuffer = LODModel.AdjacencyMultiSizeIndexContainer.GetIndexBuffer();
			Mesh.Type = PT_12_ControlPointPatchList;
			BatchElement.FirstIndex *= 4;
		}
#endif // #if WITH_D3D11_TESSELLATION && !defined(UE3_RETAIL_NATIVE_LOOKUP)
	}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	Mesh.MaterialRenderProxy = SectionElementInfo.Material->GetRenderProxy(bIsSelected);
#else
	Mesh.MaterialRenderProxy = SectionElementInfo.Material->GetRenderProxy(bIsSelected, bHovered);
#endif

#if WITH_APEX
	FIApexClothing *Clothing = MeshObject->ApexClothing;
	if ( Clothing && GApexRender && SectionElementInfo.ClothingAssetIndex != -1 && !PDI->IsRenderingVelocities())
	{
		bool bWireframe = (View && View->Family && (View->Family->ShowFlags & SHOW_Wireframe)) ? true : false;
		physx::apex::NxUserRenderer *Renderer = GApexRender->CreateDynamicRenderer( PDI,bIsSelected,bCastShadow,bWireframe,View,DPGIndex);
		if (Renderer)
		{
			physx::PxF32 eyePos[3];
			eyePos[0] = View->ViewOrigin.X*U2PScale;
			eyePos[1] = View->ViewOrigin.Y*U2PScale;
			eyePos[2] = View->ViewOrigin.Z*U2PScale;
			UBOOL bIsClothingRendered = Clothing->IsReadyToRender(*Renderer,eyePos, SectionElementInfo.ClothingAssetIndex);
			GApexRender->ReleaseDynamicRenderer(Renderer);
			// if clothing is rendered through Apex, don't continue rendering the non-simulated mesh
			if(bIsClothingRendered)
			{
				return;
			}
		}
	}
#endif

	GetWorldMatrices( View, BatchElement.LocalToWorld, BatchElement.WorldToLocal );

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	BatchElement.NumPrimitives = Section.NumTriangles;
#else
	// Select which indices to use if TRISORT_CustomLeftRight
	if( Section.TriangleSorting == TRISORT_CustomLeftRight )
	{
		switch( MeshObject->CustomSortAlternateIndexMode )
		{
		case CSAIM_Left:
			// Left view - use second set of indices.
			BatchElement.FirstIndex += Section.NumTriangles * 3;
			break;
		case  CSAIM_Right:
			// Right view - use first set of indices.
			break;
		default:
			// Calculate the viewing direction
			FVector SortWorldOrigin = BatchElement.LocalToWorld.TransformFVector(CustomLeftRightVectors.v1);
			FVector SortWorldDirection = BatchElement.LocalToWorld.TransformNormal(CustomLeftRightVectors.v2);

			if( (SortWorldDirection | (SortWorldOrigin - View->ViewOrigin)) < 0.f )
			{
				BatchElement.FirstIndex += Section.NumTriangles * 3;
			}
			break;
		}
	}

	BatchElement.NumPrimitives = Section.NumTriangles;
	if( GIsEditor && MeshObject->ProgressiveDrawingFraction != 1.f )
	{
		if( Mesh.MaterialRenderProxy->GetMaterial()->GetBlendMode() == BLEND_Translucent )
		{
			BatchElement.NumPrimitives = appRound(((FLOAT)Section.NumTriangles)*Clamp<FLOAT>(MeshObject->ProgressiveDrawingFraction,0.f,1.f));
			if( BatchElement.NumPrimitives == 0 )
			{
				return;
			}
		}
	}
#endif
	BatchElement.MinVertexIndex = Chunk.BaseVertexIndex;
	Mesh.ReverseCulling = (LocalToWorldDeterminant < 0.0f);
	Mesh.CastShadow = SectionElementInfo.bEnableShadowCasting;

	// if not using dynamic index buffer nor tesselation, check that we're still within bounds
	const INT kIndicesPerPrimitive = 3;
#if WITH_D3D11_TESSELLATION && !defined(UE3_RETAIL_NATIVE_LOOKUP)
	check(DynamicIndexBuffer != NULL ||
		PT_12_ControlPointPatchList == Mesh.Type ||
		BatchElement.FirstIndex + kIndicesPerPrimitive * BatchElement.NumPrimitives <= static_cast< DWORD >( LODModel.MultiSizeIndexContainer.GetIndexBuffer()->Num() ));
#else
	check(DynamicIndexBuffer != NULL ||
		BatchElement.FirstIndex + kIndicesPerPrimitive * BatchElement.NumPrimitives <= static_cast< DWORD >( LODModel.MultiSizeIndexContainer.GetIndexBuffer()->Num() ));
#endif // WITH_D3D11_TESSELLATION

	const INT NumPasses = DrawRichMesh(
		PDI,
		Mesh,
		WireframeLinearColor,
		LevelColor,
		PropertyColor,
		PrimitiveSceneInfo,
		bIsSelected
		);

	const INT NumVertices = Chunk.NumRigidVertices + Chunk.NumSoftVertices;
	INC_DWORD_STAT_BY(STAT_GPUSkinVertices,(DWORD)(bIsCPUSkinned ? 0 : NumVertices * NumPasses));
	INC_DWORD_STAT_BY(STAT_SkelMeshTriangles,Mesh.GetNumPrimitives() * NumPasses);
	INC_DWORD_STAT(STAT_SkelMeshDrawCalls);
}

IMPLEMENT_COMPARE_CONSTPOINTER( FDecalInteraction, UnSkeletalMeshRender,
{
	return (A->DecalState.SortOrder <= B->DecalState.SortOrder) ? -1 : 1;
} );

/**
* Draws the primitive's dynamic decal elements.  This is called from the rendering thread for each frame of each view.
* The dynamic elements will only be rendered if GetViewRelevance declares dynamic relevance.
* Called in the rendering thread.
*
* @param	PDI						The interface which receives the primitive elements.
* @param	View					The view which is being rendered.
* @param	InDepthPriorityGroup	The DPG which is being rendered.
* @param	bDynamicLightingPass	TRUE if drawing dynamic lights, FALSE if drawing static lights.
* @param	bDrawOpaqueDecals		TRUE if we want to draw opaque decals
* @param	bDrawTransparentDecals	TRUE if we want to draw transparent decals
* @param	bTranslucentReceiverPass	TRUE during the decal pass for translucent receivers, FALSE for opaque receivers.
*/
#if UE3_RETAIL_TD
void FSkeletalMeshSceneProxy::DrawDecalElements(
	FPrimitiveDrawInterface* BasePassPDI, FPrimitiveDrawInterface* TranslucencyPDI,
	const FSceneView* View, UINT InDepthPriorityGroup, UBOOL bTranslucentReceiverPass)
#else
void FSkeletalMeshSceneProxy::DrawDynamicDecalElements(
									  FPrimitiveDrawInterface* PDI,
									  const FSceneView* View,
									  UINT InDepthPriorityGroup,
									  UBOOL bDynamicLightingPass,
									  UBOOL bDrawOpaqueDecals,
									  UBOOL bDrawTransparentDecals,
									  UBOOL bTranslucentReceiverPass
									  )
#endif
{
	SCOPE_CYCLE_COUNTER(STAT_DecalRenderDynamicSkelTime);

#if UE3_RETAIL_TD
	if (!MeshObject || MaterialViewRelevance.bTranslucency != bTranslucentReceiverPass)
	{
		return;
	}
#else
	// lit decals on static meshes not support for now
	if( !MeshObject || bDynamicLightingPass )
	{
		return;
	}

#if !FINAL_RELEASE
	const UBOOL bRichView = IsRichView(View);
#else
	const UBOOL bRichView = FALSE;
#endif
	// only render decals that haven't been added to a static batch
	INT StartDecalType = !bRichView ? DYNAMIC_DECALS : STATIC_DECALS;
#endif

	checkSlow( View->Family->ShowFlags & SHOW_Decals );

	const INT LODIndex = MeshObject->GetLOD();
	check(LODIndex < SkeletalMesh->LODModels.Num());
	const FStaticLODModel& LODModel = SkeletalMesh->LODModels(LODIndex);
	const FLODSectionElements& LODSection = LODSections(LODIndex);

	// Determine the DPG the primitive should be drawn in for this view.

#if UE3_RETAIL_TD
	if (GetViewRelevance(View).GetDPG(InDepthPriorityGroup))
#else
	if( GetDepthPriorityGroup(View) == InDepthPriorityGroup )
#endif
	{
		// Compute the set of decals in this DPG.
		FMemMark MemStackMark(GRenderingThreadMemStack);
		TArray<FDecalInteraction*,TMemStackAllocator<GRenderingThreadMemStack> > DPGDecals;
#if UE3_RETAIL_TD
		for (INT DecalIndex = 0; DecalIndex < Decals.Num(); ++DecalIndex)
		{
			FDecalInteraction* Interaction = Decals(DecalIndex);
			if (InDepthPriorityGroup == Interaction->DecalState.DepthPriorityGroup &&
				Interaction->DecalState.DecalMaterial->GetMaterialResource()->GetLightingModel() == MLM_Unlit)
			{
				DPGDecals.AddItem(Interaction);
			}
		}
#else
		for (INT DecalType = StartDecalType; DecalType < NUM_DECAL_TYPES; ++DecalType)
		{
			for ( INT DecalIndex = 0 ; DecalIndex < Decals[DecalType].Num() ; ++DecalIndex )
			{
				FDecalInteraction* Interaction = Decals[DecalType](DecalIndex);
				if( // only render decals that haven't been added to a static batch
					(!Interaction->DecalStaticMesh || bRichView) &&
					// match current DPG
					InDepthPriorityGroup == Interaction->DecalState.DepthPriorityGroup &&
					// only render transparent or opaque decals as they are requested
					((Interaction->DecalState.MaterialViewRelevance.bTranslucency && bDrawTransparentDecals) || (Interaction->DecalState.MaterialViewRelevance.bOpaque && bDrawOpaqueDecals)) &&
					// only render lit decals during dynamic lighting pass
					((Interaction->DecalState.MaterialViewRelevance.bLit && bDynamicLightingPass) || !bDynamicLightingPass) )
				{
					DPGDecals.AddItem( Interaction );
				}
			}
		}
#endif

		if ( DPGDecals.Num() > 0 )
		{
#if !UE3_RETAIL_TD
			if (bTranslucentReceiverPass)
#endif
			{
				Sort<USE_COMPARE_CONSTPOINTER(FDecalInteraction,UnSkeletalMeshRender)>(DPGDecals.GetTypedData(), DPGDecals.Num());
			}

			check(SkeletalMesh->LODInfo.Num() == SkeletalMesh->LODModels.Num());
			check(LODSection.SectionElements.Num()==LODModel.Sections.Num());

			for ( INT DecalIndex = 0 ; DecalIndex < DPGDecals.Num() ; ++DecalIndex )
			{
				const FDecalInteraction* Decal	= DPGDecals(DecalIndex);
#if UE3_RETAIL_TD
				const FDecalState& DecalState = Decal->DecalState;
				FPrimitiveDrawInterface* PDI = TranslucencyPDI;
				if (!DecalState.MaterialViewRelevance.bTranslucency)
				{
					RHISetBlendState(TStaticBlendState<>::GetRHI());
					PDI = BasePassPDI;
				}
#else
				FDecalState DecalState = Decal->DecalState;
#endif

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
				FMatrix DecalMatrix;
				FVector DecalLocation;
				FVector2D DecalOffset;
				MeshObject->TransformDecalState(DecalState, DecalMatrix, DecalLocation, DecalOffset);
#else
				FMatrix DecalMatrix;
				FBoneAtom DecalRefToLocalMatrix;
				FVector DecalLocation;
				FVector2D DecalOffset;
				MeshObject->TransformDecalState( DecalState, DecalMatrix, DecalLocation, DecalOffset, DecalRefToLocalMatrix );

				DecalState.TransformFrustumVerts( DecalRefToLocalMatrix );
				DecalState.bUseSoftwareClip = FALSE;
#endif

				for (FSkeletalMeshSectionIter Iter(LODIndex,*MeshObject,LODModel,LODSection,SkeletalMesh->LODInfo); Iter; ++Iter)
				{
					const FSkelMeshSection& Section = Iter.GetSection();
					const FSkelMeshChunk& Chunk = Iter.GetChunk();
					FMeshBatch Mesh;
					FMeshBatchElement& BatchElement = Mesh.Elements(0);
					Mesh.bWireframe |= bForceWireframe;
					BatchElement.IndexBuffer = LODModel.MultiSizeIndexContainer.GetIndexBuffer();

					FDecalVertexFactoryBase* DecalVertexFactory = MeshObject->GetDecalVertexFactory(LODIndex,Section.ChunkIndex,Decal);
					DecalVertexFactory->SetDecalMatrix( DecalMatrix );
					DecalVertexFactory->SetDecalLocation( DecalLocation );
					DecalVertexFactory->SetDecalOffset( DecalOffset );
					Mesh.VertexFactory = DecalVertexFactory->CastToFVertexFactory();

					Mesh.DynamicVertexData = NULL;
					Mesh.MaterialRenderProxy = DecalState.DecalMaterial->GetRenderProxy(FALSE);
					Mesh.LCI = NULL;
					GetWorldMatrices( View, BatchElement.LocalToWorld, BatchElement.WorldToLocal );
					BatchElement.FirstIndex = Section.BaseIndex;
					BatchElement.NumPrimitives = Section.NumTriangles;
					BatchElement.MinVertexIndex = Chunk.BaseVertexIndex;
					BatchElement.MaxVertexIndex = LODModel.NumVertices - 1;
					Mesh.UseDynamicData = FALSE;
					Mesh.ReverseCulling = (LocalToWorldDeterminant < 0.0f);
					Mesh.CastShadow = FALSE;
					Mesh.DepthBias = DecalState.DepthBias;
					Mesh.SlopeScaleDepthBias = DecalState.SlopeScaleDepthBias;
					Mesh.Type = PT_TriangleList;
					Mesh.DepthPriorityGroup = (ESceneDepthPriorityGroup)InDepthPriorityGroup;
					Mesh.bIsDecal = TRUE;
					Mesh.DecalState = &DecalState;
					Mesh.bUsePreVertexShaderCulling = FALSE;
					Mesh.PlatformMeshData = NULL;

					static const FLinearColor WireColor(0.5f,1.0f,0.5f);
					const INT NumPasses = DrawRichMesh(
						PDI,
						Mesh,
						WireColor,
						LevelColor,
						PropertyColor,
						PrimitiveSceneInfo,
						FALSE
						);

					INC_DWORD_STAT_BY(STAT_DecalTriangles,Mesh.GetNumPrimitives()*NumPasses);
					INC_DWORD_STAT(STAT_DecalDrawCalls);
				}
			}
		}
	}
}

/**
 * Returns the world transform to use for drawing.
 * @param View - Current view
 * @param OutLocalToWorld - Will contain the local-to-world transform when the function returns.
 * @param OutWorldToLocal - Will contain the world-to-local transform when the function returns.
 */
void FSkeletalMeshSceneProxy::GetWorldMatrices( const FSceneView* View, FMatrix& OutLocalToWorld, FMatrix& OutWorldToLocal )
{
	OutLocalToWorld = LocalToWorld;
	OutWorldToLocal = LocalToWorld.Inverse();
}

/**
 * Relevance is always dynamic for skel meshes unless they are disabled
 */
FPrimitiveViewRelevance FSkeletalMeshSceneProxy::GetViewRelevance(const FSceneView* View)
{
	UBOOL bRenderSkeletalMeshes = (View->Family->ShowFlags & SHOW_SkeletalMeshes) != 0;
#if !UE3_RETAIL_TD
	if(!TEST_PROFILEEXSTATE(0x200, View->Family->CurrentRealTime))
	{
		bRenderSkeletalMeshes = FALSE;
	}
#endif

	FPrimitiveViewRelevance Result;
	if (bRenderSkeletalMeshes)
	{
		if(IsShown(View))
		{
			Result.bNeedsPreRenderView = TRUE;
			Result.bDynamicRelevance = TRUE;
			Result.SetDPG(GetDepthPriorityGroup(View),TRUE);

			// only add to foreground DPG for debug rendering
			if( bDisplayBones ||
				View->Family->ShowFlags & (SHOW_Bounds|SHOW_Collision) )
			{
#if UE3_RETAIL_TD
				Result.SetDPG(SDPG_UnrealEdForeground, TRUE);
#else
				Result.SetDPG(SDPG_Foreground, TRUE);
#endif
			}
#if UE3_RETAIL_TD
			Result.bDecalRelevance = HasRelevantDecals(View);
#else
			Result.bDecalStaticRelevance = HasRelevantStaticDecals(View);
			Result.bDecalDynamicRelevance = HasRelevantDynamicDecals(View);
#endif
		}
		if (IsShadowCast(View))
		{
			Result.bShadowRelevance = TRUE;
		}
		MaterialViewRelevance.SetPrimitiveViewRelevance(Result);
	}
	return Result;
}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
void FSkeletalMeshSceneProxy::DrawShadowVolume(FShadowVolumeDrawInterface& DrawInterface, const FSceneView& View,
	const FLightSceneInfo& Light, UINT DPGIndex)
{
	if (!MeshObject || !GetViewRelevance(&View).GetDPG(DPGIndex))
	{
		return;
	}

	const INT LODIndex = MeshObject->GetLOD();
	const FStaticLODModel& Model = SkeletalMesh->LODModels(LODIndex);
	if (!Model.ShadowIndices.Num() || !Model.Edges.Num())
	{
		return;
	}

	MeshObject->CacheVertices(LODIndex, TRUE, TRUE);
	FMatrix LocalToWorld, WorldToLocal;
	GetWorldMatrices(&View, LocalToWorld, WorldToLocal);
	const FVector4 LocalLightPosition = WorldToLocal.TransformFVector4(Light.GetPosition());
	TArray<FLOAT> PlaneDots;
	PlaneDots.Add(Model.ShadowIndices.Num() / 3);
	MeshObject->GetShadowPlaneDots(PlaneDots.GetTypedData(), LocalLightPosition, LODIndex);

	TArray<WORD> Indices;
	BuildShadowVolumeIndices(Indices, Model.ShadowIndices.GetTypedData(), Model.ShadowIndices.Num(),
		Model.Edges, Model.NumVertices, PlaneDots.GetTypedData());
	if (Indices.Num())
	{
		const FSkeletalMeshShadowVertexBuffer& Vertices = MeshObject->GetShadowVertexBuffer(LODIndex);
		DrawInterface.DrawVolume(Vertices, Indices, LocalToWorld, Model.NumVertices * 2, Vertices.BaseExtrusion);
	}
}
#endif

/** Util for getting LOD index currently used by this SceneProxy. */
INT FSkeletalMeshSceneProxy::GetCurrentLODIndex()
{
	if(MeshObject)
	{
		return MeshObject->GetLOD();
	}
	else
	{
		return 0;
	}
}

/**
 * Render bones for debug display
 */
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
void DrawSkeletalMeshDebugBones(FPrimitiveDrawInterface* PDI, const FMatrix& LocalToWorld,
	const USkeletalMesh& SkeletalMesh, const TArray<FMatrix>& SpaceBases, const FStaticLODModel& LODModel)
{
	TArray<FMatrix> WorldBases;
	WorldBases.Add(SpaceBases.Num());
	const FLOAT AxisLength = 3.75f;
	const FColor AxisColors[] = { FColor(255, 80, 80), FColor(80, 255, 80), FColor(80, 80, 255) };
	for (INT RequiredIndex = 0; RequiredIndex < LODModel.RequiredBones.Num(); ++RequiredIndex)
	{
		const INT BoneIndex = LODModel.RequiredBones(RequiredIndex);
		const FMeshBone& Bone = SkeletalMesh.RefSkeleton(BoneIndex);
		FMatrix& BoneToWorld = WorldBases(BoneIndex);
		BoneToWorld = SpaceBases(BoneIndex) * LocalToWorld;
		if (Bone.BoneColor.A == 0)
		{
			continue;
		}

		const FVector Origin = BoneToWorld.GetOrigin();
		const FVector ParentOrigin = BoneIndex == 0 ? LocalToWorld.GetOrigin() : WorldBases(Bone.ParentIndex).GetOrigin();
		const FColor LinkColor = BoneIndex == 0 ? FColor(255, 0, 255) : Bone.BoneColor;
		PDI->DrawLine(Origin, ParentOrigin, LinkColor, SDPG_Foreground);
		for (INT Axis = 0; Axis < ARRAY_COUNT(AxisColors); ++Axis)
		{
			FVector Direction = BoneToWorld.GetAxis(Axis);
			Direction.Normalize();
			PDI->DrawLine(Origin, Origin + Direction * AxisLength, AxisColors[Axis], SDPG_Foreground);
		}
	}
}
#else
void FSkeletalMeshSceneProxy::DebugDrawBones(FPrimitiveDrawInterface* PDI,const FSceneView* View, const TArray<FBoneAtom>& InSpaceBases, const class FStaticLODModel& LODModel, const FColor& LineColor, INT ChunkIndexPreview)
{
	FMatrix LocalToWorld, WorldToLocal;
	GetWorldMatrices( View, LocalToWorld, WorldToLocal );

	TArray<FMatrix> WorldBases;
	WorldBases.Add( InSpaceBases.Num() );

	// If we are using a weight swap, only draw the bones relevant to the swap
	TArray<BYTE> RequiredBones;
	FSkeletalMeshObject::FSkelMeshObjectLODInfo& MeshLODInfo = MeshObject->LODInfo(GetCurrentLODIndex());
	if (MeshLODInfo.InstanceWeightUsage == IWU_FullSwap && MeshLODInfo.bUseInstancedVertexInfluences && LODModel.VertexInfluences.Num() > 0)
	{
		RequiredBones = LODModel.VertexInfluences(0).RequiredBones;
	}
	else
	{
		RequiredBones = LODModel.RequiredBones;
	}


	for(INT i=0; i<RequiredBones.Num(); i++)
	{
		INT BoneIndex = RequiredBones(i);
		check(BoneIndex < InSpaceBases.Num());

		// transform bone mats to world space
		WorldBases(BoneIndex) = InSpaceBases(BoneIndex).ToMatrix() * LocalToWorld;

#if WITH_EDITORONLY_DATA
		// If previewing a specific chunk, only show the bones that belong to it
		if ((ChunkIndexPreview >= 0) && !LODModel.Chunks(ChunkIndexPreview).BoneMap.ContainsItem(BoneIndex))
		{
			continue;
		}
#endif

		const FColor& BoneColor = LineColor;
		if( BoneColor.A != 0 )
		{
			if( BoneIndex == 0 )
			{
				PDI->DrawLine(WorldBases(BoneIndex).GetOrigin(), LocalToWorld.GetOrigin(), FColor(255, 0, 255), SDPG_Foreground);
			}
			else
			{
				INT ParentIdx = SkeletalMesh->RefSkeleton(BoneIndex).ParentIndex;
				PDI->DrawLine(WorldBases(BoneIndex).GetOrigin(), WorldBases(ParentIdx).GetOrigin(), BoneColor, SDPG_Foreground);
			}
			// Display colored coordinate system axes for each joint.
			// Red = X
			FVector XAxis =  WorldBases(BoneIndex).TransformNormal( FVector(1.0f,0.0f,0.0f));
			XAxis.Normalize();
			PDI->DrawLine(  WorldBases(BoneIndex).GetOrigin(),  WorldBases(BoneIndex).GetOrigin() + XAxis * 3.75f, FColor( 255, 80, 80), SDPG_Foreground );
			// Green = Y
			FVector YAxis =  WorldBases(BoneIndex).TransformNormal( FVector(0.0f,1.0f,0.0f));
			YAxis.Normalize();
			PDI->DrawLine(  WorldBases(BoneIndex).GetOrigin(),  WorldBases(BoneIndex).GetOrigin() + YAxis * 3.75f, FColor( 80, 255, 80), SDPG_Foreground );
			// Blue = Z
			FVector ZAxis =  WorldBases(BoneIndex).TransformNormal( FVector(0.0f,0.0f,1.0f));
			ZAxis.Normalize();
			PDI->DrawLine(  WorldBases(BoneIndex).GetOrigin(),  WorldBases(BoneIndex).GetOrigin() + ZAxis * 3.75f, FColor( 80, 80, 255), SDPG_Foreground );
		}
	}
}
#endif

/**
 * Render physics asset for debug display
 */
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void FSkeletalMeshSceneProxy::DebugDrawPhysicsAsset(FPrimitiveDrawInterface* PDI,const FSceneView* View)
{
	FMatrix LocalToWorld, WorldToLocal;
	GetWorldMatrices( View, LocalToWorld, WorldToLocal );

	FMatrix ScalingMatrix = LocalToWorld;
	FVector TotalScale = ScalingMatrix.ExtractScaling();

	// Only valid if scaling if uniform.
	if( TotalScale.IsUniform() )
	{
		TArray<FBoneAtom>* BoneSpaceBases = MeshObject->GetSpaceBases();
		if(BoneSpaceBases)
		{
			const EShowFlags ShowFlags = View->Family->ShowFlags;
			check(PhysicsAsset);
			if( (ShowFlags & SHOW_Collision) && bShouldCollide )
			{
				PhysicsAsset->DrawCollision(PDI, SkeletalMesh, *BoneSpaceBases, LocalToWorld, TotalScale.X);
			}
			if( ShowFlags & SHOW_Constraints )
			{
				PhysicsAsset->DrawConstraints(PDI, SkeletalMesh, *BoneSpaceBases, LocalToWorld, TotalScale.X);
			}
		}
	}
}
#endif

/** Render any per-poly collision data for tri's rigidly weighted to bones. */
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void FSkeletalMeshSceneProxy::DebugDrawPerPolyCollision(FPrimitiveDrawInterface* PDI, const TArray<FBoneAtom>& InSpaceBases)
{
	check(SkeletalMesh->PerPolyCollisionBones.Num() == SkeletalMesh->PerPolyBoneKDOPs.Num());
	// Iterate over each bone with per-poly collision data
	for(INT BoneIdx=0; BoneIdx<SkeletalMesh->PerPolyBoneKDOPs.Num(); BoneIdx++)
	{
		// Pick a different colour for each bone.
		FColor BoneColor = DebugUtilColor[BoneIdx%NUM_DEBUG_UTIL_COLORS];
		const FPerPolyBoneCollisionData& Data = SkeletalMesh->PerPolyBoneKDOPs(BoneIdx);
		INT BoneIndex = SkeletalMesh->MatchRefBone(SkeletalMesh->PerPolyCollisionBones(BoneIdx));
		if(BoneIndex != INDEX_NONE)
		{
			// Calculate transform from bone-space to world-space
			FMatrix BoneToWorld = InSpaceBases(BoneIndex).ToMatrix() * LocalToWorld;
			// Iterate over each triangle
			for(INT TriIndex=0; TriIndex<Data.KDOPTree.Triangles.Num(); TriIndex++)
			{
				const FkDOPCollisionTriangle<WORD>& Tri = Data.KDOPTree.Triangles(TriIndex);

				// TRansform verts into world space
				FVector WorldVert1 = BoneToWorld.TransformFVector( Data.CollisionVerts(Tri.v1) );
				FVector WorldVert2 = BoneToWorld.TransformFVector( Data.CollisionVerts(Tri.v2) );
				FVector WorldVert3 = BoneToWorld.TransformFVector( Data.CollisionVerts(Tri.v3) );

				// Draw wire triangle
				PDI->DrawLine( WorldVert1, WorldVert2, BoneColor, SDPG_World);
				PDI->DrawLine( WorldVert2, WorldVert3, BoneColor, SDPG_World);
				PDI->DrawLine( WorldVert3, WorldVert1, BoneColor, SDPG_World);
			}
		}
	}
}
#endif

/**
 * Render soft body tetrahedra for debug display
 */
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void FSkeletalMeshSceneProxy::DebugDrawSoftBodyTetras(FPrimitiveDrawInterface* PDI, const FSceneView* View)
{
	const TArray<INT>& IndexData = SkeletalMesh->SoftBodyTetraIndices;
	const TArray<FVector>* PosDataPtr = MeshObject->GetSoftBodyTetraPosData();

	if(PosDataPtr && PosDataPtr->Num() > 0)
	{
		const TArray<FVector>& PosData = *PosDataPtr;

		for(INT i=0; i<IndexData.Num(); i+=4)
		{
			INT Idx0 = IndexData(i + 0);
			FVector pt0 = PosData(Idx0) * P2UScale;

			INT Idx1 = IndexData(i + 1);
			FVector pt1 = PosData(Idx1) * P2UScale;

			INT Idx2 = IndexData(i + 2);
			FVector pt2 = PosData(Idx2) * P2UScale;

			INT Idx3 = IndexData(i + 3);
			FVector pt3 = PosData(Idx3) * P2UScale;

			PDI->DrawLine(pt2, pt1, FColor(0, 255, 0), SDPG_Foreground);
			PDI->DrawLine(pt1, pt0, FColor(0, 255, 0), SDPG_Foreground);
			PDI->DrawLine(pt1, pt3, FColor(0, 255, 0), SDPG_Foreground);
			PDI->DrawLine(pt2, pt3, FColor(0, 255, 0), SDPG_Foreground);
			PDI->DrawLine(pt2, pt0, FColor(0, 255, 0), SDPG_Foreground);
			PDI->DrawLine(pt0, pt3, FColor(0, 255, 0), SDPG_Foreground);
		}
	}
}
#endif

/**
* Updates morph material usage for materials referenced by each LOD entry
*
* @param bNeedsMorphUsage - TRUE if the materials used by this skeletal mesh need morph target usage
*/
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void FSkeletalMeshSceneProxy::UpdateMorphMaterialUsage(UBOOL bNeedsMorphUsage)
{
	if( bNeedsMorphUsage != bMaterialsNeedMorphUsage )
	{
		// keep track of current morph material usage for the proxy
		bMaterialsNeedMorphUsage = bNeedsMorphUsage;

		// create new LOD sections entries based on updated material usage
		TArray<FLODSectionElements> NewLODSections;
		NewLODSections = LODSections;
		for( INT LodIdx=0; LodIdx < NewLODSections.Num(); LodIdx++ )
		{
			FLODSectionElements& LODSection = NewLODSections(LodIdx);
			for( INT SectIdx=0; SectIdx < LODSection.SectionElements.Num(); SectIdx++ )
			{
				FSectionElementInfo& SectionElement = LODSection.SectionElements(SectIdx);
				if( SectionElement.Material )
				{
					const UBOOL bCheckMorphUsage = !bMaterialsNeedMorphUsage || (bMaterialsNeedMorphUsage && SectionElement.Material->CheckMaterialUsage(MATUSAGE_MorphTargets));
					const UBOOL bCheckSkelUsage = SectionElement.Material->CheckMaterialUsage(MATUSAGE_SkeletalMesh);
					// make sure morph material usage and default skeletal usage are both valid
					if( !bCheckMorphUsage || !bCheckSkelUsage  )
					{
						// fallback to default material if needed
						SectionElement.Material = GEngine->DefaultMaterial;
					}
				}
			}
		}

		// update the new LODSections on the render thread proxy
		ENQUEUE_UNIQUE_RENDER_COMMAND_TWOPARAMETER(
			UpdateSkelProxyLODSectionElementsCmd,
			TArray<FLODSectionElements>,NewLODSections,NewLODSections,
			FSkeletalMeshSceneProxy*,SkelMeshSceneProxy,this,
		{
			SkelMeshSceneProxy->LODSections = NewLODSections;
		});
	}
}
#endif

/**
* Checks/updates material usage on proxy based on current morph target usage
*/
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void USkeletalMeshComponent::UpdateMorphMaterialUsageOnProxy()
{
	// update morph material usage
	if( SceneInfo &&
		SceneInfo->Proxy )
	{
		const UBOOL bHasMorphs = ActiveMorphs.Num() > 0;
		((FSkeletalMeshSceneProxy*)SceneInfo->Proxy)->UpdateMorphMaterialUsage(bHasMorphs);
	}
}
#endif

/** Create the scene proxy needed for rendering a skeletal mesh */
FPrimitiveSceneProxy* USkeletalMeshComponent::CreateSceneProxy()
{
	FSkeletalMeshSceneProxy* Result = NULL;

	// only create a scene proxy for rendering if
	// properly initialized
	if( SkeletalMesh &&
		SkeletalMesh->LODModels.IsValidIndex(PredictedLODLevel) &&
		!bHideSkin &&
		MeshObject )
	{
		Result = ::new FSkeletalMeshSceneProxy(this);
	}

	return Result;
}

