#pragma once

#include "UnFbxExportMaterial.h"

namespace UnFbx
{
struct FRetailBakeSurface
{
	FString Name;
	FString LevelName;
	FLightMapRef LightMap;
};

void SetRetailLightmapTransform(ufbxw_scene* Scene, ufbxw_node Node, const FLightMapRef& LightMap);
ufbxw_node AddRetailLevelNode(FAssetDocument& Document, AActor& Actor);
UBOOL AddRetailLevelStaticMesh(FAssetDocument& Document, UStaticMeshComponent& Component, ufbxw_node Node);
UBOOL AddRetailLevelModel(FAssetDocument& Document, ULevel& Level, UBOOL bSelectedOnly,
	TArray<FRetailBakeSurface>* BakeSurfaces = NULL);
void AddRetailBakerLight(FAssetDocument& Document, ALight& Actor);
void AddRetailViewportCamera(FAssetDocument& Document);
}
