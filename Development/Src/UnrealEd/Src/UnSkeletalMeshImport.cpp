/*=============================================================================
	UnSkeletalMeshImport.cpp: Shared skeletal mesh build from typed source data.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "Engine.h"
#include "UnSkeletalMesh.h"
#include "EngineAnimClasses.h"
#include "../Inc/SkelImport.h"
#include "UnSkeletalMeshImport.h"

IMPLEMENT_COMPARE_CONSTREF( VRawBoneInfluence, UnMeshEd,
{
	if		( A.VertexIndex > B.VertexIndex	) return  1;
	else if ( A.VertexIndex < B.VertexIndex	) return -1;
	else if ( A.Weight      < B.Weight		) return  1;
	else if ( A.Weight      > B.Weight		) return -1;
	else if ( A.BoneIndex   > B.BoneIndex	) return  1;
	else if ( A.BoneIndex   < B.BoneIndex	) return -1;
	else									  return  0;
}
)

/**
* Takes an imported bone name, removes any leading or trailing spaces, and converts the remaining spaces to dashes.
*/
FString FSkeletalMeshBinaryImport::FixupBoneName( ANSICHAR *AnisBoneName )
{
	FString BoneName = AnisBoneName;

	BoneName.Trim();
	BoneName.TrimTrailing();
	BoneName = BoneName.Replace( TEXT( " " ), TEXT( "-" ) );

	return( BoneName );
}

/**
* Copy mesh data for importing a single LOD
*
* @param LODPoints - vertex data.
* @param LODWedges - wedge information to static LOD level.
* @param LODFaces - triangle/ face data to static LOD level.
* @param LODInfluences - weights/ influences to static LOD level.
*/
void FSkeletalMeshBinaryImport::CopyLODImportData(
					   TArray<FVector>& LODPoints,
					   TArray<FMeshWedge>& LODWedges,
					   TArray<FMeshFace>& LODFaces,
					   TArray<FVertInfluence>& LODInfluences )
{
	// Copy vertex data.
	LODPoints.Empty( Points.Num() );
	LODPoints.Add( Points.Num() );
	for( INT p=0; p < Points.Num(); p++ )
	{
		LODPoints(p) = Points(p);
	}

	// Copy wedge information to static LOD level.
	LODWedges.Empty( Wedges.Num() );
	LODWedges.Add( Wedges.Num() );
	for( INT w=0; w < Wedges.Num(); w++ )
	{
		LODWedges(w).iVertex	= Wedges(w).VertexIndex;
		// Copy all texture coordinates
		appMemcpy( LODWedges(w).UVs, Wedges(w).UVs, sizeof(FVector2D) * MAX_TEXCOORDS );
		LODWedges(w).Color	= Wedges( w ).Color;

	}

	// Copy triangle/ face data to static LOD level.
	LODFaces.Empty( Faces.Num() );
	LODFaces.Add( Faces.Num() );
	for( INT f=0; f < Faces.Num(); f++)
	{
		FMeshFace Face;
		Face.iWedge[0]			= Faces(f).WedgeIndex[0];
		Face.iWedge[1]			= Faces(f).WedgeIndex[1];
		Face.iWedge[2]			= Faces(f).WedgeIndex[2];
		Face.MeshMaterialIndex	= Faces(f).MatIndex;

        Face.TangentX[0]		= Faces(f).TangentX[0];
        Face.TangentX[1]		= Faces(f).TangentX[1];
        Face.TangentX[2]		= Faces(f).TangentX[2];

        Face.TangentY[0]		= Faces(f).TangentY[0];
        Face.TangentY[1]		= Faces(f).TangentY[1];
        Face.TangentY[2]		= Faces(f).TangentY[2];

        Face.TangentZ[0]		= Faces(f).TangentZ[0];
        Face.TangentZ[1]		= Faces(f).TangentZ[1];
        Face.TangentZ[2]		= Faces(f).TangentZ[2];

        Face.bOverrideTangentBasis = Faces(f).bOverrideTangentBasis;

		LODFaces(f) = Face;
	}

	// Copy weights/ influences to static LOD level.
	LODInfluences.Empty( Influences.Num() );
	LODInfluences.Add( Influences.Num() );
	for( INT i=0; i < Influences.Num(); i++ )
	{
		LODInfluences(i).Weight		= Influences(i).Weight;
		LODInfluences(i).VertIndex	= Influences(i).VertexIndex;
		LODInfluences(i).BoneIndex	= Influences(i).BoneIndex;
	}
}

