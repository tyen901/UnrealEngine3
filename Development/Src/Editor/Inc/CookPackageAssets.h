/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "Core.h"

struct FCookedBulkDataInfo;
struct FTextureLODSettings;
class ATerrain;
class FCookerTextureFileCache;
class UMaterial;
class UMaterialInstance;
class UObject;
class UPackage;
class UPersistentCookerData;
class USoundNodeWave;
class UShaderCache;
class UStaticMesh;
class UStaticMeshComponent;
class UTexture2D;
class UTextureMovie;
class UParticleSystem;

namespace UE3::RetailEditor
{
struct FCookPackagesOptions;
struct FOpenCookPackage;

class FCookPackageAssets
{
public:
	FCookPackageAssets(const FCookPackagesOptions& InOptions, const FTextureLODSettings& InLODSettings,
		INT InDetailMode, UBOOL bInUseTextureFileCache, UBOOL bInEnableLightMapStreaming,
		UPersistentCookerData& InCookerData, FCookerTextureFileCache& InTextureCache,
		const UPersistentCookerData* InShippingCookerData)
		: Options(InOptions), LODSettings(InLODSettings), DetailMode(InDetailMode),
		  bUseTextureFileCache(bInUseTextureFileCache), bEnableLightMapStreaming(bInEnableLightMapStreaming),
		  CookerData(InCookerData), TextureCache(InTextureCache), ShippingCookerData(InShippingCookerData),
		  BrushCollisionBytes(0)
	{}

	void PrepareCubemapFaces(UPackage& Package) const;
	void CookObject(UPackage& Package, UObject* Object, UBOOL bSeekFree);
	void PrepareForSaving(UPackage& Package, UObject& Object, UBOOL bSeekFree,
		UBOOL bTextureOnly, UShaderCache* ShaderCache);
	UBOOL WriteTextureOnlyExports(UPackage& Package);
	void FinishSeekFreeExports(UBOOL bMarkSavedObjects, UShaderCache* ShaderCache);
	void MarkStartupObjects();
	INT GetBrushCollisionBytes() const { return BrushCollisionBytes; }

private:
	void CookTexture(UPackage& Package, UTexture2D& Texture, UBOOL bSeekFree) const;
	void CookConsoleTexture(UTexture2D& Texture, INT FirstMip, UBOOL bSeekFree) const;
	void CookMovieTexture(UTextureMovie& Texture) const;
	void CookSoundNodeWave(USoundNodeWave& Wave) const;
	void CookParticleSystem(UParticleSystem& ParticleSystem) const;
	void CookStaticMesh(UStaticMesh& StaticMesh) const;
	void CookStaticMeshComponent(UStaticMeshComponent& Component) const;
	void PrepareTextureForSaving(UPackage& Package, UTexture2D& Texture, UBOOL bSeekFree,
		UBOOL bTextureOnly);
	void StoreTextureMip(UTexture2D& Texture, INT MipIndex, const FCookedBulkDataInfo* Previous,
		UBOOL bStoreInSeparateFile);
	FName GetTextureCacheName(UTexture2D& Texture) const;
	void TrackHandledMaterial(UObject& Object);
	void CompileMaterialShaders(UMaterial& Material, UShaderCache* ShaderCache) const;
	void CompileMaterialInstanceShaders(UMaterialInstance& Instance, UShaderCache* ShaderCache) const;
	void CompileTerrainShaders(ATerrain& Terrain, UShaderCache* ShaderCache) const;

	const FCookPackagesOptions& Options;
	const FTextureLODSettings& LODSettings;
	const INT DetailMode;
	const UBOOL bUseTextureFileCache;
	const UBOOL bEnableLightMapStreaming;
	TSet<UObject*> HandledShaderMaterials;
	UPersistentCookerData& CookerData;
	FCookerTextureFileCache& TextureCache;
	const UPersistentCookerData* ShippingCookerData;
	INT BrushCollisionBytes;
};
}
