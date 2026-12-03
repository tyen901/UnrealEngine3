/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineSoundClasses.h"
#include "EngineTextureClasses.h"
#include "ShaderCache.h"
#include "UnNet.h"
#include "../Inc/CookPackageAssets.h"
#include "../Inc/CookPackageInputs.h"
#include "../Inc/CookPackageIO.h"
#include "../Inc/CookPackagesMain.h"
#include "../Inc/CookPackagesOptions.h"
#include "../Inc/CookerTextureFileCache.h"
#include "../Inc/PersistentCookerData.h"

namespace UE3::RetailEditor
{
namespace
{
UBOOL HasLocalizedExports(UPackage& Package)
{
	for (FObjectIterator It; It; ++It)
	{
		UObject* Object = *It;
		if (Object->IsLocalizedResource() && (Object->IsIn(&Package) || Object->HasAnyFlags(RF_ForceTagExp))
			&& !Object->HasAnyFlags(RF_MarkedByCooker))
		{
			return TRUE;
		}
	}
	return FALSE;
}

UBOOL HasSourceExportsForLanguage(UPackage& Package, const TCHAR* Language)
{
	for (FObjectIterator It; It; ++It)
	{
		UObject* Object = *It;
		if (!Object->IsLocalizedResource() || !(Object->IsIn(&Package) || Object->HasAnyFlags(RF_ForceTagExp))
			|| Object->HasAnyFlags(RF_MarkedByCooker))
		{
			continue;
		}

		const FString SourcePackageName = Object->GetOutermost()->GetName();
		FString SourceFilename;
		if (GPackageFileCache->FindPackageFile(*SourcePackageName, NULL, SourceFilename))
		{
			const FFilename PackageName = FPackageFileCache::PackageFromPath(*SourcePackageName);
			if (SourceFilename.InStr(PackageName.GetLocalizedFilename(Language), FALSE, TRUE) != INDEX_NONE)
			{
				return TRUE;
			}
		}
	}
	return FALSE;
}

class FTextureOnlyCookExports
{
public:
	FTextureOnlyCookExports(const FOpenCookPackage& Work, UBOOL bConsoleCook)
		: bContainsTextures(FALSE)
	{
		if (Work.bStripEverythingButTextures)
		{
			for (FObjectIterator It; It; ++It)
			{
				UObject* Object = *It;
				const UBOOL bTexture = Object->IsA(UTexture2D::StaticClass())
					&& (!bConsoleCook || !Object->HasAllFlags(RF_NotForClient | RF_NotForServer));
				if (bTexture)
				{
					if (Object->IsIn(Work.Package))
					{
						bContainsTextures = TRUE;
						if (!Object->HasAnyFlags(RF_Standalone))
						{
							PromotedTextures.AddItem(Object);
							Object->SetFlags(RF_Standalone);
						}
					}
				}
				else if (Object->HasAnyFlags(RF_Standalone))
				{
					StrippedObjects.AddItem(Object);
					Object->ClearFlags(RF_Standalone);
				}
			}
		}
	}

	~FTextureOnlyCookExports()
	{
		for (INT Index = 0; Index < StrippedObjects.Num(); ++Index)
		{
			StrippedObjects(Index)->SetFlags(RF_Standalone);
		}
		for (INT Index = 0; Index < PromotedTextures.Num(); ++Index)
		{
			PromotedTextures(Index)->ClearFlags(RF_Standalone);
		}
	}

	UBOOL bContainsTextures;

private:
	TArray<UObject*> StrippedObjects;
	TArray<UObject*> PromotedTextures;
};

class FMultiplayerSoundReferences : public FArchive
{
public:
	FMultiplayerSoundReferences(TArray<UObject*>& InReferences, const TArray<FString>& InAllowedPackages)
		: References(InReferences), AllowedPackages(InAllowedPackages)
	{
		ArIsObjectReferenceCollector = TRUE;
		ArIsPersistent = TRUE;
	}