/**
* Process and fill in the mesh Materials using the raw binary import data
*
* @param Materials - [out] array of materials to update
* @param SkelMeshImporter - raw binary import data to process
*/
void ProcessImportMeshMaterials(TArray<UMaterialInterface*>& Materials, FSkeletalMeshBinaryImport& SkelMeshImporter, UBOOL TruncateTags)
{
	TArray <VMaterial>&	MaterialsBinary = SkelMeshImporter.Materials;

	// If direct linkup of materials is requested, try to find them here - to get a texture name from a
	// material name, cut off anything in front of the dot (beyond are special flags).
	Materials.Empty();
	for( INT m=0; m < MaterialsBinary.Num(); m++)
	{
		TCHAR MaterialName[128];
		appStrcpy( MaterialName, ANSI_TO_TCHAR( MaterialsBinary(m).MaterialName ) );

		// Terminate string at the dot, or at any double underscore (Maya doesn't allow
		// anything but underscores in a material name..) Beyond that, the materialname
		// had tags that are now already interpreted by the exporter to go into flags
		// or order the materials for the .PSK refrence skeleton/skin output.
		if (TruncateTags)
		{
			TCHAR* TagsCutoff = appStrstr( MaterialName , TEXT(".") );
			if(  !TagsCutoff )
			{
				TagsCutoff = appStrstr( MaterialName, TEXT("__"));
			}
			if( TagsCutoff )
			{
				*TagsCutoff = 0;
			}
		}

		UMaterialInterface* Material = FindObject<UMaterialInterface>( ANY_PACKAGE, MaterialName );
		Materials.AddItem(Material);
		MaterialsBinary(m).TextureIndex = m; // Force 'skin' index to point to the exact named material.

		if( Material )
		{
			debugf(TEXT(" Found texture for material %i: [%s] skin index: %i "), m, *Material->GetName(), MaterialsBinary(m).TextureIndex );
		}
		else
		{
			debugf(TEXT(" Mesh material not found among currently loaded ones: %s"), MaterialName );
		}
	}

	// Pad the material pointers.
	while( MaterialsBinary.Num() > Materials.Num() )
	{
		Materials.AddItem( NULL );
	}
}

/**
* Process and fill in the mesh ref skeleton bone hierarchy using the raw binary import data
*
* @param RefSkeleton - [out] reference skeleton hierarchy to update
* @param SkeletalDepth - [out] depth of the reference skeleton hierarchy
* @param SkelMeshImporter - raw binary import data to process
*/
static void ProcessImportMeshSkeletonWithNames(TArray<FMeshBone>& RefSkeleton, INT& SkeletalDepth,
	FSkeletalMeshBinaryImport& SkelMeshImporter, const TArray<FName>* BoneNames, INT RootDepth)
{
	TArray <VBone>&	RefBonesBinary = SkelMeshImporter.RefBonesBinary;

	// Setup skeletal hierarchy + names structure.
	RefSkeleton.Empty( RefBonesBinary.Num() );
	RefSkeleton.AddZeroed( RefBonesBinary.Num() );

	// Digest bones to the serializable format.
	for( INT b=0; b<RefBonesBinary.Num(); b++ )
	{
		FMeshBone& Bone = RefSkeleton( b );
		VBone& BinaryBone = RefBonesBinary( b );

		Bone.Flags					= 0;
		Bone.BonePos.Position		= BinaryBone.BonePos.Position;     // FVector - Origin of bone relative to parent, or root-origin.
		Bone.BonePos.Orientation	= BinaryBone.BonePos.Orientation;  // FQuat - orientation of bone in parent's Trans.
		Bone.NumChildren			= BinaryBone.NumChildren;
		Bone.ParentIndex			= BinaryBone.ParentIndex;
		Bone.BoneColor				= FColor(255,255,255);

		if (BoneNames)
		{
			Bone.Name = (*BoneNames)(b);
		}
		else
		{
			FString BoneName = FSkeletalMeshBinaryImport::FixupBoneName( BinaryBone.Name );
			Bone.Name = FName( *BoneName, FNAME_Add, TRUE );
		}
	}

	// Add hierarchy index to each bone and detect max depth.
	SkeletalDepth = 0;
	for( INT b=0; b < RefSkeleton.Num(); b++ )
	{
		INT Parent	= RefSkeleton(b).ParentIndex;
		const INT Depth = Parent == b ? RootDepth : RefSkeleton(Parent).Depth + 1;
		if( SkeletalDepth < Depth )
		{
			SkeletalDepth = Depth;
		}
		RefSkeleton(b).Depth = Depth;
	}
}

