/*
* Copyright 2010 Autodesk, Inc.  All Rights Reserved.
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

/*============================================================================
					FBX exporter for Unreal Engine 3
=============================================================================*/
#if WITH_FBX

#ifndef __UNFBXEXPORTER_H__
#define __UNFBXEXPORTER_H__

#include "EngineSequenceClassesProfile.h"
#include "EngineInterpolationClasses.h"
#include "MatineeExporter.h"
#include "UnFbxMeshDocument.h"

class ASkeletalMeshActor;

namespace UnFbx
{
class FAssetDocument;

/**
 * Main FBX Exporter class.
 */
class CFbxExporter  : public MatineeExporter
{
public:
	/**
	 * Returns the exporter singleton. It will be created on the first request.
	 */
	static CFbxExporter* GetInstance();
	
	/**
	 * Creates and readies an empty document for export.
	 */
	virtual void CreateDocument();
	
	/**
	 * Closes the FBX document, releasing its memory.
	 */
	virtual void CloseDocument();
	
	/**
	 * Writes the FBX document to disk and releases it by calling the CloseDocument() function.
	 */
	virtual void WriteToFile(const TCHAR* Filename);
	
	/**
	 * Exports the light-specific information for a UE3 light actor.
	 */
	virtual void ExportLight( ALight* Actor, USeqAct_Interp* MatineeSequence );

	/**
	 * Exports the camera-specific information for a UE3 camera actor.
	 */
	virtual void ExportCamera( ACameraActor* Actor, USeqAct_Interp* MatineeSequence );

	/**
	 * Exports the mesh and the actor information for a UE3 brush actor.
	 */
	virtual void ExportBrush(ABrush* Actor, UModel* InModel, UBOOL bConvertToStaticMesh );

	/**
	 * Exports the basic scene information to the FBX document.
	 */
	virtual void ExportLevelMesh( ULevel* Level, USeqAct_Interp* MatineeSequence );

	/**
	 * Exports the given Matinee sequence information into a FBX document.
	 */
	virtual void ExportMatinee(class USeqAct_Interp* MatineeSequence);

	/**
	 * Exports all the animation sequences part of a single Group in a Matinee sequence
	 * as a single animation in the FBX document.  The animation is created by sampling the
	 * sequence at 30 updates/second and extracting the resulting bone transforms from the given
	 * skeletal mesh
	 * @param MatineeSequence The Matinee Sequence containing the group to export
	 * @param SkeletalMeshComponent The Skeletal mesh that the animations from the Matinee group are applied to
	 */
	virtual void ExportMatineeGroup(class USeqAct_Interp* MatineeSequence, USkeletalMeshComponent* SkeletalMeshComponent);

	/**
	 * Exports the mesh and the actor information for a UE3 static mesh actor.
	 */
	virtual void ExportStaticMesh( AActor* Actor, UStaticMeshComponent* StaticMeshComponent, USeqAct_Interp* MatineeSequence );

	/**
	 * Exports a UE3 static mesh
	 * @param StaticMesh	The static mesh to export
	 * @param MaterialOrder	Optional ordering of materials to set up correct material ID's across multiple meshes being export such as BSP surfaces which share common materials. Should be used sparingly
	 */
	virtual void ExportStaticMesh( UStaticMesh* StaticMesh, const TArray<UMaterialInterface*>* MaterialOrder = NULL );

	/**
	 * Exports BSP
	 * @param Model			 The model with BSP to export
	 * @param bSelectedOnly  TRUE to export only selected surfaces (or brushes)
	 */
	virtual void ExportBSP( UModel* Model, UBOOL bSelectedOnly );


	/**
	 * Exports a UE3 skeletal mesh
	 */
	virtual void ExportSkeletalMesh( USkeletalMesh* SkeletalMesh );

	/**
	 * Exports the mesh and the actor information for a UE3 skeletal mesh actor.
	 */
	virtual void ExportSkeletalMesh( AActor* Actor, USkeletalMeshComponent* SkeletalMeshComponent );

	/**
	 * Exports a single UAnimSequence, and optionally a skeletal mesh
	 */
	void ExportAnimSequence( const UAnimSequence* AnimSeq, USkeletalMesh* SkelMesh, UBOOL bExportSkelMesh );

	/**
	 * Exports the list of UAnimSequences as a single animation based on the settings in the TrackKeys
	 */
	void ExportAnimSequencesAsSingle( USkeletalMesh* SkelMesh, const ASkeletalMeshActor* SkelMeshActor, const FString& ExportName, const TArray<UAnimSequence*>& AnimSeqList, const TArray<struct FAnimControlTrackKey>& TrackKeys );

	UBOOL WriteToArchive(FArchive& Ar, FFeedbackContext& Warn, const FString& Name);

private:
	CFbxExporter();
	~CFbxExporter();
	struct FPlacement
	{
		ufbxw_node Actor;
		ufbxw_node AttributeNode;
		ufbxw_camera Camera;
		ufbxw_light Light;
	};
	FAssetDocument* Document;
	UBOOL bFailed;
	TMap<AActor*, FPlacement> Actors;
	TMap<FString, INT> NodeNames;
	FPlacement& ExportActor(AActor& Actor, USeqAct_Interp* Matinee);
	void ExportModel(UModel& Model, ufbxw_node Node, const char* Name);
	void ExportTrackMove(ufbxw_node Node, UInterpTrackInstMove& Instance, UInterpTrackMove& Track, FLOAT Length);
	void ExportTrackFloat(const FPlacement& Placement, UInterpTrackFloatProp& Track);
};

}
#endif
#endif
