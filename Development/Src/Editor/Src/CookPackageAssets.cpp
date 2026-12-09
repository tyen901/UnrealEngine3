/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineLightClasses.h"
#include "EngineParticleClasses.h"
#include "EngineSoundClasses.h"
#include "EngineTextureClasses.h"
#include "RetailShaderArchive.h"
#include "ShaderCache.h"
#include "UnCodecs.h"
#include "UnConsoleTools.h"
#include "../../UnrealEd/Inc/UnAudioCompress.h"
#include "UnTerrain.h"
#include "../Inc/CookPackageAssets.h"
#include "../Inc/CookPackagesOptions.h"
#include "../Inc/CookerTextureFileCache.h"
#include "../Inc/PersistentCookerData.h"
#include "../Inc/RetailStaticMeshCooker.h"

namespace UE3::RetailEditor
{
namespace
{
enum ECookTextureFlags
{
	CookTextureNoPackedMip = 1 << 0,
	CookTexturePWLGamma = 1 << 1
};

UBOOL IsConsoleCook(EPlatformType Platform)
{
	return Platform == PLATFORM_Xbox360 || Platform == PLATFORM_PS3;
}

}

FCookPackageAssets::FCookPackageAssets(const FCookPackagesOptions& InOptions,
	const FTextureLODSettings& InLODSettings, INT InDetailMode, UBOOL bInUseTextureFileCache,
	UPersistentCookerData& InCookerData, FCookerTextureFileCache& InTextureCache,
	const UPersistentCookerData* InShippingCookerData, const TCHAR* PlatformEngineConfigFilename)
	: Options(InOptions), LODSettings(InLODSettings), DetailMode(InDetailMode),
	  bUseTextureFileCache(bInUseTextureFileCache),
	  CookerData(InCookerData), TextureCache(InTextureCache), ShippingCookerData(InShippingCookerData),
	  BrushCollisionBytes(0), bConvertTexturePWLGamma(FALSE)
{
	if (Options.Platform == PLATFORM_Xbox360)
	{
		GConfig->GetBool(TEXT("Engine.PWLGamma"), TEXT("bShouldConvertPWLGamma"),
			bConvertTexturePWLGamma, PlatformEngineConfigFilename);
	}
}

void FCookPackageAssets::PrepareCubemapFaces(UPackage& Package) const
{
	for (TObjectIterator<UTextureCube> It; It; ++It)
	{
		UTextureCube& Cube = **It;
		if (!Cube.bIsCubemapValid)
		{
			for (INT FaceIndex = CubeFace_PosX; FaceIndex < CubeFace_MAX; ++FaceIndex)
			{
				Cube.SetFace(FaceIndex, NULL);
			}
		}
		else if (Cube.IsIn(&Package) || Cube.HasAnyFlags(RF_ForceTagExp))
		{
			for (INT FaceIndex = CubeFace_PosX; FaceIndex < CubeFace_MAX; ++FaceIndex)
			{
				UTexture2D* Face = Cube.GetFace(FaceIndex);
				if (Face && Face->GetOuter() != &Cube)
				{
					const FString Name = FString::Printf(TEXT("CubemapFace%i"), FaceIndex);
					Cube.SetFace(FaceIndex, static_cast<UTexture2D*>(
						UObject::StaticDuplicateObject(Face, Face, &Cube, *Name)));
				}
			}
		}
	}
}

void FCookPackageAssets::CookObject(UPackage& Package, UObject* Object, UBOOL bSeekFree)
{
	if (!Object || Object->HasAnyFlags(RF_Cooked))
	{
		return;
	}

	if (!Object->HasAnyFlags(RF_ClassDefaultObject))
	{
		if (UBrushComponent* Brush = Cast<UBrushComponent>(Object))
		{
			AActor* Owner = Brush->GetOwner();
			if (!Brush->IsTemplate() && Owner && Owner->IsVolumeBrush())
			{
				Brush->BuildSimpleBrushCollision();
				Brush->BuildPhysBrushData();
				for (INT HullIndex = 0; HullIndex < Brush->CachedPhysBrushData.CachedConvexElements.Num(); ++HullIndex)
				{
					BrushCollisionBytes += Brush->CachedPhysBrushData.CachedConvexElements(HullIndex).ConvexElementData.Num();
				}
			}
		}

		if (UTexture2D* Texture = Cast<UTexture2D>(Object))
		{
			CookTexture(Package, *Texture, bSeekFree);
		}
		else if (UTextureMovie* Movie = Cast<UTextureMovie>(Object))
		{
			CookMovieTexture(*Movie);
		}
		else if (USoundNodeWave* Wave = Cast<USoundNodeWave>(Object))
		{
			CookSoundNodeWave(*Wave);
		}
		else if (UParticleSystem* Particles = Cast<UParticleSystem>(Object))
		{
			CookParticleSystem(*Particles);
		}
		else if (!Cast<USkeletalMesh>(Object))
		{
			if (UStaticMesh* Mesh = Cast<UStaticMesh>(Object))
			{
				CookStaticMesh(*Mesh);
			}
			else if (UClass* Class = Cast<UClass>(Object); Class && IsConsoleCook(Options.Platform))
			{
				if (Class == AStaticMeshCollectionActor::StaticClass() || Class == AStaticLightCollectionActor::StaticClass())
				{
					Class->ClassFlags |= CLASS_Placeable;
				}
			}
			else if (UStaticMeshComponent* Component = Cast<UStaticMeshComponent>(Object))
			{
				CookStaticMeshComponent(*Component);
			}
		}
	}

	Object->StripData(Options.Platform);
	Object->SetFlags(RF_Cooked);
}

void FCookPackageAssets::CookTexture(UPackage& Package, UTexture2D& Texture, UBOOL bSeekFree) const
{
	if (Texture.IsTemplate(RF_ClassDefaultObject) || Texture.Mips.Num() == 0)
	{
		return;
	}
	if (Texture.LODGroup == TEXTUREGROUP_UI && Texture.Mips.Num() > 1)
	{
		Texture.Mips.Remove(1, Texture.Mips.Num() - 1);
	}

	INT FirstMip = Clamp(LODSettings.CalculateLODBias(&Texture), 0, Texture.Mips.Num() - 1);
	if (IsConsoleCook(Options.Platform))
	{
		CookConsoleTexture(Texture, FirstMip);
		return;
	}

	if ((bSeekFree && Texture.IsIn(&Package)) || Texture.GetOuter()->IsA(UTextureCube::StaticClass()))
	{
		Texture.NeverStream = TRUE;
	}
	FirstMip = Min(FirstMip, Texture.MipTailBaseIdx);
	for (INT Index = FirstMip; Index < Texture.Mips.Num(); ++Index)
	{
		if (!bSeekFree || Texture.NeverStream || Index >= Texture.Mips.Num() - GMinTextureResidentMipCount
			|| Index >= Texture.MipTailBaseIdx)
		{
			FTextureMipBulkData& Bulk = Texture.Mips(Index).Data;
			Bulk.Lock(LOCK_READ_WRITE);
			Bulk.Unlock();
		}
	}
}

void FCookPackageAssets::CookConsoleTexture(UTexture2D& Texture, INT FirstMip) const
{
	check(Options.TextureCooker);
	FConsoleTextureCooker& Cooker = *Options.TextureCooker;
	const UBOOL bPackMipTail = !Options.bNoPackedMipTail;
	const DWORD Flags = (bPackMipTail ? 0 : CookTextureNoPackedMip)
		| ((Texture.SRGB && bConvertTexturePWLGamma) ? CookTexturePWLGamma : 0);
	const INT MipCount = Texture.Mips.Num();
	Cooker.Init(Texture.Format, Texture.SizeX, Texture.SizeY, MipCount, Flags);
	Texture.MipTailBaseIdx = Cooker.GetMipTailBase();

	const FPixelFormatInfo& Format = GPixelFormats[Texture.Format];
	auto Pitch = [&](INT Index)
	{
		return UINT(Max(1, (Texture.SizeX >> Index) / Format.BlockSizeX) * Format.BlockBytes);
	};
	auto LockAndResize = [](FTextureMipBulkData& Bulk, INT Size)
	{
		Bulk.Lock(LOCK_READ_WRITE);
		const INT SourceSize = Bulk.GetBulkDataSize();
		BYTE* Source = static_cast<BYTE*>(Bulk.Realloc(Size));
		if (Size > SourceSize)
		{
			appMemzero(Source + SourceSize, Size - SourceSize);
		}
		return Source;
	};

	const INT TailBase = Texture.MipTailBaseIdx;
	check(TailBase >= 0);
	const INT End = bPackMipTail ? Min(MipCount, TailBase) : MipCount;
	TArray<BYTE> Cooked;
	for (INT Index = Min(FirstMip, TailBase); Index < End; ++Index)
	{
		FTextureMipBulkData& Bulk = Texture.Mips(Index).Data;
		const UINT PlatformSize = Cooker.GetMipSize(Index);
		const INT Size = PlatformSize ? PlatformSize : Bulk.GetBulkDataSize();
		Cooked.Empty(Size);
		Cooked.AddZeroed(Size);
		BYTE* Source = LockAndResize(Bulk, Size);
		Cooker.CookMip(Index, Source, Cooked.GetData(), Pitch(Index));
		appMemcpy(Source, Cooked.GetData(), Size);
		Bulk.Unlock();
	}

	if (bPackMipTail && TailBase < MipCount)
	{
		const INT TailSize = Cooker.GetMipSize(TailBase);
		Cooked.Empty(TailSize);
		Cooked.AddZeroed(TailSize);
		TArray<void*> Sources;
		TArray<UINT> Pitches;
		Sources.Reserve(MipCount - TailBase);
		Pitches.Reserve(MipCount - TailBase);
		for (INT Index = TailBase; Index < MipCount; ++Index)
		{
			Sources.AddItem(LockAndResize(Texture.Mips(Index).Data, TailSize));
			Pitches.AddItem(Pitch(Index));
		}
		Cooker.CookMipTail(Sources.GetData(), Pitches.GetData(), Cooked.GetData());
		appMemcpy(Sources(0), Cooked.GetData(), TailSize);
		for (INT Index = TailBase + 1; Index < MipCount; ++Index)
		{
			FTextureMipBulkData& Bulk = Texture.Mips(Index).Data;
			Bulk.Realloc(0);
			Bulk.Unlock();
		}
		Texture.Mips(TailBase).Data.Unlock();
	}
}

static_assert(sizeof(UParticleSystem) == 0xe4);
static_assert(offsetof(UParticleSystem, Emitters) == 0x4c);
static_assert(offsetof(UParticleSystem, ThumbnailImage) == 0xe0);
static_assert(sizeof(UParticleEmitter) == 0xd0);
static_assert(offsetof(UParticleEmitter, LODLevels) == 0x94);
static_assert(sizeof(UParticleLODLevel) == 0x94);
static_assert(offsetof(UParticleLODLevel, LevelSetting) == 0x40);
static_assert(offsetof(UParticleLODLevel, RequiredModule) == 0x48);

void FCookPackageAssets::CookParticleSystem(UParticleSystem& Particles) const
{
	Particles.ThumbnailImageOutOfDate = TRUE;
	if (UTexture2D* Thumbnail = Particles.ThumbnailImage)
	{
		Thumbnail->SetFlags(RF_NotForClient | RF_NotForServer);
		Thumbnail->ClearFlags(RF_Standalone);
	}
	Particles.ThumbnailImage = NULL;

	for (INT EmitterIndex = Particles.Emitters.Num() - 1; EmitterIndex >= 0; --EmitterIndex)
	{
		const UParticleEmitter* Emitter = Particles.Emitters(EmitterIndex);
		UBOOL bKeepEmitter = FALSE;
		if (Emitter)
		{
			for (INT LODIndex = 0; LODIndex < Emitter->LODLevels.Num(); ++LODIndex)
			{
				const UParticleLODLevel* LOD = Emitter->LODLevels(LODIndex);
				if (LOD && LOD->bEnabled)
				{
					bKeepEmitter = TRUE;
					break;
				}
			}
		}
		if (!bKeepEmitter)
		{
			Particles.Emitters.Remove(EmitterIndex);
		}
	}
}

void FCookPackageAssets::CookStaticMesh(UStaticMesh& StaticMesh) const
{
	if (Options.Platform != PLATFORM_PS3)
	{
		return;
	}

	FConsoleStaticMeshCooker& Cooker = *Options.StaticMeshCooker;
	StaticMeshCookerABI::Init(Cooker);
	for (INT LODIndex = 0; LODIndex < StaticMesh.LODModels.Num(); ++LODIndex)
	{
		FStaticMeshRenderData& LOD = StaticMesh.LODModels(LODIndex);
		for (INT ElementIndex = 0; ElementIndex < LOD.Elements.Num(); ++ElementIndex)
		{
			const FStaticMeshElement& Element = LOD.Elements(ElementIndex);
			const UINT NumIndices = Element.NumTriangles * 3;
			WORD* Output = static_cast<WORD*>(appMalloc(NumIndices * sizeof(WORD), 8));
			if (Output)
			{
				WORD* Indices = LOD.IndexBuffer.Indices.GetData() + Element.FirstIndex;
				const FStaticMeshCookElement Input = { Indices, Element.NumTriangles };
				StaticMeshCookerABI::Cook(Cooker, Input, Output);
				appMemcpy(Indices, Output, NumIndices * sizeof(WORD));
				appFree(Output);
			}
		}
	}
}

void FCookPackageAssets::CookStaticMeshComponent(UStaticMeshComponent& Component) const
{
	static const UBOOL bImposeOccluders = !ParseParam(appCmdLine(), TEXT("NOIMPOSEOCCLUDERS"));
	if (!Component.StaticMesh)
	{
		return;
	}

	if (bImposeOccluders && !Component.bUseAsOccluderAlways)
	{
		constexpr FLOAT SmallOccluderExtent = 50.0f;
		const FVector& Extent = Component.StaticMesh->Bounds.BoxExtent;
		const INT SmallAxes = (Extent.X < SmallOccluderExtent) +
			(Extent.Y < SmallOccluderExtent) + (Extent.Z < SmallOccluderExtent);
		if (SmallAxes >= 2)
		{
			Component.bUseAsOccluder = FALSE;
		}
	}

	static const UBOOL bTweakBackdrops = !ParseParam(appCmdLine(), TEXT("NOBACKDROPTWEAKS"));
	if (!bTweakBackdrops)
	{
		return;
	}

	const FString MeshName = Component.StaticMesh->GetName();
	const UBOOL bBackdrop = MeshName.StartsWith(TEXT("B_BD_"));
	const UBOOL bVista = MeshName.StartsWith(TEXT("B_VISTA"));
	const UBOOL bVistaBackdrop = MeshName.StartsWith(TEXT("VH_Backdrop"));
	const UBOOL bSkydome = MeshName.StartsWith(TEXT("L_Skydome"));
	if (bBackdrop || bVista || bVistaBackdrop || bSkydome)
	{
		Component.bAcceptsDecalsDuringGameplay = FALSE;
		Component.bCullModulatedShadowOnBackfaces = FALSE;
		Component.BlockRigidBody = FALSE;
		if (bBackdrop || bVista || bSkydome)
		{
			Component.bAcceptsDynamicLights = FALSE;
		}
		if (bVista || bVistaBackdrop)
		{
			Component.bUseAsOccluder = FALSE;
		}
	}
}

void FCookPackageAssets::CookSoundNodeWave(USoundNodeWave& Wave) const
{
	::CookSoundNodeWave(&Wave, Options.Platform);
	switch (Options.Platform)
	{
	case PLATFORM_Xbox360:
		Wave.CompressedPCData.RemoveBulkData();
		Wave.CompressedPS3Data.RemoveBulkData();
		break;
	case PLATFORM_PS3:
		Wave.CompressedPCData.RemoveBulkData();
		Wave.CompressedXbox360Data.RemoveBulkData();
		break;
	case PLATFORM_Windows:
		Wave.CompressedPS3Data.RemoveBulkData();
		Wave.CompressedXbox360Data.RemoveBulkData();
		break;
	}
}

void FCookPackageAssets::CookMovieTexture(UTextureMovie& Texture) const
{
	if (Texture.IsTemplate(RF_ClassDefaultObject) || !IsConsoleCook(Options.Platform))
	{
		return;
	}

	void* Bytes = Texture.Data.Lock(LOCK_READ_WRITE);
	const INT Size = Texture.Data.GetBulkDataSize();
	const ANSICHAR Signature[] = { 'B', 'I', 'K' };
	const UBOOL bBink = Texture.DecoderClass == UCodecMovieBink::StaticClass()
		&& (Size < ARRAY_COUNT(Signature) || !appMemcmp(Bytes, Signature, ARRAY_COUNT(Signature)));
	if (bBink)
	{
		DWORD* Words = static_cast<DWORD*>(Bytes);
		for (INT Index = 0; Index < Size / sizeof(DWORD); ++Index)
		{
			Words[Index] = BYTESWAP_ORDER32(Words[Index]);
		}
	}
	Texture.Data.Unlock();
	if (!bBink)
	{
		Texture.Data.RemoveBulkData();
	}
}

namespace
{
void IncludePCShaderMap(UObject& Owner, FMaterial* Resource, EShaderPlatform Platform)
{
	FMaterialShaderMap* Map = Resource ? Resource->GetShaderMap() : NULL;
	if (!Map || Map->GetShaderPlatform() != Platform || !Map->IsCompilationFinalized()
		|| !Map->CompiledSuccessfully() || !Map->IsComplete(Resource, FALSE))
	{
		if (Resource)
		{
			const TArray<FString>& Errors = Resource->GetCompileErrors();
			for (INT Index = 0; Index < Errors.Num(); ++Index)
			{
				warnf(NAME_Error, TEXT("%s"), *Errors(Index));
			}
		}
		appErrorf(TEXT("Invalid cooked shader map for %s on %s: resource=%d map=%d mapped platform=%s finalized=%d succeeded=%d"),
			*Owner.GetPathName(), ShaderPlatformToText(Platform), Resource != NULL, Map != NULL,
			Map ? ShaderPlatformToText(Map->GetShaderPlatform()) : TEXT("none"),
			Map && Map->IsCompilationFinalized(), Map && Map->CompiledSuccessfully());
		return;
	}
	GetLocalShaderCache(Platform)->IncludeCookedMaterialShaderMap(Map);
}

void PreparePCMaterialShaders(UObject& Object)
{
	if (Object.IsTemplate()) return;
	if (UMaterial* Material = Cast<UMaterial>(&Object))
	{
		// PC base resources render on SM3. Static permutations, including instances
		// with empty override arrays, are authored on all three retail PC profiles.
		const EShaderPlatform Platform = SP_PCD3D_SM3;
		FMaterialResource* Resource = Material->GetMaterialResource(RetailMaterialResourceSlot(Platform));
		if (Resource && (!Resource->GetShaderMap() || Resource->GetShaderMap()->GetShaderPlatform() != Platform))
		{
			Resource->InitShaderMap(Platform, RetailMaterialResourceSlot(Platform));
		}
		IncludePCShaderMap(Object, Resource, Platform);
	}
	else if (UMaterialInstance* Instance = Cast<UMaterialInstance>(&Object))
	{
		if (!Instance->bHasStaticPermutationResource) return;
		for (EShaderPlatform Platform : UE3::RetailShaderArchive::PCProfiles)
		{
			const EMaterialShaderQuality Slot = RetailMaterialResourceSlot(Platform);
			FMaterialResource* Resource = Instance->GetMaterialResource(Slot);
			if (!Resource || !Resource->GetShaderMap() || Resource->GetShaderMap()->GetShaderPlatform() != Platform)
			{
				Instance->CacheResourceShaders(Platform, FALSE, FALSE, FALSE);
				Resource = Instance->GetMaterialResource(Slot);
			}
			if (Resource && !Resource->GetShaderMap() && Instance->StaticParameters[Slot])
			{
				UShaderCache* Reference = GetReferenceShaderCache(Platform);
				if (Reference && Reference->FindEmptyPermutation(*Instance->StaticParameters[Slot])) continue;
			}
			IncludePCShaderMap(Object, Resource, Platform);
		}
	}
	else if (ATerrain* Terrain = Cast<ATerrain>(&Object))
	{
		const EShaderPlatform Platform = SP_PCD3D_SM3;
		const TArray<FTerrainMaterialResource*> Resources(Terrain->GetCachedTerrainMaterials(Platform));
		for (INT Index = 0; Index < Resources.Num(); ++Index)
		{
			if (FTerrainMaterialResource* Resource = Resources(Index))
			{
				Resource->InitShaderMap(Platform, RetailMaterialResourceSlot(Platform));
				IncludePCShaderMap(Object, Resource, Platform);
			}
		}
	}
}
}

void FCookPackageAssets::PrepareForSaving(UPackage& Package, UObject& Object, UBOOL bSeekFree,
	UBOOL bTextureOnly, UShaderCache* ShaderCache)
{
	if (UTexture2D* Texture = Cast<UTexture2D>(&Object); Texture && !Texture->HasAnyFlags(RF_ClassDefaultObject))
	{
		PrepareTextureForSaving(Package, *Texture, bSeekFree, bTextureOnly);
	}

	if (Options.Platform == PLATFORM_Windows)
	{
		PreparePCMaterialShaders(Object);
	}
	else if (ATerrain* Terrain = Cast<ATerrain>(&Object))
	{
		CompileTerrainShaders(*Terrain, ShaderCache);
	}
	else if (UMaterial* Material = Cast<UMaterial>(&Object))
	{
		CompileMaterialShaders(*Material, ShaderCache);
	}
	else if (UMaterialInstance* Instance = Cast<UMaterialInstance>(&Object))
	{
		CompileMaterialInstanceShaders(*Instance, ShaderCache);
	}

	if (IsConsoleCook(GCookingTarget))
	{
		if (UMaterialExpression* Expression = Cast<UMaterialExpression>(&Object);
			Expression && !Expression->IsTemplate() && !Expression->bIsParameterExpression)
		{
			Expression->SetFlags(RF_NotForClient | RF_NotForServer | RF_NotForEdit);
		}
		if (UStaticMeshComponent* Component = Cast<UStaticMeshComponent>(&Object);
			Component && Component->DetailMode > DetailMode)
		{
			Component->StaticMesh = NULL;
		}
	}
}

void FCookPackageAssets::PrepareTextureForSaving(UPackage& Package, UTexture2D& Texture,
	UBOOL bSeekFree, UBOOL bTextureOnly)
{
	const INT MipCount = Texture.Mips.Num();
	const INT FirstMip = Min(Clamp(LODSettings.CalculateLODBias(&Texture), 0, MipCount - 1),
		Texture.MipTailBaseIdx);
	const INT FirstResidentMip = MipCount - GMinTextureResidentMipCount;
	const UBOOL bStreamedLightmap = IsRetailLightMapStreamingEnabled() && Texture.LODGroup == TEXTUREGROUP_LightAndShadowMap;

	if ((bSeekFree && Texture.IsIn(&Package) && !bStreamedLightmap)
		|| Texture.GetOuter()->IsA(UTextureCube::StaticClass()))
	{
		Texture.NeverStream = TRUE;
	}

	const ECompressionFlags Compression = Options.Platform == PLATFORM_PS3 ? COMPRESS_ZLIB : COMPRESS_LZO;
	UBOOL bExternalMips = FALSE;
	for (INT Index = MipCount - 1; Index >= 0; --Index)
	{
		FTextureMipBulkData& Bulk = Texture.Mips(Index).Data;
		const UBOOL bSeparate = bSeekFree && !Texture.NeverStream && Index < FirstResidentMip
			&& Index < Texture.MipTailBaseIdx;
		const UBOOL bSkipTextureOnlyMip = bUseTextureFileCache && bTextureOnly
			&& (Texture.NeverStream || Index >= FirstResidentMip);
		if (Index < FirstMip || Index > Texture.MipTailBaseIdx || bSkipTextureOnlyMip)
		{
			Bulk.StoreInSeparateFile(TRUE, BULKDATA_Unused, 0, INDEX_NONE, INDEX_NONE);
		}
		else if (bSeparate)
		{
			const FString MipName = FString::Printf(TEXT("MipLevel_%i"), Index);
			const FCookedBulkDataInfo* Info = CookerData.GetBulkDataInfo(&Texture, *MipName);
			bExternalMips = TRUE;
			if (bStreamedLightmap)
			{
				Texture.TextureFileCacheName = GetTextureCacheName(Texture);
				Bulk.StoreCompressedOnDisk(Compression);
				StoreTextureMip(Texture, Index, Info, TRUE);
				const FCookedBulkDataInfo Saved = {
					Bulk.GetSavedBulkDataFlags() & ~BULKDATA_StoreInSeparateFile,
					Bulk.GetSavedElementCount(),
					Bulk.GetSavedBulkDataOffsetInFile(),
					Bulk.GetSavedBulkDataSizeOnDisk(),
					Texture.TextureFileCacheName
				};
				CookerData.SetBulkDataInfo(&Texture, *MipName, Saved);
			}
			else if (Info)
			{
				Bulk.StoreInSeparateFile(TRUE, Info->SavedBulkDataFlags, Info->SavedElementCount,
					Info->SavedBulkDataOffsetInFile, Info->SavedBulkDataSizeOnDisk);
			}
		}
		else
		{
			Bulk.StoreInSeparateFile(FALSE);
		}
		Bulk.StoreCompressedOnDisk(bSeekFree && !bSeparate ? COMPRESS_None : Compression);
	}
	if (bSeekFree && bStreamedLightmap && Texture.IsIn(&Package) && !bExternalMips)
	{
		Texture.NeverStream = TRUE;
	}
	Texture.TextureFileCacheName = bUseTextureFileCache && !Texture.NeverStream
		? GetTextureCacheName(Texture) : NAME_None;
}

FName FCookPackageAssets::GetTextureCacheName(UTexture2D& Texture) const
{
	FString BaseName;
	switch (Texture.LODGroup)
	{
	case TEXTUREGROUP_Character:
	case TEXTUREGROUP_CharacterNormalMap:
	case TEXTUREGROUP_CharacterSpecular:
		BaseName = TEXT("CharTextures");
		break;
	case TEXTUREGROUP_LightAndShadowMap:
		if (IsRetailLightMapStreamingEnabled())
		{
			BaseName = Texture.GetOutermost()->GetName();
			const INT Separator = BaseName.InStr(TEXT("_"));
			if (Separator > 0)
			{
				BaseName = BaseName.Left(Separator);
			}
			break;
		}
		// Fall through to the shared texture cache when light maps do not stream.
		[[fallthrough]];
	default:
		BaseName = TEXT("Textures");
		break;
	}

	UBOOL bInShippingCache = FALSE;
	if (ShippingCookerData)
	{
		const INT RetainedMipCount = 12;
		for (INT Index = 0; Index < RetainedMipCount && !bInShippingCache; ++Index)
		{
			bInShippingCache = ShippingCookerData->GetBulkDataInfo(&Texture, *FString::Printf(TEXT("MipLevel_%i"), Index)) != NULL;
		}
	}
	if (!bInShippingCache && Options.bCookUserMod && Options.Platform == PLATFORM_PS3 && Options.UserModName.Len())
	{
		BaseName += TEXT("_");
		BaseName += Options.UserModName;
	}
	return FName(*BaseName);
}

void FCookPackageAssets::StoreTextureMip(UTexture2D& Texture, INT MipIndex, const FCookedBulkDataInfo* Previous,
	UBOOL bStoreInSeparateFile)
{
	FArchive* Archive = TextureCache.GetArchive(Texture.TextureFileCacheName);
	if (!Archive)
	{
		return;
	}

	const UBOOL bByteSwap = IsConsoleCook(Options.Platform);
	FTextureMipBulkData& Bulk = Texture.Mips(MipIndex).Data;
	TArray<BYTE> Payload;
	FMemoryWriter Writer(Payload, TRUE);
	Writer.SetByteSwapping(bByteSwap);
	Bulk.SetBulkDataFlags(BULKDATA_StoreOnlyPayload);
	Bulk.Serialize(Writer, &Texture, INDEX_NONE);
	check(!Writer.IsError());

	if (Previous)
	{
		const INT OldSpan = Align(Previous->SavedBulkDataSizeOnDisk, DVD_ECC_BLOCK_SIZE);
		if (OldSpan >= Align(Payload.Num(), DVD_ECC_BLOCK_SIZE))
		{
			Archive->Seek(Previous->SavedBulkDataOffsetInFile);
		}
		else
		{
			CookerData.AddTextureFileCacheWaste(OldSpan);
		}
	}

	Bulk.StoreInSeparateFile(bStoreInSeparateFile, Bulk.GetSavedBulkDataFlags() & ~BULKDATA_StoreOnlyPayload,
		Bulk.GetElementCount(), Archive->Tell(), Payload.Num());
	Archive->Serialize(Payload.GetData(), Payload.Num());
	const INT End = Archive->Tell();
	const INT Padding = Align(End, DVD_ECC_BLOCK_SIZE) - End;
	if (Padding)
	{
		static BYTE Zero[DVD_ECC_BLOCK_SIZE] = {};
		Archive->Serialize(Zero, Padding);
	}
	Archive->Seek(Archive->TotalSize());
	Bulk.ClearBulkDataFlags(BULKDATA_StoreOnlyPayload);

}

UBOOL FCookPackageAssets::WriteTextureOnlyExports(UPackage& Package)
{
	UBOOL bWrotePayload = FALSE;
	for (TObjectIterator<UTexture2D> It; It; ++It)
	{
		UTexture2D& Texture = **It;
		if (Texture.HasAnyFlags(RF_ClassDefaultObject) || !Texture.IsIn(&Package))
		{
			continue;
		}

		for (INT MipIndex = 0; MipIndex < Texture.Mips.Num(); ++MipIndex)
		{
			if (!Texture.Mips(MipIndex).Data.IsStoredInSeparateFile())
			{
				const FString MipName = FString::Printf(TEXT("MipLevel_%i"), MipIndex);
				StoreTextureMip(Texture, MipIndex, CookerData.GetBulkDataInfo(&Texture, *MipName), FALSE);
				bWrotePayload = TRUE;
			}
		}
	}
	return bWrotePayload;
}

void FCookPackageAssets::TrackHandledMaterial(UObject& Object)
{
	if (Cast<UMaterial>(&Object) || Cast<UMaterialInstance>(&Object))
	{
		HandledShaderMaterials.Add(&Object);
	}
}

void FCookPackageAssets::FinishSeekFreeExports(UBOOL bMarkSavedObjects, UShaderCache* ShaderCache)
{
	for (FObjectIterator It; It; ++It)
	{
		UObject& Object = **It;
		if (bMarkSavedObjects && Object.HasAnyFlags(RF_Saved))
		{
			Object.SetFlags(RF_MarkedByCooker);
		}
		Object.ClearFlags(RF_ForceTagExp | RF_Saved);
		if (bMarkSavedObjects && ShaderCache)
		{
			TrackHandledMaterial(Object);
		}
	}
}

void FCookPackageAssets::MarkStartupObjects()
{
	for (FObjectIterator It; It; ++It)
	{
		UObject& Object = **It;
		Object.SetFlags(RF_MarkedByCooker);
		TrackHandledMaterial(Object);
	}
}

void FCookPackageAssets::CompileTerrainShaders(ATerrain& Terrain, UShaderCache* ShaderCache) const
{
	if (!ShaderCache)
	{
		return;
	}

	const EShaderPlatform Platform = Options.ShaderPlatform;
	const EMaterialShaderQuality Slot = RetailMaterialResourceSlot(Platform);
	const TArray<FTerrainMaterialResource*> Materials(Terrain.GetCachedTerrainMaterials(Platform));
	for (INT Index = 0; Index < Materials.Num(); ++Index)
	{
		if (FTerrainMaterialResource* Resource = Materials(Index))
		{
			FStaticParameterSet Parameters(Resource->GetId());
			TRefCountPtr<FMaterialShaderMap> ShaderMap;
			if (Resource->Compile(&Parameters, Platform, Slot, ShaderMap, FALSE, FALSE))
			{
				ShaderCache->AddMaterialShaderMap(ShaderMap);
			}
		}
	}
}

void FCookPackageAssets::CompileMaterialShaders(UMaterial& Material, UShaderCache* ShaderCache) const
{
	if (!ShaderCache || Material.HasAnyFlags(RF_ClassDefaultObject) || HandledShaderMaterials.Contains(&Material))
	{
		return;
	}
	const EMaterialShaderQuality ResourceSlot = RetailMaterialResourceSlot(Options.ShaderPlatform);
	FMaterialResource* Resource = Material.GetMaterialResource(ResourceSlot);
	FStaticParameterSet StaticParameters(Resource->GetId());
	TRefCountPtr<FMaterialShaderMap> ShaderMap;
	if (Resource->Compile(&StaticParameters, Options.ShaderPlatform, ResourceSlot, ShaderMap, FALSE, FALSE))
	{
		ShaderCache->AddMaterialShaderMap(ShaderMap);
	}
}

void FCookPackageAssets::CompileMaterialInstanceShaders(UMaterialInstance& Instance, UShaderCache* ShaderCache) const
{
	if (!ShaderCache || Instance.HasAnyFlags(RF_ClassDefaultObject) || !Instance.bHasStaticPermutationResource
		|| HandledShaderMaterials.Contains(&Instance))
	{
		return;
	}
	Instance.CacheResourceShaders(Options.ShaderPlatform, FALSE, FALSE, FALSE);
	FMaterialResource* Resource = Instance.GetMaterialResource(RetailMaterialResourceSlot(Options.ShaderPlatform));
	TRefCountPtr<FMaterialShaderMap> ShaderMap = Resource->GetShaderMap();
	if (ShaderMap)
	{
		ShaderCache->AddMaterialShaderMap(ShaderMap);
	}
}
}