void ProcessImportMeshSkeleton(TArray<FMeshBone>& RefSkeleton, INT& SkeletalDepth, FSkeletalMeshBinaryImport& SkelMeshImporter)
{
	ProcessImportMeshSkeletonWithNames(RefSkeleton, SkeletalDepth, SkelMeshImporter, NULL, 1);
}

/**
* Process and update the vertex Influences using the raw binary import data
*
* @param SkelMeshImporter - raw binary import data to process
*/
void ProcessImportMeshInfluences(FSkeletalMeshBinaryImport& SkelMeshImporter)
{
	TArray <FVector>& Points = SkelMeshImporter.Points;
	TArray <VVertex>& Wedges = SkelMeshImporter.Wedges;
	TArray <VRawBoneInfluence>& Influences = SkelMeshImporter.Influences;

	// Sort influences by vertex index.
	Sort<USE_COMPARE_CONSTREF(VRawBoneInfluence,UnMeshEd)>( &Influences(0), Influences.Num() );

	// Remove more than allowed number of weights by removing least important influences (setting them to 0).
	// Relies on influences sorted by vertex index and weight and the code actually removing the influences below.
	INT LastVertexIndex		= INDEX_NONE;
	INT InfluenceCount		= 0;
	for(  INT i=0; i<Influences.Num(); i++ )
	{
		if( ( LastVertexIndex != Influences(i).VertexIndex ) )
		{
			InfluenceCount	= 0;
			LastVertexIndex	= Influences(i).VertexIndex;
		}

		InfluenceCount++;

		if( InfluenceCount > 4 || LastVertexIndex >= Points.Num() )
		{
			Influences(i).Weight = 0.f;
		}
	}

	// Remove influences below a certain threshold.
	INT RemovedInfluences	= 0;
	const FLOAT MINWEIGHT	= 0.01f; // 1%
	for( INT i=Influences.Num()-1; i>=0; i-- )
	{
		if( Influences(i).Weight < MINWEIGHT )
		{
			Influences.Remove(i);
			RemovedInfluences++;
		}
	}

	// Renormalize influence weights.
	INT	LastInfluenceCount	= 0;
	InfluenceCount			= 0;
	LastVertexIndex			= INDEX_NONE;
	FLOAT TotalWeight		= 0.f;
	for( INT i=0; i<Influences.Num(); i++ )
	{
		if( LastVertexIndex != Influences(i).VertexIndex )
		{
			LastInfluenceCount	= InfluenceCount;
			InfluenceCount		= 0;

			// Normalize the last set of influences.
			if( LastInfluenceCount && (TotalWeight != 1.0f) )
			{
				FLOAT OneOverTotalWeight = 1.f / TotalWeight;
				for( int r=0; r<LastInfluenceCount; r++)
				{
					Influences(i-r-1).Weight *= OneOverTotalWeight;
				}
			}
			TotalWeight		= 0.f;
			LastVertexIndex = Influences(i).VertexIndex;
		}
		InfluenceCount++;
		TotalWeight	+= Influences(i).Weight;
	}

	// Ensure that each vertex has at least one influence as e.g. CreateSkinningStream relies on it.
	// The below code relies on influences being sorted by vertex index.
	LastVertexIndex = -1;
	InfluenceCount	= 0;
	if( Influences.Num() == 0 )
	{
		// warn about no influences
		appMsgf( AMT_OK, *LocalizeUnrealEd("WarningNoSkelInfluences") );
		// add one for each wedge entry
		Influences.Add(Wedges.Num());
		for( INT WedgeIdx=0; WedgeIdx<Wedges.Num(); WedgeIdx++ )
		{
			Influences(WedgeIdx).VertexIndex = WedgeIdx;
			Influences(WedgeIdx).BoneIndex = 0;
			Influences(WedgeIdx).Weight = 1.0f;
		}
	}
	for( INT i=0; i<Influences.Num(); i++ )
	{
		INT CurrentVertexIndex = Influences(i).VertexIndex;

		if( LastVertexIndex != CurrentVertexIndex )
		{
			for( INT j=LastVertexIndex+1; j<CurrentVertexIndex; j++ )
			{
				// Add a 0-bone weight if none other present (known to happen with certain MAX skeletal setups).
				Influences.Insert(i,1);
				Influences(i).VertexIndex	= j;
				Influences(i).BoneIndex		= 0;
				Influences(i).Weight		= 1.f;
			}
			LastVertexIndex = CurrentVertexIndex;
		}
	}
}