	FArchive& operator<<(UObject*& Object) override
	{
		if (Object && (!AllowedPackages.Num() || AllowedPackages.ContainsItem(Object->GetOutermost()->GetName()))
			&& !References.ContainsItem(Object))
		{
			References.AddItem(Object);
			if (AllowedPackages.Num())
			{
				Object->Serialize(*this);
			}
		}
		return *this;
	}

private:
	TArray<UObject*>& References;
	const TArray<FString>& AllowedPackages;
};

void GetMultiplayerSoundObjects(const TArray<FString>& CueNames, TArray<FString>& ObjectNames)
{
	TArray<USoundCue*> Cues;
	for (INT CueIndex = 0; CueIndex < CueNames.Num(); ++CueIndex)
	{
		const TCHAR* Name = *CueNames(CueIndex);
		USoundCue* Cue = FindObject<USoundCue>(NULL, Name);
		if (!Cue)
		{
			Cue = LoadObject<USoundCue>(NULL, Name, NULL, LOAD_None, NULL);
		}
		if (Cue)
		{
			Cues.AddItem(Cue);
		}
	}

	TArray<FString> SoundPackages;
	const FConfigSection* Section = GConfig->GetSectionPrivate(TEXT("Cooker.MPSoundCuePackages"), FALSE, TRUE, GEditorIni);
	if (Section)
	{
		for (FConfigSectionMap::TConstIterator It(*Section); It; ++It)
		{
			FString Filename;
			if (GPackageFileCache->FindPackageFile(*It.Value(), NULL, Filename))
			{
				SoundPackages.AddUniqueItem(It.Value());
			}
		}
	}

	TArray<UObject*> References;
	FMultiplayerSoundReferences Collector(References, SoundPackages);
	for (INT CueIndex = 0; CueIndex < Cues.Num(); ++CueIndex)
	{
		Cues(CueIndex)->Serialize(Collector);
	}

	ObjectNames = CueNames;
	for (INT ObjectIndex = 0; ObjectIndex < References.Num(); ++ObjectIndex)
	{
		const UObject* Object = References(ObjectIndex);
		if (!Object->HasAnyFlags(RF_Transient) && !Object->IsIn(UObject::GetTransientPackage()))
		{
			ObjectNames.AddItem(Object->GetPathName());
		}
	}
}
}

FCookPackagesMain::FCookPackagesMain(const FCookPackagesOptions& Options, FCookPackageSelection& Selection,
	const TArray<FString>& StandardCookTokens, const TCHAR* PlatformEngineConfigFilename,
	UPersistentCookerData& CookerData)
	: StartupPackage(NULL)
	, StartupReferencer(NULL)
	, bSerializeStartupPackagesFromMemory(FALSE)
	, bUseTextureFileCache(FALSE)
	, bEnableLightMapStreaming(FALSE)
	, bCookingPS3UserMod(FALSE)
	, FirstPackageToProcess(0)
{
	if (Options.bCookUserMod)
	{
		for (FObjectIterator It; It; ++It)
		{
			It->SetFlags(RF_MarkedByCooker);
		}
	}

	if (!Options.bCookUserMod)
	{
		Selection.InitializeStandardCook(Options, StandardCookTokens, PlatformEngineConfigFilename);
	}
	GConfig->GetBool(TEXT("TextureStreaming"), TEXT("UseTextureFileCache"),
		bUseTextureFileCache, PlatformEngineConfigFilename);
	GConfig->GetBool(TEXT("TextureStreaming"), TEXT("EnableLightMapStreaming"), bEnableLightMapStreaming, GEngineIni);
	if (Options.bIniFilesOnly || Options.bMergeJobs)
	{
		return;
	}
	Plan = GeneratePackageList(Options, FCookPackageInputs(Options, PlatformEngineConfigFilename), Selection, CookerData);
	if (Selection.bCookSeparateSharedMPResources)
	{
		const FConfigSection* Section = GConfig->GetSectionPrivate(TEXT("Cooker.MPSoundCues"), FALSE, TRUE, GEditorIni);
		if (Section)
		{
			for (FConfigSectionMap::TConstIterator It(*Section); It; ++It)
			{
				MultiplayerSoundCues.AddUniqueItem(It.Value());
			}
		}
		if (MultiplayerSoundCues.Num())
		{
			GetMultiplayerSoundObjects(MultiplayerSoundCues, MultiplayerSoundObjects);
		}
	}

	GConfig->GetBool(TEXT("Engine.StartupPackages"), TEXT("bSerializeStartupPackagesFromMemory"),
		bSerializeStartupPackagesFromMemory, PlatformEngineConfigFilename);

	const FString StartupName = FString(TEXT("Startup_")) + UObject::GetLanguage();
	StartupPackage = UObject::CreatePackage(NULL, *StartupName);
	StartupPackage->AddToRoot();
	StartupPackage->MakeNewGuid();
	StartupReferencer = ConstructObject<UObjectReferencer>(UObjectReferencer::StaticClass(),
		StartupPackage, NAME_None, RF_Cooked);
	StartupReferencer->AddToRoot();

	GConfig->Parse1ToNSectionOfNames(TEXT("Engine.PackagesToForceCookPerMap"), TEXT("Map"), TEXT("Package"),
		PackagesToForceCookPerMap, PlatformEngineConfigFilename);

	bCookingPS3UserMod = Options.bCookUserMod && Options.Platform == PLATFORM_PS3;
	FirstPackageToProcess = Options.bSkipNotRequiredPackages ? Plan.FirstRequiredPackage : 0;
}

ECookPackageOpen FCookPackagesMain::OpenNextStandardPackage(const FCookPackagesOptions& Options,
	UGuidCache& GuidCache, FCookPackageAssets& Assets, INT& PackageIndex, FOpenCookPackage& Result)
{
	check(!Options.bCookUserMod);
	PackageIndex = Max(PackageIndex, FirstPackageToProcess);
	if (PackageIndex >= Plan.Packages.Num())
	{
		return ECookPackageOpen::Finished;
	}

	const INT FirstIndex = PackageIndex;
	const FPackageToCook& First = Plan.Packages(PackageIndex);
	Result = FOpenCookPackage();
	Result.SourcePackageIndex = FirstIndex;
	Result.SourceFilename = First.SourceFilename;
	Result.DestinationFilename = First.DestinationFilename;
	Result.bSeekFree = First.bSeekFree;
	Result.bNativeScript = First.bNativeScript;
	Result.bStartup = First.bStartup;
	Result.bStandaloneSeekFree = First.bStandaloneSeekFree;
	Result.bNeverCompress = First.bNeverCompress;
	Result.bStripEverythingButTextures = FirstIndex < Plan.FirstRequiredPackage && Options.Platform != PLATFORM_Windows;
	Result.bFullyCompressed = bSerializeStartupPackagesFromMemory && (First.bNativeScript || First.bStartup);
	Result.bSeparateMultiplayerMap = Plan.FirstMultiplayerMapPackage != INDEX_NONE
		&& FirstIndex >= Plan.FirstMultiplayerMapPackage;

	CollectCookerGarbage();
	SaveLocalShaderCaches();

	if (FirstIndex == Plan.FirstMultiplayerMapPackage)
	{
		return ECookPackageOpen::MultiplayerResources;
	}
	if (First.bStartup)
	{
		Result.Package = StartupPackage;
		Result.ExportRoot = StartupReferencer;
		Result.DestinationFilename = Options.CookedOutputDirectory + StartupPackage->GetName()
			+ (Options.Platform == PLATFORM_Windows ? TEXT(".upk") : TEXT(".xxx"));

		const FString LanguageSuffix = FString(TEXT("_")) + UObject::GetLanguage();
		for (; PackageIndex < Plan.Packages.Num() && Plan.Packages(PackageIndex).bStartup; ++PackageIndex)
		{
			FString Name = Plan.Packages(PackageIndex).SourceFilename.GetBaseFilename();
			if (Name.EndsWith(LanguageSuffix))
			{
				Name = Name.Left(Name.Len() - LanguageSuffix.Len());
			}
			UPackage* Source = LoadPackageForCooking(*Name, Options, GuidCache);
			if (!Source)
			{
				return ECookPackageOpen::Failed;
			}
			for (FObjectIterator It; It; ++It)
			{
				if (It->IsIn(Source))
				{
					StartupReferencer->ReferencedObjects.AddItem(*It);
					It->ClearFlags(RF_MarkedByCooker);
				}
			}
		}
	}
	else
	{
		++PackageIndex;
		UPackage* Source = LoadPackageForCooking(*First.SourceFilename, Options, GuidCache);
		if (!Source)
		{
			return First.bStandaloneSeekFree ? ECookPackageOpen::Failed : ECookPackageOpen::Skip;
		}
		Result.Package = Source;
		if (First.bStandaloneSeekFree)
		{
			GuidCache.SetPackageGuid(Source->GetFName(), Source->GetGuid());

			const FString SourceName = First.SourceFilename.GetBaseFilename();
			const FString CookedName = SourceName + STANDALONE_SEEKFREE_SUFFIX;
			Result.Package = UObject::CreatePackage(NULL, *CookedName);
			Result.Package->MakeNewGuid();
			Result.Package->PackageFlags |= Source->PackageFlags & (PKG_AllowDownload | PKG_ClientOptional | PKG_ServerSideOnly);
			if (!(Result.Package->PackageFlags & PKG_ServerSideOnly))
			{
				Result.Package->CreateEmptyNetInfo();
			}
			Result.DestinationFilename = First.DestinationFilename.Replace(
				*(SourceName + TEXT(".")), *(CookedName + TEXT(".")), FALSE);
			Result.ExportRoot = ConstructObject<UObjectReferencer>(UObjectReferencer::StaticClass(), Result.Package,
				NAME_None, RF_Cooked);
			for (FObjectIterator It; It; ++It)
			{
				if (It->IsIn(Source))
				{
					Result.ExportRoot->ReferencedObjects.AddItem(*It);
				}
			}
		}
	}

	if (First.bShouldOnlyLoad)
	{
		if (Result.bStartup)
		{
			Assets.MarkStartupObjects();
		}
		return ECookPackageOpen::LoadOnly;
	}
	Result.InitialPackageFlags = Result.Package->PackageFlags;
	Result.Package->PackageFlags |= PKG_Cooked;
	Result.World = FindObject<UWorld>(Result.Package, TEXT("TheWorld"));
	if (Result.World && Result.World->PersistentLevel)
	{
		Result.World->PersistentLevel->UpdateComponents();
	}
	if (Result.World && Result.bSeekFree)
	{
		if (const TArray<FName>* Required = PackagesToForceCookPerMap.Find(Result.Package->GetFName()))
		{
			for (INT Index = 0; Index < Required->Num(); ++Index)
			{
				const FName PackageName = (*Required)(Index);
				UPackage* RequiredPackage = LoadPackageForCooking(*PackageName.ToString(), Options, GuidCache);
				if (RequiredPackage)
				{
					for (FObjectIterator It; It; ++It)
					{
						if (It->IsIn(RequiredPackage) && !It->HasAnyFlags(RF_MarkedByCooker | RF_Transient)
							&& It->HasAnyFlags(RF_Public))
						{
							Result.World->ExtraReferencedObjects.AddItem(*It);
						}
					}
				}
			}
		}
	}
	return ECookPackageOpen::Cook;
}

void FCookPackagesMain::TagPackageExports(const FOpenCookPackage& Work) const
{
	UPackage& Package = *Work.Package;
	Package.PackageFlags |= PKG_DisallowLazyLoading;
	if (Work.bFullyCompressed)
	{
		Package.PackageFlags |= PKG_StoreFullyCompressed;
	}
	if (!Work.bSeekFree)
	{
		return;
	}
	Package.PackageFlags |= PKG_RequireImportsAlreadyLoaded;
	if (!Work.bFullyCompressed)
	{
		Package.PackageFlags |= PKG_StoreCompressed;
	}
	for (FObjectIterator It; It; ++It)
	{
		UObject* Object = *It;
		if (Object->HasAnyFlags(RF_MarkedByCooker | RF_Transient)
			|| Object->IsIn(UObject::GetTransientPackage()) || Object->IsIn(&Package))
		{
			continue;
		}
		if (Work.bSeparateMultiplayerMap && MultiplayerSoundObjects.ContainsItem(Object->GetPathName()))
		{
			continue;
		}
		for (UObject* Export = Object; Export; Export = Export->GetOuter())
		{
			Export->SetFlags(RF_ForceTagExp);
		}
	}
}

void FCookPackagesMain::PreparePackageExports(const FCookPackagesOptions& Options, FOpenCookPackage& Work,
	FCookPackageAssets& Assets) const
{
	UPackage& Package = *Work.Package;
	if (Options.Platform != PLATFORM_Windows && Package.GetFName() != NAME_None)
	{
		Work.ShaderCache = new(&Package, TEXT("SeekFreeShaderCache"), RF_Standalone) UShaderCache(Options.ShaderPlatform);
	}
	Assets.PrepareCubemapFaces(Package);
	for (FObjectIterator It; It; ++It)
	{
		UObject& Object = **It;
		if (!(Object.IsIn(&Package) || Object.HasAnyFlags(RF_ForceTagExp))
			|| (Work.bStripEverythingButTextures && !Object.IsA(UTexture2D::StaticClass())))
		{
			continue;
		}
		Assets.CookObject(Package, &Object, Work.bSeekFree);
		Assets.PrepareForSaving(Package, Object, Work.bSeekFree, Work.bStripEverythingButTextures, Work.ShaderCache);
	}
}

ECookPackageWrite FCookPackagesMain::WriteLocalizedExports(const FCookPackagesOptions& Options, const FOpenCookPackage& Work,
	FCookPackageAssets& Assets, UPersistentCookerData& CookerData, FCookerTextureFileCache& TextureCache) const
{
	const UBOOL bIsGameScript = Work.bNativeScript && Work.SourcePackageIndex == Plan.FirstGameScriptPackage;
	if (!Work.bSeekFree || (Work.bNativeScript && !bIsGameScript) || !HasLocalizedExports(*Work.Package))
	{
		return ECookPackageWrite::Skipped;
	}

	const TCHAR* Language = UObject::GetLanguage();
	if (appStricmp(Language, TEXT("INT")) != 0 && !HasSourceExportsForLanguage(*Work.Package, Language))
	{
		return ECookPackageWrite::Skipped;
	}

	const FFilename LocalizedName = FFilename(Work.DestinationFilename.GetBaseFilename() + LOCALIZED_SEEKFREE_SUFFIX)
		.GetLocalizedFilename();
	FOpenCookPackage Localized;
	Localized.Package = UObject::CreatePackage(NULL, *LocalizedName);
	Localized.InitialPackageFlags = Localized.Package->PackageFlags;
	Localized.Package->PackageFlags |= PKG_Cooked | PKG_DisallowLazyLoading | PKG_RequireImportsAlreadyLoaded
		| PKG_ServerSideOnly;
	if (!Work.bNeverCompress)
	{
		Localized.Package->PackageFlags |= Work.bFullyCompressed ? PKG_StoreFullyCompressed : PKG_StoreCompressed;
	}
	Localized.DestinationFilename = Work.DestinationFilename.GetPath()
		* (LocalizedName + (Options.Platform == PLATFORM_Windows ? TEXT(".upk") : TEXT(".xxx")));
	Localized.ExportRoot = ConstructObject<UObjectReferencer>(UObjectReferencer::StaticClass(),
		Localized.Package, NAME_None, RF_Cooked);

	for (FObjectIterator It; It; ++It)
	{
		if (It->IsLocalizedResource() && It->HasAnyFlags(RF_ForceTagExp))
		{
			Localized.ExportRoot->ReferencedObjects.AddItem(*It);
		}
	}

	const ECookPackageWrite Result = WritePreparedPackage(Options, Localized, Assets, CookerData, TextureCache);
	for (INT Index = 0; Index < Localized.ExportRoot->ReferencedObjects.Num(); ++Index)
	{
		UObject* Object = Localized.ExportRoot->ReferencedObjects(Index);
		Object->ClearFlags(RF_ForceTagExp);
		if (bIsGameScript && Object->HasAnyFlags(RF_TagExp))
		{
			Object->SetFlags(RF_MarkedByCooker);
		}
	}
	return Result;
}

ECookPackageWrite FCookPackagesMain::WritePackageExports(const FCookPackagesOptions& Options, const FOpenCookPackage& Work,
	FCookPackageAssets& Assets, UPersistentCookerData& CookerData, FCookerTextureFileCache& TextureCache) const
{
	if (Work.World && Work.World->PersistentLevel)
	{
		Work.World->PersistentLevel->BuildPhysStaticMeshCache();
		Work.World->PersistentLevel->ClearComponents();
	}

	const ECookPackageWrite Localized = WriteLocalizedExports(Options, Work, Assets, CookerData, TextureCache);
	if (Localized == ECookPackageWrite::Failed || (Options.bSkipSavingMaps && Work.World))
	{
		Work.Package->PackageFlags = Work.InitialPackageFlags;
		return Localized;
	}

	CookerData.SetFileTime(*Work.DestinationFilename, GFileManager->GetFileTimestamp(*Work.SourceFilename));
	const ECookPackageWrite Result = WritePreparedPackage(Options, Work, Assets, CookerData, TextureCache);
	if (Work.bStartup && Result != ECookPackageWrite::Failed)
	{
		Assets.MarkStartupObjects();
	}
	return Result;
}

ECookPackageWrite FCookPackagesMain::WritePreparedPackage(const FCookPackagesOptions& Options, const FOpenCookPackage& Work,
	FCookPackageAssets& Assets, UPersistentCookerData& CookerData, FCookerTextureFileCache& TextureCache) const
{
	UPackage& Package = *Work.Package;
	const TCHAR* Filename = *Work.DestinationFilename;
	if (Work.bNeverCompress)
	{
		Package.PackageFlags &= ~(PKG_StoreCompressed | PKG_StoreFullyCompressed);
	}

	const UBOOL bWindowsCook = Options.Platform == PLATFORM_Windows;
	if (bWindowsCook)
	{
		GFileManager->MakeDirectory(*Work.DestinationFilename.GetPath(), TRUE);
		for (TObjectIterator<UShaderCache> It; It; ++It)
		{
			It->ClearFlags(RF_ForceTagExp);
		}
	}
	const UBOOL bByteSwap = Options.Platform == PLATFORM_Xbox360 || Options.Platform == PLATFORM_PS3;
	const FTextureOnlyCookExports TextureOnly(Work, bByteSwap);
	ECookPackageWrite Result = ECookPackageWrite::Skipped;
	if (Work.bStripEverythingButTextures && bUseTextureFileCache)
	{
		if (Assets.WriteTextureOnlyExports(Package))
		{
			Result = ECookPackageWrite::PayloadsSaved;
		}
	}
	else if (!Work.bStripEverythingButTextures || TextureOnly.bContainsTextures)
	{
		UObject* SaveRoot = Work.ExportRoot ? static_cast<UObject*>(Work.ExportRoot) : Work.World;
		const FCookerConformSource Conform = LoadCookerConformSource(Work.DestinationFilename, SaveRoot);
		if (Conform.bAbort)
		{
			Package.PackageFlags = Work.InitialPackageFlags;
			return ECookPackageWrite::Failed;
		}
		CookerData.SetFileCookedVersion(Filename, GPackageFileCookedContentVersion);
		const UBOOL bSaved = UObject::SavePackage(&Package, SaveRoot, RF_Standalone,
			Filename, GWarn, Conform.Linker, bByteSwap, TRUE, SAVE_None);
		Result = bSaved ? ECookPackageWrite::Saved : ECookPackageWrite::Failed;
	}

	CookerData.GatherCookedBulkDataInfos(&Package);
	CookerData.SaveToDisk();
	TextureCache.Flush();
	if (Work.bSeekFree)
	{
		Assets.FinishSeekFreeExports(Work.bNativeScript || Work.bStartup, Work.ShaderCache);
	}
	Package.PackageFlags = Work.InitialPackageFlags;
	return Result;
}
}
