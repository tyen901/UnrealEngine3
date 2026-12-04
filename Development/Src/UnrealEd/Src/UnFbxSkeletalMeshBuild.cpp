/*
* Copyright 2009 - 2010 Autodesk, Inc.  All Rights Reserved.
*
* Permission to use, copy, modify, and distribute this software in object
* code form for any purpose and without fee is hereby granted, provided
* that the above copyright notice appears in all copies and that both
* that copyright notice and the limited warranty and restricted rights
* notice below appear in all supporting documentation.
*
* AUTODESK PROVIDES THIS PROGRAM "AS IS" AND WITH ALL FAULTS.
* AUTODESK SPECIFICALLY DISCLAIMS ANY AND ALL WARRANTIES, WHETHER EXPRESS
* OR IMPLIED, INCLUDING WITHOUT LIMITATION THE IMPLIED WARRANTY
* OF MERCHANTABILITY OR FITNESS FOR A PARTICULAR USE OR NON-INFRINGEMENT
* OF THIRD PARTY RIGHTS.  AUTODESK DOES NOT WARRANT THAT THE OPERATION
* OF THE PROGRAM WILL BE UNINTERRUPTED OR ERROR FREE.
*
* In no event shall Autodesk, Inc. be liable for any direct, indirect,
* incidental, special, exemplary, or consequential damages (including,
* but not limited to, procurement of substitute goods or services;
* loss of use, data, or profits; or business interruption) however caused
* and on any theory of liability, whether in contract, strict liability,
* or tort (including negligence or otherwise) arising in any way out
* of such code.
*
* This software is provided to the U.S. Government with the same rights
* and restrictions as described herein.
*/

#include "UnrealEd.h"

#if WITH_FBX
#include "Engine.h"
#include "EngineAnimClasses.h"
#include "SkelImport.h"
#include "UnFbxSkeletalMeshBuild.h"

extern ExistingSkelMeshData* SaveExistingSkelMeshData(USkeletalMesh* ExistingSkelMesh);
extern void RestoreExistingSkelMeshData(ExistingSkelMeshData* MeshData, USkeletalMesh* SkeletalMesh);
extern void ProcessImportMeshInfluences(FSkeletalMeshBinaryImport& SkelMeshImporter);
extern void ProcessImportMeshMaterials(TArray<UMaterialInterface*>& Materials, FSkeletalMeshBinaryImport& SkelMeshImporter, UBOOL TruncateTags);
extern void ProcessImportMeshSkeleton(TArray<FMeshBone>& RefSkeleton, INT& SkeletalDepth, FSkeletalMeshBinaryImport& SkelMeshImporter);

USkeletalMesh* UnFbx::CreateSkeletalMeshImportTarget(UObject* Parent, FName Name, EObjectFlags Flags,
	const TCHAR* Filename, UBOOL bPreserveExisting, ExistingSkelMeshData*& ExistingData)
{
	ExistingData = NULL;
	if (bPreserveExisting)
	{
		USkeletalMesh* Existing = (USkeletalMesh*)UObject::StaticFindObjectFast(
			USkeletalMesh::StaticClass(), Parent, *Name.ToString(), TRUE, FALSE, RF_PendingKill);
		if (Existing != NULL)
		{
			Existing->PreEditChange(NULL);
			ExistingData = SaveExistingSkelMeshData(Existing);
		}
	}
	USkeletalMesh* Mesh = CastChecked<USkeletalMesh>(
		UObject::StaticConstructObject(USkeletalMesh::StaticClass(), Parent, Name, Flags));
	Mesh->SourceFilePath = GFileManager->ConvertToRelativePath(Filename);
	FFileManager::FTimeStamp Time;
	if (GFileManager->GetTimestamp(Filename, Time))
	{
		FFileManager::FTimeStamp::TimestampToFString(Time, Mesh->SourceFileTimestamp);
	}
	Mesh->PreEditChange(NULL);
	Mesh->RotOrigin = FRotator(0, -16384, 0);
	return Mesh;
}