UBOOL BuildSkeletalMeshFromImportData(USkeletalMesh* SkeletalMesh, FSkeletalMeshBinaryImport& SkelMeshImporter,
	FSkelMeshOptionalImportData* OptionalImportData,
	UBOOL bYUp, const TArray<UMaterialInterface*>* Materials, const TArray<FName>* BoneNames, INT RootDepth)
{
	// process materials from import data
	if (Materials)
	{
		SkeletalMesh->Materials = *Materials;
	}
	else
	{
		ProcessImportMeshMaterials(SkeletalMesh->Materials, SkelMeshImporter, TRUE);
	}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	SkeletalMesh->ClothingAssets.Empty();
	if ( SkeletalMesh->Materials.Num() > 0 )
	{
		SkeletalMesh->ClothingAssets.Add(SkeletalMesh->Materials.Num());
		for (INT i=0; i<SkeletalMesh->Materials.Num(); i++)
		{
			SkeletalMesh->ClothingAssets(i) = NULL;
		}
	}
#endif

	// process reference skeleton from import data
	ProcessImportMeshSkeletonWithNames(SkeletalMesh->RefSkeleton, SkeletalMesh->SkeletalDepth, SkelMeshImporter, BoneNames, RootDepth);
	debugf( TEXT("Bones digested - %i  Depth of hierarchy - %i"), SkeletalMesh->RefSkeleton.Num(), SkeletalMesh->SkeletalDepth );

	// Build map between bone name and bone index now.
	SkeletalMesh->InitNameIndexMap();

	// process bone influences from import data
	ProcessImportMeshInfluences(SkelMeshImporter);

	check(SkeletalMesh->LODModels.Num() == 0);
	SkeletalMesh->LODModels.Empty();
	new(SkeletalMesh->LODModels)FStaticLODModel();

	SkeletalMesh->LODInfo.Empty();
	SkeletalMesh->LODInfo.AddZeroed();
	SkeletalMesh->LODInfo(0).LODHysteresis = 0.02f;

	// Create initial bounding box based on expanded version of reference pose for meshes without physics assets. Can be overridden by artist.
	FBox BoundingBox( &SkelMeshImporter.Points(0), SkelMeshImporter.Points.Num() );
	FBox Temp = BoundingBox;
	FVector MidMesh		= 0.5f*(Temp.Min + Temp.Max);
	BoundingBox.Min		= Temp.Min + 1.0f*(Temp.Min - MidMesh);
    BoundingBox.Max		= Temp.Max + 1.0f*(Temp.Max - MidMesh);
	// Tuck up the bottom as this rarely extends lower than a reference pose's (e.g. having its feet on the floor).
	// Maya has Y in the vertical, other packages have Z.
	const INT CoordToTuck = bYUp ? 1 : 2;
	BoundingBox.Min[CoordToTuck]	= Temp.Min[CoordToTuck] + 0.1f*(Temp.Min[CoordToTuck] - MidMesh[CoordToTuck]);
	SkeletalMesh->Bounds= FBoxSphereBounds(BoundingBox);

	// copy vertex data needed to generate skinning streams for LOD
	TArray<FVector> LODPoints;
	TArray<FMeshWedge> LODWedges;
	TArray<FMeshFace> LODFaces;
	TArray<FVertInfluence> LODInfluences;
	SkelMeshImporter.CopyLODImportData(LODPoints,LODWedges,LODFaces,LODInfluences);

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// Store whether or not the mesh has vertex colors
	SkeletalMesh->bHasVertexColors = SkelMeshImporter.bHasVertexColors;

	// process optional import data if available and use it when generating the skinning streams
	FSkelMeshExtraInfluenceImportData* ExtraInfluenceDataPtr = NULL;
	FSkelMeshExtraInfluenceImportData ExtraInfluenceData;
	if( OptionalImportData != NULL )
	{
		if( OptionalImportData->RawMeshInfluencesData.Wedges.Num() > 0 )
		{
			// process reference skeleton from import data
			INT TempSkelDepth=0;
			ProcessImportMeshSkeleton(ExtraInfluenceData.RefSkeleton,TempSkelDepth,OptionalImportData->RawMeshInfluencesData);
			// process bone influences from import data
			ProcessImportMeshInfluences(OptionalImportData->RawMeshInfluencesData);
			// copy vertex data needed for processing the extra vertex influences from import data
			OptionalImportData->RawMeshInfluencesData.CopyLODImportData(
				ExtraInfluenceData.Points,
				ExtraInfluenceData.Wedges,
				ExtraInfluenceData.Faces,
				ExtraInfluenceData.Influences
				);
			ExtraInfluenceDataPtr = &ExtraInfluenceData;
			ExtraInfluenceDataPtr->Usage = OptionalImportData->IntendedUsage;
			ExtraInfluenceDataPtr->MaxBoneCountPerChunk = OptionalImportData->MaxBoneCountPerChunk;
		}
	}
#else
	check(OptionalImportData == NULL);
#endif

	FStaticLODModel& LODModel = SkeletalMesh->LODModels(0);
	// Pass the number of texture coordinate sets to the LODModel
	LODModel.NumTexCoords = SkelMeshImporter.NumTexCoords;

	// Create the rendering and shadow streams from the authored base weights.
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	SkeletalMesh->NumUVSets = SkelMeshImporter.NumTexCoords;
	if (!SkeletalMesh->CreateSkinningStreams(LODInfluences, LODWedges, LODFaces, LODPoints))
#else
	if (!SkeletalMesh->CreateSkinningStreams(LODInfluences, LODWedges, LODFaces, LODPoints, ExtraInfluenceDataPtr))
#endif
	{
		SkeletalMesh->MarkPendingKill();
		return FALSE;
	}

	// Calculate the required bones in this configuration
	SkeletalMesh->CalculateRequiredBones(0);

	// Presize the per-section shadow casting array with the number of sections in the imported LOD.
	const INT NumSections = LODModel.Sections.Num();
	SkeletalMesh->LODInfo(0).bEnableShadowCasting.Empty( NumSections );
	for ( INT SectionIndex = 0 ; SectionIndex < NumSections ; ++SectionIndex )
	{
		SkeletalMesh->LODInfo(0).bEnableShadowCasting.AddItem( TRUE );
	}
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	SkeletalMesh->SkelMeshGUID = appCreateGuid();
#else
	SkeletalMesh->LODInfo(0).TriangleSortSettings.AddZeroed(NumSections);
	SkeletalMesh->SkelMeshRUID = appCreateRuntimeUID();
#endif

	return TRUE;
}

