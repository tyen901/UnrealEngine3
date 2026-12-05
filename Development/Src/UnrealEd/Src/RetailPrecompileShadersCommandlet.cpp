#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"
#include "GlobalShader.h"
#include "MaterialShared.h"
#include "ShaderCache.h"
#include "ShaderCompiler.h"
#include "UnConsoleSupportContainer.h"
#include "UnTerrain.h"

namespace UE3::RetailEditor
{
BEGIN_COMMANDLET(PrecompileShaders,Editor)
	FString ForceName;
	TArray<EShaderPlatform> ShaderPlatforms;

	UBOOL ProcessObject(UObject& Object, UBOOL bEditorOnly);
	UBOOL CompileMaterial(FMaterial& Material, EShaderPlatform Platform, UBOOL bForceCompile,
		const FString& Name);
END_COMMANDLET
IMPLEMENT_CLASS(UPrecompileShadersCommandlet)
static_assert(sizeof(UPrecompileShadersCommandlet) == 0x94);

namespace
{
UBOOL IsConsolePlatform(EShaderPlatform Platform)
{
	return Platform == SP_PS3 || Platform == SP_XBOXD3D;
}

FConsoleShaderPrecompiler* FindConsolePrecompiler(EShaderPlatform Platform)
{
	const TCHAR* PlatformName = Platform == SP_PS3 ? TEXT("PS3") : TEXT("Xbox360");
	FConsoleSupportContainer* Supports = FConsoleSupportContainer::GetConsoleSupportContainer();
	Supports->LoadAllConsoleSupportModules(PlatformName);
	FConsoleSupport* Support = Supports->GetConsoleSupport(PlatformName);
	return Support ? Support->GetGlobalShaderPrecompiler() : NULL;
}

UBOOL ReportMaterialErrors(const FMaterial& Material, EShaderPlatform Platform, const FString& Name)
{
	warnf(NAME_Error, TEXT("Failed to compile %s for %s"), *Name, ShaderPlatformToText(Platform));
	const TArray<FString>& Errors = Material.GetCompileErrors();
	for (INT Index = 0; Index < Errors.Num(); ++Index)
	{
		warnf(NAME_Warning, TEXT("  %s"), *Errors(Index));
	}
	return FALSE;
}
}

UBOOL UPrecompileShadersCommandlet::CompileMaterial(FMaterial& Material, EShaderPlatform Platform,
	UBOOL bForceCompile, const FString& Name)
{
	FStaticParameterSet Parameters(Material.GetId());
	TRefCountPtr<FMaterialShaderMap> ShaderMap;
	if (!Material.Compile(&Parameters, Platform, RetailMaterialResourceSlot(Platform), ShaderMap, bForceCompile))
	{
		return ReportMaterialErrors(Material, Platform, Name);
	}
	return TRUE;
}

UBOOL UPrecompileShadersCommandlet::ProcessObject(UObject& Object, UBOOL bEditorOnly)
{
	if (Object.IsTemplate())
	{
		return TRUE;
	}

	const FString Path = Object.GetPathName();
	const UBOOL bForceCompile = ForceName.Len() != 0 && Path.ToUpper().InStr(ForceName) != INDEX_NONE;
	UBOOL bSucceeded = TRUE;
	for (INT Index = 0; Index < ShaderPlatforms.Num(); ++Index)
	{
		const EShaderPlatform Platform = ShaderPlatforms(Index);
		if (bEditorOnly && IsConsolePlatform(Platform))
		{
			continue;
		}
		const EMaterialShaderQuality Quality = RetailMaterialResourceSlot(Platform);
		if (UMaterial* Material = Cast<UMaterial>(&Object))
		{
			if (FMaterialResource* Resource = Material->GetMaterialResource(Quality))
			{
				bSucceeded &= CompileMaterial(*Resource, Platform, bForceCompile, Path);
			}
		}
		else if (UMaterialInstance* Instance = Cast<UMaterialInstance>(&Object))
		{
			if (!Instance->bHasStaticPermutationResource)
			{
				continue;
			}
			Instance->CacheResourceShaders(Platform, bForceCompile, FALSE, FALSE);
			FMaterialResource* Resource = Instance->GetMaterialResource(Quality);
			if (!Resource)
			{
				warnf(NAME_Error, TEXT("Missing shader resource for %s"), *Path);
				bSucceeded = FALSE;
			}
			else if (!Resource->GetShaderMap())
			{
				bSucceeded &= ReportMaterialErrors(*Resource, Platform, Path);
			}
		}
		else if (ATerrain* Terrain = Cast<ATerrain>(&Object))
		{
			const TArray<FTerrainMaterialResource*>& Materials = Terrain->GetCachedTerrainMaterials(Platform);
			for (INT MaterialIndex = 0; MaterialIndex < Materials.Num(); ++MaterialIndex)
			{
				if (FTerrainMaterialResource* Resource = Materials(MaterialIndex))
				{
					bSucceeded &= CompileMaterial(*Resource, Platform, FALSE,
						FString::Printf(TEXT("%s[%d]"), *Path, MaterialIndex));
				}
			}
		}
	}
	return bSucceeded;
}

INT UPrecompileShadersCommandlet::Main(const FString& Params)
{
	FString PlatformName, SinglePackage;
	if (!Parse(*Params, TEXT("PLATFORM="), PlatformName))
	{
		warnf(NAME_Error, TEXT("Usage: PrecompileShaders PLATFORM=<PC|PC_SM2|PC_SM3|PC_SM4|ALLPC|PS3|XBOX360|ALL> [PACKAGE=<name>] [-depends] [-refcache] [-skipmaps]"));
		return 1;
	}
	PlatformName = PlatformName.ToUpper();
	const UBOOL bAll = PlatformName == TEXT("ALL");
	const UBOOL bAllPC = bAll || PlatformName == TEXT("ALLPC");
	ShaderPlatforms.Empty();
	if (bAll || PlatformName == TEXT("PS3"))
	{
		ShaderPlatforms.AddItem(SP_PS3);
	}
	if (bAll || PlatformName == TEXT("XENON") || PlatformName == TEXT("XBOX360"))
	{
		ShaderPlatforms.AddItem(SP_XBOXD3D);
	}
	if (bAllPC || PlatformName == TEXT("PC") || PlatformName == TEXT("PC_SM3"))
	{
		ShaderPlatforms.AddItem(SP_PCD3D_SM3);
	}
	if (bAllPC || PlatformName == TEXT("PC_SM2"))
	{
		ShaderPlatforms.AddItem(SP_PCD3D_SM2);
	}
	if (bAllPC || PlatformName == TEXT("PC_SM4"))
	{
		ShaderPlatforms.AddItem(SP_PCD3D_SM4);
	}
	if (!ShaderPlatforms.Num())
	{
		warnf(NAME_Error, TEXT("Unknown shader platform %s"), *PlatformName);
		return 1;
	}

	TArray<FString> Filenames;
	const UBOOL bSinglePackage = Parse(*Params, TEXT("PACKAGE="), SinglePackage);
	if (bSinglePackage)
	{
		FString Filename;
		if (!GPackageFileCache->FindPackageFile(*SinglePackage, NULL, Filename))
		{
			warnf(NAME_Error, TEXT("Failed to find package %s"), *SinglePackage);
			return 1;
		}
		Filenames.AddItem(Filename);
	}
	else
	{
		Filenames = GPackageFileCache->GetPackageFileList();
	}

	UBOOL bSucceeded = TRUE;
	FConsoleShaderPrecompiler* PreviousPrecompilers[SP_NumPlatforms] = {};
	for (INT Index = 0; Index < ShaderPlatforms.Num(); ++Index)
	{
		const EShaderPlatform Platform = ShaderPlatforms(Index);
		if (IsConsolePlatform(Platform))
		{
			FConsoleShaderPrecompiler* Precompiler = FindConsolePrecompiler(Platform);
			if (!Precompiler)
			{
				warnf(NAME_Error, TEXT("No console shader precompiler is available for %s"), ShaderPlatformToText(Platform));
				ShaderPlatforms.Remove(Index--);
				bSucceeded = FALSE;
				continue;
			}
			PreviousPrecompilers[Platform] = GConsoleShaderPrecompilers[Platform];
			GConsoleShaderPrecompilers[Platform] = Precompiler;
		}
		GetLocalShaderCache(Platform);
		VerifyGlobalShaders(Platform);
	}
	if (!ShaderPlatforms.Num())
	{
		return 1;
	}

	ForceName.Empty();
	Parse(*Params, TEXT("FORCE="), ForceName);
	ForceName = ForceName.ToUpper();
	const UBOOL bDependencies = bSinglePackage && ParseParam(*Params, TEXT("depends"));
	const UBOOL bSkipMaps = ParseParam(*Params, TEXT("skipmaps"));
	const UBOOL bReferenceCache = ParseParam(*Params, TEXT("refcache"));
	TArray<FString> EditorOnlyPackages;
	GConfig->GetArray(TEXT("Editor.EditorEngine"), TEXT("EditorOnlyContentPackages"), EditorOnlyPackages, GEngineIni);

	for (INT PackageIndex = 0; PackageIndex < Filenames.Num(); ++PackageIndex)
	{
		const FFilename Filename(Filenames(PackageIndex));
		const FString BaseName = Filename.GetBaseFilename();
		if (BaseName.InStr(TEXT("ShaderCache")) != INDEX_NONE || (bSkipMaps && Filename.GetExtension() == FURL::DefaultMapExt))
		{
			continue;
		}

		const UBOOL bEditorOnly = EditorOnlyPackages.ContainsItem(BaseName);
		BeginLoad();
		ULinkerLoad* Linker = GetPackageLinker(NULL, *Filename, LOAD_None, NULL, NULL);
		EndLoad();
		if (!Linker)
		{
			warnf(NAME_Error, TEXT("Could not load shader package %s"), *Filename);
			bSucceeded = FALSE;
			continue;
		}

		UBOOL bFullLoad = bDependencies;
		for (INT ExportIndex = 0; !bFullLoad && ExportIndex < Linker->ExportMap.Num(); ++ExportIndex)
		{
			bFullLoad = Linker->GetExportClassName(ExportIndex) == ATerrain::StaticClass()->GetFName();
		}

		if (bFullLoad)
		{
			UPackage* Package = LoadPackage(NULL, *Filename, LOAD_None);
			if (Package)
			{
				for (FObjectIterator It; It; ++It)
				{
					UObject* Object = *It;
					const UBOOL bInPackage = Object->IsIn(Package);
					if ((bInPackage || bDependencies) &&
						(Object->IsA(UMaterial::StaticClass()) || Object->IsA(UMaterialInstance::StaticClass()) ||
						 (bInPackage && Object->IsA(ATerrain::StaticClass()))))
					{
						bSucceeded &= ProcessObject(*Object, bEditorOnly);
					}
				}
			}
			else
			{
				bSucceeded = FALSE;
			}
		}
		else
		{
			for (INT ExportIndex = 0; ExportIndex < Linker->ExportMap.Num(); ++ExportIndex)
			{
				const FString ClassPath = Linker->GetExportClassPackage(ExportIndex).ToString() +
					TEXT(".") + Linker->GetExportClassName(ExportIndex).ToString();
				UClass* ObjectClass = LoadObject<UClass>(NULL, *ClassPath, NULL, LOAD_None, NULL);
				if (ObjectClass && (ObjectClass->IsChildOf(UMaterial::StaticClass()) ||
					ObjectClass->IsChildOf(UMaterialInstance::StaticClass())))
				{
					UObject* Object = LoadObject<UObject>(NULL, *Linker->GetExportPathName(ExportIndex), *Filename, LOAD_None, NULL);
					if (Object)
					{
						bSucceeded &= ProcessObject(*Object, bEditorOnly);
					}
					else
					{
						bSucceeded = FALSE;
					}
				}
			}
		}
		SaveLocalShaderCaches();
		CollectGarbage(RF_Native);
	}

	SaveLocalShaderCaches();
	for (INT Index = 0; Index < ShaderPlatforms.Num(); ++Index)
	{
		const EShaderPlatform Platform = ShaderPlatforms(Index);
		if (bReferenceCache)
		{
			GetLocalShaderCache(Platform)->MarkDirty();
			SaveLocalShaderCache(Platform, *GetReferenceShaderCacheFilename(Platform));
		}
		if (IsConsolePlatform(Platform))
		{
			GConsoleShaderPrecompilers[Platform] = PreviousPrecompilers[Platform];
		}
	}
	return bSucceeded ? 0 : 1;
}

UClass* StaticClassPrecompileShadersCommandlet() { return UPrecompileShadersCommandlet::StaticClass(); }
}
#endif