UBOOL UnFbx::BuildSkeletalMeshFromImportData(USkeletalMesh& Mesh, FSkeletalMeshBinaryImport& ImportData,
	ExistingSkelMeshData* ExistingData, FSkelMeshOptionalImportData* OptionalImportData, UBOOL bCreateRenderData,
	const TArray<UMaterialInterface*>* Materials)
{
	if (Materials != NULL)
	{
		Mesh.Materials = *Materials;
	}
	else
	{
		ProcessImportMeshMaterials(Mesh.Materials,ImportData, FALSE);
	}

	Mesh.ClothingAssets.Empty();
	if ( Mesh.Materials.Num() > 0 )
	{
		Mesh.ClothingAssets.Add(Mesh.Materials.Num());
		for (INT i=0; i<Mesh.Materials.Num(); i++)
		{
			Mesh.ClothingAssets(i) = NULL;
		}
	}

	ProcessImportMeshSkeleton(Mesh.RefSkeleton,Mesh.SkeletalDepth,ImportData);
	warnf(NAME_Log, TEXT("Bones digested - %i  Depth of hierarchy - %i"), Mesh.RefSkeleton.Num(), Mesh.SkeletalDepth );

	Mesh.InitNameIndexMap();

	ProcessImportMeshInfluences(ImportData);

	check(Mesh.LODModels.Num() == 0);
	Mesh.LODModels.Empty();
	new(Mesh.LODModels)FStaticLODModel();

	Mesh.LODInfo.Empty();
	Mesh.LODInfo.AddZeroed();
	Mesh.LODInfo(0).LODHysteresis = 0.02f;

	// Create initial bounding box based on expanded version of reference pose for meshes without physics assets. Can be overridden by artist.
	FBox BoundingBox( &ImportData.Points(0), ImportData.Points.Num() );
	FBox Temp = BoundingBox;
	FVector MidMesh		= 0.5f*(Temp.Min + Temp.Max);
	BoundingBox.Min		= Temp.Min + 1.0f*(Temp.Min - MidMesh);
	BoundingBox.Max		= Temp.Max + 1.0f*(Temp.Max - MidMesh);
	// Tuck up the bottom as this rarely extends lower than a reference pose's (e.g. having its feet on the floor).
	BoundingBox.Min[2]	= Temp.Min[2] + 0.1f*(Temp.Min[2] - MidMesh[2]);
	Mesh.Bounds= FBoxSphereBounds(BoundingBox);


	TArray<FVector> LODPoints;
	TArray<FMeshWedge> LODWedges;
	TArray<FMeshFace> LODFaces;
	TArray<FVertInfluence> LODInfluences;
	if( bCreateRenderData )
	{
		ImportData.CopyLODImportData(LODPoints,LODWedges,LODFaces,LODInfluences);
	}

	Mesh.bHasVertexColors = ImportData.bHasVertexColors;

	FSkelMeshExtraInfluenceImportData* ExtraInfluenceDataPtr = NULL;
	FSkelMeshExtraInfluenceImportData ExtraInfluenceData;
	if( OptionalImportData != NULL )
	{
		if( OptionalImportData->RawMeshInfluencesData.Wedges.Num() > 0 )
		{
			INT TempSkelDepth=0;
			ProcessImportMeshSkeleton(ExtraInfluenceData.RefSkeleton,TempSkelDepth,OptionalImportData->RawMeshInfluencesData);
			ProcessImportMeshInfluences(OptionalImportData->RawMeshInfluencesData);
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


	FStaticLODModel& LODModel = Mesh.LODModels(0);

	// Pass the number of texture coordinate sets to the LODModel.  Ensure there is at least one UV coord
	LODModel.NumTexCoords = Max<UINT>(1,ImportData.NumTexCoords);
	if( bCreateRenderData )
	{
		if (!Mesh.CreateSkinningStreams(LODInfluences,LODWedges,LODFaces,LODPoints,ExtraInfluenceDataPtr))
		{
			Mesh.MarkPendingKill();
			return FALSE;
		}

		Mesh.CalculateRequiredBones(0);

		// Presize the per-section shadow casting array with the number of sections in the imported LOD.
		const INT NumSections = LODModel.Sections.Num();
		Mesh.LODInfo(0).bEnableShadowCasting.Empty( NumSections );
		for ( INT SectionIndex = 0 ; SectionIndex < NumSections ; ++SectionIndex )
		{
			Mesh.LODInfo(0).bEnableShadowCasting.AddItem( TRUE );
			Mesh.LODInfo(0).TriangleSortSettings.AddZeroed();
		}

		Mesh.SkelMeshRUID = appCreateRuntimeUID();

		if (ExistingData)
		{
			RestoreExistingSkelMeshData(ExistingData, &Mesh);
		}

		Mesh.CalculateInvRefMatrices();
		Mesh.PostEditChange();
		Mesh.MarkPackageDirty();

		// We have to go and fix any AnimSetMeshLinkup objects that refer to this skeletal mesh, as the reference skeleton has changed.
		for(TObjectIterator<UAnimSet> It;It;++It)
		{
			UAnimSet* AnimSet = *It;

			FName SkelMeshName = FName( *Mesh.GetPathName() );

			const INT* IndexPtr = AnimSet->SkelMesh2LinkupCache.Find( SkelMeshName );

			if( IndexPtr )
			{
				AnimSet->LinkupCache( *IndexPtr ).BuildLinkup( &Mesh, AnimSet );
			}
		}

		for(TObjectIterator<USkeletalMeshComponent> It; It; ++It)
		{
			USkeletalMeshComponent* SkelComp = *It;
			if(SkelComp->SkeletalMesh == &Mesh && SkelComp->GetScene())
			{
				FComponentReattachContext ReattachContext(SkelComp);
			}
		}
	}

	return TRUE;
}

namespace
{
struct tFaceRecord
{
	INT FaceIndex;
	INT HoekIndex;
	INT WedgeIndex;
	DWORD SmoothFlags;
	DWORD FanFlags;
};

struct VertsFans
{
	TArray<tFaceRecord> FaceRecord;
	INT FanGroupCount;
};

struct tInfluences
{
	TArray<INT> RawInfIndices;
};

struct tWedgeList
{
	TArray<INT> WedgeList;
};

struct tFaceSet
{
	TArray<INT> Faces;
};

}

// Check whether faces have at least two vertices in common. These must be POINTS - don't care about wedges.
UBOOL UnFbx::SkeletalFacesShareSmoothing( FSkeletalMeshBinaryImport &SkelMeshImporter, INT Face1, INT Face2 )
{

	if( Face1 == Face2 )
	{
		return TRUE;
	}

	// Smoothing groups match at least one bit in binary AND ?
	if( ( SkelMeshImporter.Faces(Face1).SmoothingGroups & SkelMeshImporter.Faces(Face2).SmoothingGroups ) == 0  )
	{
		return FALSE;
	}

	INT VertMatches = 0;
	for( INT i=0; i<3; i++)
	{
		INT Point1 = SkelMeshImporter.Wedges( SkelMeshImporter.Faces(Face1).WedgeIndex[i] ).VertexIndex;

		for( INT j=0; j<3; j++)
		{
			INT Point2 = SkelMeshImporter.Wedges( SkelMeshImporter.Faces(Face2).WedgeIndex[j] ).VertexIndex;
			if( Point2 == Point1 )
			{
				VertMatches ++;
			}
		}
	}

	return ( VertMatches >= 2 );
}

INT UnFbx::SplitSkeletalSmoothingGroups(FSkeletalMeshBinaryImport &SkelMeshImporter)
{
	//
	// Connectivity: triangles with non-matching smoothing groups will be physically split.
	//
	// -> Splitting involves: the UV+material-contaning vertex AND the 3d point.
	//
	// -> Tally smoothing groups for each and every (textured) vertex.
	//
	// -> Collapse:
	// -> start from a vertex and all its adjacent triangles - go over
	// each triangle - if any connecting one (sharing more than one vertex) gives a smoothing match,
	// accumulate it. Then IF more than one resulting section,
	// ensure each boundary 'vert' is split _if not already_ to give each smoothing group
	// independence from all others.
	//

	INT DuplicatedVertCount = 0;
	INT RemappedHoeks = 0;

	INT TotalSmoothMatches = 0;
	INT TotalConnexChex = 0;

	// Link _all_ faces to vertices.
	TArray<VertsFans>  Fans;
	TArray<tInfluences> PointInfluences;
	TArray<tWedgeList>  PointWedges;

	Fans.AddZeroed( SkelMeshImporter.Points.Num() );
	PointInfluences.AddZeroed( SkelMeshImporter.Points.Num() );
	PointWedges.AddZeroed( SkelMeshImporter.Points.Num() );

	for(INT i=0; i< SkelMeshImporter.Influences.Num(); i++)
	{
		PointInfluences(SkelMeshImporter.Influences(i).VertexIndex ).RawInfIndices.AddItem( i );
	}

	for(INT i=0; i< SkelMeshImporter.Wedges.Num(); i++)
	{
		PointWedges(SkelMeshImporter.Wedges(i).VertexIndex ).WedgeList.AddItem( i );
	}

	for(INT f=0; f< SkelMeshImporter.Faces.Num(); f++ )
	{
		// For each face, add a pointer to that face into the Fans[vertex].
		for( INT i=0; i<3; i++)
		{
			INT WedgeIndex = SkelMeshImporter.Faces(f).WedgeIndex[i];
			INT PointIndex = SkelMeshImporter.Wedges( WedgeIndex ).VertexIndex;
			tFaceRecord NewFR;

			NewFR.FaceIndex = f;
			NewFR.HoekIndex = i;
			NewFR.WedgeIndex = WedgeIndex; // This face touches the point courtesy of Wedges[Wedgeindex].
			NewFR.SmoothFlags = SkelMeshImporter.Faces(f).SmoothingGroups;
			NewFR.FanFlags = 0;
			Fans( PointIndex ).FaceRecord.AddItem( NewFR );
			Fans( PointIndex ).FanGroupCount = 0;
		}
	}

	// Investigate connectivity and assign common group numbers (1..+) to the fans' individual FanFlags.
	for( INT p=0; p< Fans.Num(); p++) // The fan of faces for each 3d point 'p'.
	{
		// All faces connecting.
		if( Fans(p).FaceRecord.Num() > 0 )
		{
			INT FacesProcessed = 0;
			TArray<tFaceSet> FaceSets; // Sets with indices INTO FANS, not into face array.

			// Digest all faces connected to this vertex (p) into one or more smooth sets. only need to check
			// all faces MINUS one..
			while( FacesProcessed < Fans(p).FaceRecord.Num()  )
			{
				// One loop per group. For the current ThisFaceIndex, tally all truly connected ones
				// and put them in a new TArray. Once no more can be connected, stop.

				INT NewSetIndex = FaceSets.Num(); // 0 to start
				FaceSets.AddZeroed(1);						// first one will be just ThisFaceIndex.

				// Find the first non-processed face. There will be at least one.
				INT ThisFaceFanIndex = 0;
				{
					INT SearchIndex = 0;
					while( Fans(p).FaceRecord(SearchIndex).FanFlags == -1 ) // -1 indicates already  processed.
					{
						SearchIndex++;
					}
					ThisFaceFanIndex = SearchIndex; //Fans[p].FaceRecord[SearchIndex].FaceIndex;
				}

				// Initial face.
				FaceSets( NewSetIndex ).Faces.AddItem( ThisFaceFanIndex );   // Add the unprocessed Face index to the "local smoothing group" [NewSetIndex].
				Fans(p).FaceRecord(ThisFaceFanIndex).FanFlags = -1;			  // Mark as processed.
				FacesProcessed++;

				// Find all faces connected to this face, and if there's any
				// smoothing group matches, put it in current face set and mark it as processed;
				// until no more match.
				INT NewMatches = 0;
				do
				{
					NewMatches = 0;
					// Go over all current faces in this faceset and set if the FaceRecord (local smoothing groups) has any matches.
					// there will be at least one face already in this faceset - the first face in the fan.
					for( INT n=0; n< FaceSets(NewSetIndex).Faces.Num(); n++)
					{
						INT HookFaceIdx = Fans(p).FaceRecord( FaceSets(NewSetIndex).Faces(n) ).FaceIndex;

						//Go over the fan looking for matches.
						for( INT s=0; s< Fans(p).FaceRecord.Num(); s++)
						{
							// Skip if same face, skip if face already processed.
							if( ( HookFaceIdx != Fans(p).FaceRecord(s).FaceIndex )  && ( Fans(p).FaceRecord(s).FanFlags != -1  ))
							{
								TotalConnexChex++;
								// Process if connected with more than one vertex, AND smooth..
								if( SkeletalFacesShareSmoothing( SkelMeshImporter, HookFaceIdx, Fans(p).FaceRecord(s).FaceIndex ) )
								{
									TotalSmoothMatches++;
									Fans(p).FaceRecord(s).FanFlags = -1; // Mark as processed.
									FacesProcessed++;
									// Add
									FaceSets(NewSetIndex).Faces.AddItem( s ); // Store FAN index of this face index into smoothing group's faces.
									// Tally
									NewMatches++;
								}
							} // not the same...
						}// all faces in fan
					} // all faces in FaceSet
				}while( NewMatches );

			}// Repeat until all faces processed.

			// For the new non-initialized  face sets,
			// Create a new point, influences, and uv-vertex(-ices) for all individual FanFlag groups with an index of 2+ and also remap
			// the face's vertex into those new ones.
			if( FaceSets.Num() > 1 )
			{
				for( INT f=1; f<FaceSets.Num(); f++ )
				{
					// We duplicate the current vertex. (3d point)
					INT NewPointIndex = SkelMeshImporter.Points.Num();
					SkelMeshImporter.Points.Add();
					SkelMeshImporter.Points(NewPointIndex) = SkelMeshImporter.Points(p) ;

					DuplicatedVertCount++;

					// Duplicate all related weights.
					for( INT t=0; t< PointInfluences(p).RawInfIndices.Num(); t++ )
					{
						// Add new weight
						INT NewWeightIndex = SkelMeshImporter.Influences.Num();
						SkelMeshImporter.Influences.Add();
						SkelMeshImporter.Influences(NewWeightIndex) = SkelMeshImporter.Influences( PointInfluences(p).RawInfIndices(t) );
						SkelMeshImporter.Influences(NewWeightIndex).VertexIndex = NewPointIndex;
					}

					// Duplicate any and all Wedges associated with it; and all Faces' wedges involved.
					for( INT w=0; w< PointWedges(p).WedgeList.Num(); w++)
					{
						INT OldWedgeIndex = PointWedges(p).WedgeList(w);
						INT NewWedgeIndex = SkelMeshImporter.Wedges.Num();
						SkelMeshImporter.Wedges.Add();
						SkelMeshImporter.Wedges(NewWedgeIndex) = SkelMeshImporter.Wedges( OldWedgeIndex );
						SkelMeshImporter.Wedges( NewWedgeIndex ).VertexIndex = NewPointIndex;

						//  Update relevant face's Wedges. Inelegant: just check all associated faces for every new wedge.
						for( INT s=0; s< FaceSets(f).Faces.Num(); s++)
						{
							INT FanIndex = FaceSets(f).Faces(s);
							if( Fans(p).FaceRecord( FanIndex ).WedgeIndex == OldWedgeIndex )
							{
								// Update just the right one for this face (HoekIndex!)
								SkelMeshImporter.Faces( Fans(p).FaceRecord( FanIndex).FaceIndex ).WedgeIndex[ Fans(p).FaceRecord( FanIndex ).HoekIndex ] = NewWedgeIndex;
								RemappedHoeks++;
							}
						}
					}
				}
			} //  if FaceSets.Num(). -> duplicate stuff
		}//	while( FacesProcessed < Fans[p].FaceRecord.Num() )
	} // Fans for each 3d point

	return DuplicatedVertCount;
}

UBOOL UnFbx::InstallSkeletalMeshLOD(USkeletalMesh* InSkeletalMesh, USkeletalMesh* BaseSkeletalMesh, INT DesiredLOD)
{
	check(InSkeletalMesh);
	// Now we copy the base FStaticLODModel from the imported skeletal mesh as the new LOD in the selected mesh.
	check(InSkeletalMesh->LODModels.Num() == 1);

	// Names of root bones must match.
	// If the names of root bones don't match, the LOD Mesh does not share skeleton with base Mesh. So rename
	// the root bone's name of LOD Mesh.
	if(InSkeletalMesh->RefSkeleton(0).Name != BaseSkeletalMesh->RefSkeleton(0).Name)
	{
		InSkeletalMesh->RefSkeleton(0).Name = BaseSkeletalMesh->RefSkeleton(0).Name;
	}

	// We do some checking here that for every bone in the mesh we just imported, it's in our base ref skeleton, and the parent is the same.
	for(INT i=0; i<InSkeletalMesh->RefSkeleton.Num(); i++)
	{
		INT LODBoneIndex = i;
		FName LODBoneName = InSkeletalMesh->RefSkeleton(LODBoneIndex).Name;
		INT BaseBoneIndex = BaseSkeletalMesh->MatchRefBone(LODBoneName);
		if( BaseBoneIndex == INDEX_NONE )
		{
			// If we could not find the bone from this LOD in base mesh - we fail.
			appMsgf( AMT_OK, LocalizeSecure(LocalizeUnrealEd("LODBoneDoesNotMatch"), *LODBoneName.ToString(), *BaseSkeletalMesh->GetName()) );
			return FALSE;
		}

		if(i>0)
		{
			INT LODParentIndex = InSkeletalMesh->RefSkeleton(LODBoneIndex).ParentIndex;
			FName LODParentName = InSkeletalMesh->RefSkeleton(LODParentIndex).Name;

			INT BaseParentIndex = BaseSkeletalMesh->RefSkeleton(BaseBoneIndex).ParentIndex;
			FName BaseParentName = BaseSkeletalMesh->RefSkeleton(BaseParentIndex).Name;

			if(LODParentName != BaseParentName)
			{
				// If bone has different parents, display an error and don't allow import.
				appMsgf( AMT_OK, LocalizeSecure(LocalizeUnrealEd("LODBoneHasIncorrectParent"), *LODBoneName.ToString(), *LODParentName.ToString(), *BaseParentName.ToString()) );
				return FALSE;
			}
		}
	}

	FStaticLODModel& NewLODModel = InSkeletalMesh->LODModels(0);

	// Enforce LODs having only single-influence vertices.
	UBOOL bCheckSingleInfluence = FALSE;
	GConfig->GetBool( TEXT("AnimSetViewer"), TEXT("CheckSingleInfluenceLOD"), bCheckSingleInfluence, GEditorIni );
	if( bCheckSingleInfluence &&
		DesiredLOD > 0 )
	{
		for(INT ChunkIndex = 0;ChunkIndex < NewLODModel.Chunks.Num();ChunkIndex++)
		{
			if(NewLODModel.Chunks(ChunkIndex).SoftVertices.Num() > 0)
			{
				appMsgf( AMT_OK, *LocalizeUnrealEd("LODHasSoftVertices") );
			}
		}
	}

	// If this LOD is going to be the lowest one, we check all bones we have sockets on are present in it.
	if( DesiredLOD == BaseSkeletalMesh->LODModels.Num() ||
		DesiredLOD == BaseSkeletalMesh->LODModels.Num()-1 )
	{
		for(INT i=0; i<BaseSkeletalMesh->Sockets.Num(); i++)
		{
			// Find bone index the socket is attached to.
			USkeletalMeshSocket* Socket = BaseSkeletalMesh->Sockets(i);
			INT SocketBoneIndex = InSkeletalMesh->MatchRefBone( Socket->BoneName );

			// If this LOD does not contain the socket bone, abort import.
			if( SocketBoneIndex == INDEX_NONE )
			{
				appMsgf( AMT_OK, LocalizeSecure(LocalizeUnrealEd("LODMissingSocketBone"), *Socket->BoneName.ToString(), *Socket->SocketName.ToString()) );
				return FALSE;
			}
		}
	}

	// Fix up the ActiveBoneIndices array.
	for(INT i=0; i<NewLODModel.ActiveBoneIndices.Num(); i++)
	{
		INT LODBoneIndex = NewLODModel.ActiveBoneIndices(i);
		FName LODBoneName = InSkeletalMesh->RefSkeleton(LODBoneIndex).Name;
		INT BaseBoneIndex = BaseSkeletalMesh->MatchRefBone(LODBoneName);
		NewLODModel.ActiveBoneIndices(i) = BaseBoneIndex;
	}

	// Fix up the chunk BoneMaps.
	for(INT ChunkIndex = 0;ChunkIndex < NewLODModel.Chunks.Num();ChunkIndex++)
	{
		FSkelMeshChunk& Chunk = NewLODModel.Chunks(ChunkIndex);
		for(INT i=0; i<Chunk.BoneMap.Num(); i++)
		{
			INT LODBoneIndex = Chunk.BoneMap(i);
			FName LODBoneName = InSkeletalMesh->RefSkeleton(LODBoneIndex).Name;
			INT BaseBoneIndex = BaseSkeletalMesh->MatchRefBone(LODBoneName);
			Chunk.BoneMap(i) = BaseBoneIndex;
		}
	}

	// Create the RequiredBones array in the LODModel from the ref skeleton.
	NewLODModel.RequiredBones.Empty();
	for(INT i=0; i<InSkeletalMesh->RefSkeleton.Num(); i++)
	{
		FName LODBoneName = InSkeletalMesh->RefSkeleton(i).Name;
		INT BaseBoneIndex = BaseSkeletalMesh->MatchRefBone(LODBoneName);
		if(BaseBoneIndex != INDEX_NONE)
		{
			NewLODModel.RequiredBones.AddItem(BaseBoneIndex);
		}
	}

	{
		// If we want to add this as a new LOD to this mesh - add to LODModels/LODInfo array.
		if(DesiredLOD == BaseSkeletalMesh->LODModels.Num())
		{
			new(BaseSkeletalMesh->LODModels)FStaticLODModel();

			// Add element to LODInfo array.
			BaseSkeletalMesh->LODInfo.AddZeroed();
			check( BaseSkeletalMesh->LODInfo.Num() == BaseSkeletalMesh->LODModels.Num() );
			BaseSkeletalMesh->LODInfo(DesiredLOD) = InSkeletalMesh->LODInfo(0);
		}

		// Set up LODMaterialMap to number of materials in new mesh.
		FSkeletalMeshLODInfo& LODInfo = BaseSkeletalMesh->LODInfo(DesiredLOD);
		LODInfo.LODMaterialMap.Empty();

		// Now set up the material mapping array.
		for(INT MatIdx = 0; MatIdx < InSkeletalMesh->Materials.Num(); MatIdx++)
		{
			// Try and find the auto-assigned material in the array.
			INT LODMatIndex = BaseSkeletalMesh->Materials.FindItemIndex( InSkeletalMesh->Materials(MatIdx) );

			// If we didn't just use the index - but make sure its within range of the Materials array.
			if(LODMatIndex == INDEX_NONE)
			{
				LODMatIndex = ::Clamp(MatIdx, 0, BaseSkeletalMesh->Materials.Num() - 1);
			}

			LODInfo.LODMaterialMap.AddItem(LODMatIndex);
		}

		BaseSkeletalMesh->PreEditChange(NULL);

		// Copy data from the index buffer as it cant be directly copied.
		FMultiSizeIndexContainerData BufferData;
		NewLODModel.MultiSizeIndexContainer.GetIndexBufferData( BufferData );

		// Assign new FStaticLODModel to desired slot in selected skeletal mesh.
		BaseSkeletalMesh->LODModels(DesiredLOD) = NewLODModel;

		// Regenerate the index buffer.
		BaseSkeletalMesh->LODModels(DesiredLOD).MultiSizeIndexContainer.RebuildIndexBuffer( BufferData );

		// rebuild vertex buffers and reinit RHI resources

		BaseSkeletalMesh->PostEditChange();

		// ReattachContexts go out of scope here, reattaching skel components to the scene.
	}

	return TRUE;
}

#endif