void FinalizeSkeletalMeshImport(USkeletalMesh* SkeletalMesh)
{
	// End the importing, mark package as dirty so it prompts to save on exit.
	SkeletalMesh->CalculateInvRefMatrices();
	SkeletalMesh->PostEditChange();

	SkeletalMesh->MarkPackageDirty();

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	for (TObjectIterator<UAnimSet> It; It; ++It)
	{
		UAnimSet* AnimSet = *It;
		for (INT I = 0; I < AnimSet->LinkupCache.Num(); ++I)
		{
			FAnimSetMeshLinkup& Linkup = AnimSet->LinkupCache(I);
			if (Linkup.SkelMeshLinkupGUID == SkeletalMesh->SkelMeshGUID)
				Linkup.BuildLinkup(SkeletalMesh, AnimSet);
		}
	}
#else
	// We have to go and fix any AnimSetMeshLinkup objects that refer to this skeletal mesh, as the reference skeleton has changed.
	for(TObjectIterator<UAnimSet> It;It;++It)
	{
		UAnimSet* AnimSet = *It;

		// Get SkeletalMesh path name
		FName SkelMeshName = FName( *SkeletalMesh->GetPathName() );

		// See if we have already cached this Skeletal Mesh.
		const INT* IndexPtr = AnimSet->SkelMesh2LinkupCache.Find( SkelMeshName );

		if( IndexPtr )
		{
			AnimSet->LinkupCache( *IndexPtr ).BuildLinkup( SkeletalMesh, AnimSet );
		}
	}

#endif

	// Now iterate over all skeletal mesh components re-initialising them.
	for(TObjectIterator<USkeletalMeshComponent> It; It; ++It)
	{
		USkeletalMeshComponent* SkelComp = *It;
		if(SkelComp->SkeletalMesh == SkeletalMesh && SkelComp->GetScene())
		{
			FComponentReattachContext ReattachContext(SkelComp);
		}
	}
}
