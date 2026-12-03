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

/*=============================================================================
	Main implementation of FbxExporter : export FBX data from Unreal
=============================================================================*/

#include "Engine.h"

#if WITH_FBX
#include "EngineParticleClasses.h"
#include "EngineSequenceClassesProfile.h"
#include "EngineInterpolationClasses.h"
#include "UnFbxExporter.h"
#include "UnFbxExportMaterial.h"
#include "UnFbxRigExport.h"

namespace UnFbx
{
CFbxExporter::CFbxExporter() : Document(NULL), bFailed(FALSE)
{
	bBakeKeys = FALSE;
}

CFbxExporter::~CFbxExporter() { CloseDocument(); }

CFbxExporter* CFbxExporter::GetInstance()
{
	static CFbxExporter Exporter;
	return &Exporter;
}

void CFbxExporter::CreateDocument()
{
	CloseDocument();
	Document = new FAssetDocument();
	bFailed = !Document->Scene;
}

void CFbxExporter::CloseDocument()
{
	Actors.Empty();
	NodeNames.Empty();
	delete Document;
	Document = NULL;
}

UBOOL CFbxExporter::WriteToArchive(FArchive& Ar, FFeedbackContext& Warn, const FString& Name)
{
	const UBOOL Success = Document && !bFailed && SaveDocument(*Document, Ar, Name, Warn);
	CloseDocument();
	return Success;
}

void CFbxExporter::WriteToFile(const TCHAR* Filename)
{
	FBufferArchive Bytes;
	if (!WriteToArchive(Bytes, *GWarn, Filename) || !appSaveArrayToFile(Bytes, Filename))
		GWarn->Logf(NAME_Error, TEXT("Could not export FBX file %s"), Filename);
}

CFbxExporter::FPlacement& CFbxExporter::ExportActor(AActor& Actor, USeqAct_Interp* Matinee)
{
	if (FPlacement* Existing = Actors.Find(&Actor)) return *Existing;
	FString Name = GetActorNodeName(&Actor, Matinee);
	if (INT* Count = NodeNames.Find(Name))
	{
		Name += FString::Printf(TEXT("%d"), (*Count)++);
	}
	else NodeNames.Set(Name, 1);

	ufbxw_scene* Scene = Document->Scene;
	FPlacement Placement = {};
	Placement.Actor = ufbxw_create_node(Scene);
	Placement.AttributeNode = Placement.Actor;
	ufbxw_set_name(Scene, Placement.Actor.id, TCHAR_TO_UTF8(*Name));
	const FVector Rot = Actor.Rotation.Euler();
	ufbxw_node_set_translation(Scene, Placement.Actor, ToWriteVector(FVector(Actor.Location.X, -Actor.Location.Y, Actor.Location.Z)));
	ufbxw_node_set_rotation(Scene, Placement.Actor, ToWriteVector(FVector(Rot.X, -Rot.Y, -Rot.Z)));
	ufbxw_node_set_scaling(Scene, Placement.Actor, ToWriteVector(Actor.DrawScale * Actor.DrawScale3D));

	const bool Camera = Actor.IsA(ACameraActor::StaticClass());
	if (Camera || Actor.IsA(ALight::StaticClass()))
	{
		FString PivotName = GetActorNodeName(&Actor, NULL);
		if (PivotName == Name) PivotName += TEXT("_pivot");
		Placement.AttributeNode = ufbxw_create_node(Scene);
		ufbxw_set_name(Scene, Placement.AttributeNode.id, TCHAR_TO_UTF8(*PivotName));
		ufbxw_node_set_parent(Scene, Placement.AttributeNode, Placement.Actor);
		ufbxw_node_set_rotation(Scene, Placement.AttributeNode, ToWriteVector(FVector(90,0,-90)));
		ufbxw_node_set_post_rotation(Scene, Placement.AttributeNode, ToWriteVector(Camera ? FVector(0,-90,0) : FVector(-90,0,0)));
	}
	return Actors.Set(&Actor, Placement);
}

void CFbxExporter::ExportLevelMesh(ULevel* Level, USeqAct_Interp* Matinee)
{
	if (!Document || !Level || bFailed) return;
	if (Level->Model && Level->Model->VertexBuffer.Vertices.Num() > 2 && Level->Model->MaterialIndexBuffers.Num())
	{
		const ufbxw_node Node = ufbxw_create_node(Document->Scene);
		ufbxw_set_name(Document->Scene, Node.id, "LevelMesh");
		ExportModel(*Level->Model, Node, "Level Mesh");
	}
	for (INT I = 0; I < Level->Actors.Num(); ++I)
	{
		AActor* Actor = Level->Actors(I);
		if (ALight* Light = Cast<ALight>(Actor)) ExportLight(Light, Matinee);
		else if (AStaticMeshActor* Mesh = Cast<AStaticMeshActor>(Actor)) ExportStaticMesh(Actor, Mesh->StaticMeshComponent, Matinee);
		else if (ADynamicSMActor* Mesh = Cast<ADynamicSMActor>(Actor)) ExportStaticMesh(Actor, Mesh->StaticMeshComponent, Matinee);
		else if (ABrush* Brush = Cast<ABrush>(Actor)) ExportBrush(Brush, NULL, FALSE);
		else if (Actor && Actor->IsA(AEmitter::StaticClass())) ExportActor(*Actor, Matinee);
	}
}

void CFbxExporter::ExportStaticMesh(AActor* Actor, UStaticMeshComponent* Component, USeqAct_Interp* Matinee)
{
	if (!Document || !Actor || !Component || !Component->StaticMesh || !Component->StaticMesh->LODModels.Num()) return;
	UStaticMesh& Mesh = *Component->StaticMesh;
	const INT LOD = Clamp<INT>(Component->ForcedLodModel, 0, Mesh.LODModels.Num()-1);
	FColorVertexBuffer* Colors = LOD < Component->LODData.Num() ? Component->LODData(LOD).OverrideVertexColors : NULL;
	bFailed |= !AddStaticGeometry(*Document, Mesh, LOD, INDEX_NONE, ExportActor(*Actor, Matinee).Actor, Colors);
}

void CFbxExporter::ExportStaticMesh(UStaticMesh* Mesh, const TArray<UMaterialInterface*>* MaterialOrder)
{
	if (Document && Mesh) bFailed |= !AddStaticGeometry(*Document, *Mesh, 0, INDEX_NONE, ufbxw_null_node, NULL, MaterialOrder);
}

void CFbxExporter::ExportSkeletalMesh(USkeletalMesh* Mesh)
{
	if (!Document || !Mesh) return;
	const ufbxw_node Parent = ufbxw_create_node(Document->Scene);
	ufbxw_set_name(Document->Scene, Parent.id, TCHAR_TO_UTF8(*Mesh->GetName()));
	TArray<ufbxw_node> Bones;
	bFailed |= !AddSkeleton(*Document, *Mesh, Parent, Bones) || !AddSkinnedGeometry(*Document, *Mesh, Parent, Bones);
}

void CFbxExporter::ExportSkeletalMesh(AActor* Actor, USkeletalMeshComponent* Component)
{
	if (!Document || !Actor || !Component || !Component->SkeletalMesh) return;
	const ufbxw_node Parent = ExportActor(*Actor, NULL).Actor;
	TArray<ufbxw_node> Bones;
	bFailed |= !AddSkeleton(*Document, *Component->SkeletalMesh, Parent, Bones) || !AddSkinnedGeometry(*Document, *Component->SkeletalMesh, Parent, Bones);
}
}
#endif
