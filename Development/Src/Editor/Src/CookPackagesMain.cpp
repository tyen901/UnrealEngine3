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
#include "GameCookReferences.h"
#include "../Inc/PersistentCookerData.h"

namespace UE3::RetailEditor
{
namespace
{
UBOOL HasLocalizedExports(const UPackage* Package)
{
	for (FObjectIterator It; It; ++It)
	{
		UObject* Object = *It;
		if (Object->IsLocalizedResource() && (Object->IsIn(Package) || Object->HasAnyFlags(RF_ForceTagExp))
			&& !Object->HasAnyFlags(RF_MarkedByCooker))
		{
			return TRUE;
		}
	}
	return FALSE;
}

UBOOL HasSourceExportsForLanguage(const UPackage* Package, const TCHAR* Language)
{
	for (FObjectIterator It; It; ++It)
	{
		UObject* Object = *It;
		if (!Object->IsLocalizedResource() || !(Object->IsIn(Package) || Object->HasAnyFlags(RF_ForceTagExp))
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

UBOOL IsOverlayCarrier(const FCookPackagesOptions& Options, const FOpenCookPackage& Work)
{
	return Options.bLocalizedOnly && !Work.bStartup && !Work.SourceFilename.GetBaseFilename().EndsWith(
		FString(TEXT("_")) + UObject::GetLanguage());
}

// Use SavePackage's export traversal for an overlay: neutral script exports retain their
// existing owners, and only objects actually referenced by a localized sibling need cooking.
void TagSaveRoots(UPackage& Package, UObject* Root)
{
	for (FObjectIterator It; It; ++It)
	{
		It->ClearFlags(RF_TagExp);
	}
	FArchiveSaveTagExports Exports(&Package);
	for (FObjectIterator It; It; ++It)
	{
		if (It->IsIn(&Package) && It->HasAnyFlags(RF_Standalone))
		{
			UObject* Object = *It;
			Exports << Object;
		}
	}
	Exports.ProcessBaseObject(Root);
}

const TCHAR* CookedPackageExtension(const FCookPackagesOptions& Options)
{
	return Options.Platform == PLATFORM_Windows ? TEXT(".upk") : TEXT(".xxx");
}

FOpenCookPackage CreateAuxiliaryCookerPackage(const TCHAR* Name, const FFilename& Destination, DWORD CompressionFlags)
{
	FOpenCookPackage Work;
	Work.Package = UObject::CreatePackage(NULL, Name);
	Work.Package->PackageFlags |= PKG_Cooked | PKG_DisallowLazyLoading | PKG_RequireImportsAlreadyLoaded
		| PKG_ServerSideOnly | CompressionFlags;
	Work.DestinationFilename = Destination;
	return Work;
}

void AppendMapCookReferences(UWorld& World, const UPackage& Package,
	const TMap<FName, TArray<FName> >& ExtrasToForceCookPerMap)
{
	TArray<UObject*> References;
	if (const TArray<FName>* Configured = ExtrasToForceCookPerMap.Find(Package.GetFName()))
	{
		for (INT Index = 0; Index < Configured->Num(); ++Index)
		{
			FString Kind;
			FString Name;
			(*Configured)(Index).ToString().Split(TEXT("'"), &Kind, &Name);
			UObject* Object = NULL;
			if (appStricmp(*Kind, TEXT("class")) == 0)
			{
				Object = LoadClass<UObject>(NULL, *Name, NULL, LOAD_None, NULL);
			}
			else if (appStricmp(*Kind, TEXT("object")) == 0)
			{
				Object = LoadObject<UObject>(NULL, *Name, NULL, LOAD_None, NULL);
			}
			if (Object)
			{
				References.AddUniqueItem(Object);
			}
		}
	}

	GameCook::GatherSeekFreeMapReferences(References);
	for (INT Index = 0; Index < References.Num(); ++Index)
	{
		UObject* Object = References(Index);
		if (!Object->HasAnyFlags(RF_MarkedByCooker | RF_Transient) && Object->HasAnyFlags(RF_Public))
		{
			World.ExtraReferencedObjects.AddItem(Object);
		}
	}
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

TArray<USoundCue*> LoadMultiplayerSoundCues(const TArray<FString>& CueNames)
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

	return Cues;
}

void GetMultiplayerSoundObjects(const TArray<FString>& CueNames, TArray<FString>& ObjectNames)
{
	const TArray<USoundCue*> Cues = LoadMultiplayerSoundCues(CueNames);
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
	const TCHAR* PlatformEngineConfigFilename,
	UPersistentCookerData& CookerData)
	: StartupPackage(NULL)
	, StartupReferencer(NULL)
	, bSerializeStartupPackagesFromMemory(FALSE)
	, bUseTextureFileCache(FALSE)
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

	GConfig->GetBool(TEXT("TextureStreaming"), TEXT("UseTextureFileCache"),
		bUseTextureFileCache, PlatformEngineConfigFilename);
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
	GConfig->Parse1ToNSectionOfNames(TEXT("Engine.ExtrasToForceCookPerMap"), TEXT("Map"), TEXT("Extras"),
		ExtrasToForceCookPerMap, GEngineIni);

	bCookingPS3UserMod = Options.bCookUserMod && Options.Platform == PLATFORM_PS3;
	FirstPackageToProcess = Options.bSkipNotRequiredPackages ? Plan.FirstRequiredPackage : 0;
}

FCookPackagesMain::~FCookPackagesMain()
{
	if (StartupReferencer)
	{
		StartupReferencer->RemoveFromRoot();
	}
	if (StartupPackage)
	{
		StartupPackage->RemoveFromRoot();
	}
}

UBOOL FCookPackagesMain::CookPackages(const FCookPackagesOptions& Options, UGuidCache& GuidCache,
	FCookPackageAssets& Assets, UPersistentCookerData& CookerData, FCookerTextureFileCache& TextureCache)
{
	for (INT PackageIndex = FirstPackageToProcess; PackageIndex < Plan.Packages.Num();)
	{
		CollectCookerGarbage();
		if (PackageIndex == Plan.FirstMultiplayerMapPackage &&
			!CookMultiplayerSounds(Options, Assets, CookerData, TextureCache))
		{
			return FALSE;
		}

		FOpenCookPackage Work;
		switch (OpenNextPackage(Options, GuidCache, Assets, PackageIndex, Work))
		{
		case ECookPackageOpen::Cook:
			TagPackageExports(Work);
			if (!IsOverlayCarrier(Options, Work))
			{
				PreparePackageExports(Options, Work, Assets);
			}
			if (WritePackageExports(Options, Work, Assets, CookerData, TextureCache) == ECookPackageWrite::Failed)
			{
				return FALSE;
			}
			break;
		case ECookPackageOpen::Skip:
		case ECookPackageOpen::LoadOnly:
			break;
		case ECookPackageOpen::Failed:
			return FALSE;
		}
	}
	return TRUE;
}

ECookPackageOpen FCookPackagesMain::OpenNextPackage(const FCookPackagesOptions& Options,
	UGuidCache& GuidCache, FCookPackageAssets& Assets, INT& PackageIndex, FOpenCookPackage& Result)
{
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

	if (First.bStartup)
	{
		Result.Package = StartupPackage;
		Result.ExportRoot = StartupReferencer;
		Result.DestinationFilename = Options.CookedOutputDirectory + StartupPackage->GetName()
			+ CookedPackageExtension(Options);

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
		AppendMapCookReferences(*Result.World, *Result.Package, ExtrasToForceCookPerMap);
	}
	return ECookPackageOpen::Cook;
}

UBOOL FCookPackagesMain::CookMultiplayerSounds(const FCookPackagesOptions& Options, FCookPackageAssets& Assets,
	UPersistentCookerData& CookerData, FCookerTextureFileCache& TextureCache) const
{
	if (!MultiplayerSoundCues.Num())
	{
		return TRUE;
	}

	for (FObjectIterator It; It; ++It)
	{
		It->SetFlags(RF_MarkedByCooker);
	}
	LoadMultiplayerSoundCues(MultiplayerSoundCues);

	for (FObjectIterator It; It; ++It)
	{
		UObject* Object = *It;
		if (!Object->HasAnyFlags(RF_MarkedByCooker | RF_Transient) && !Object->IsIn(UObject::GetTransientPackage()))
		{
			for (UObject* Export = Object; Export; Export = Export->GetOuter())
			{
				Export->SetFlags(RF_ForceTagExp);
			}
		}
	}

	const TCHAR* PackageName = TEXT("MPSounds");
	const TCHAR* ReferencerName = TEXT("MPSoundsObjRef");
	const TCHAR* Extension = CookedPackageExtension(Options);
	const FFilename Destination = Options.CookedOutputDirectory + PackageName + Extension;
	FOpenCookPackage Work = CreateAuxiliaryCookerPackage(PackageName, Destination, PKG_StoreCompressed);
	for (FObjectIterator It; It; ++It)
	{
		if (It->HasAnyFlags(RF_ForceTagExp))
		{
			Assets.CookObject(*Work.Package, *It, TRUE);
			Assets.PrepareForSaving(*Work.Package, **It, TRUE, FALSE, NULL);
		}
	}

	const TCHAR* Language = UObject::GetLanguage();
	if (HasLocalizedExports(NULL) && (appStricmp(Language, TEXT("INT")) == 0
		|| HasSourceExportsForLanguage(NULL, Language)))
	{
		const FFilename LocalizedName = FFilename(FString(PackageName) + LOCALIZED_SEEKFREE_SUFFIX).GetLocalizedFilename();
		FOpenCookPackage Localized = CreateAuxiliaryCookerPackage(*LocalizedName,
			Options.CookedOutputDirectory + LocalizedName + Extension, PKG_StoreCompressed);
		const FName LocalizedReferencerName(*(FString(ReferencerName) + TEXT("_") + Language));
		Localized.ExportRoot = ConstructObject<UObjectReferencer>(UObjectReferencer::StaticClass(),
			Localized.Package, LocalizedReferencerName, RF_Cooked);

		for (FObjectIterator It; It; ++It)
		{
			if (It->IsLocalizedResource() && It->HasAnyFlags(RF_ForceTagExp))
			{
				Localized.ExportRoot->ReferencedObjects.AddItem(*It);
			}
		}

		if (WritePreparedPackage(Options, Localized, Assets, CookerData, TextureCache) == ECookPackageWrite::Failed)
		{
			return FALSE;
		}
		for (INT Index = 0; Index < Localized.ExportRoot->ReferencedObjects.Num(); ++Index)
		{
			UObject* Object = Localized.ExportRoot->ReferencedObjects(Index);
			Object->ClearFlags(RF_ForceTagExp);
			Object->SetFlags(RF_MarkedByCooker);
		}
	}

	if (!Options.bLocalizedOnly)
	{
		Work.ExportRoot = ConstructObject<UObjectReferencer>(UObjectReferencer::StaticClass(), Work.Package,
			FName(ReferencerName), RF_Cooked);
		for (FObjectIterator It; It; ++It)
		{
			if (It->HasAnyFlags(RF_ForceTagExp))
			{
				Work.ExportRoot->ReferencedObjects.AddItem(*It);
			}
		}

		if (WritePreparedPackage(Options, Work, Assets, CookerData, TextureCache) == ECookPackageWrite::Failed)
		{
			return FALSE;
		}
	}
	for (FObjectIterator It; It; ++It)
	{
		It->ClearFlags(RF_ForceTagExp);
		It->SetFlags(RF_MarkedByCooker);
	}
	return TRUE;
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
	if (!Work.bSeekFree || (Work.bNativeScript && !bIsGameScript) || !HasLocalizedExports(Work.Package))
	{
		return ECookPackageWrite::Skipped;
	}

	const TCHAR* Language = UObject::GetLanguage();
	if (appStricmp(Language, TEXT("INT")) != 0 && !HasSourceExportsForLanguage(Work.Package, Language))
	{
		return ECookPackageWrite::Skipped;
	}

	const FFilename LocalizedName = FFilename(Work.DestinationFilename.GetBaseFilename() + LOCALIZED_SEEKFREE_SUFFIX)
		.GetLocalizedFilename();
	const DWORD CompressionFlags = Work.bNeverCompress ? 0
		: (Work.bFullyCompressed ? PKG_StoreFullyCompressed : PKG_StoreCompressed);
	FOpenCookPackage Localized = CreateAuxiliaryCookerPackage(*LocalizedName,
		Work.DestinationFilename.GetPath() * (LocalizedName + CookedPackageExtension(Options)), CompressionFlags);
	Localized.ExportRoot = ConstructObject<UObjectReferencer>(UObjectReferencer::StaticClass(),
		Localized.Package, NAME_None, RF_Cooked);

	for (FObjectIterator It; It; ++It)
	{
		if (It->IsLocalizedResource() && It->HasAnyFlags(RF_ForceTagExp))
		{
			Localized.ExportRoot->ReferencedObjects.AddItem(*It);
		}
	}

	if (IsOverlayCarrier(Options, Work))
	{
		Assets.PrepareCubemapFaces(*Work.Package);
		TagSaveRoots(*Localized.Package, Localized.ExportRoot);
		for (FObjectIterator It; It; ++It)
		{
			if (It->HasAnyFlags(RF_TagExp))
			{
				Assets.CookObject(*Work.Package, *It, Work.bSeekFree);
				Assets.PrepareForSaving(*Work.Package, **It, Work.bSeekFree, FALSE, Work.ShaderCache);
			}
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
	const UBOOL bSkipBase = (Options.bSkipSavingMaps && Work.World) || IsOverlayCarrier(Options, Work);
	if (Work.World && Work.World->PersistentLevel)
	{
		if (!bSkipBase)
		{
			Work.World->PersistentLevel->BuildPhysStaticMeshCache();
		}
		Work.World->PersistentLevel->ClearComponents();
	}

	const ECookPackageWrite Localized = WriteLocalizedExports(Options, Work, Assets, CookerData, TextureCache);
	if (Localized == ECookPackageWrite::Failed || bSkipBase)
	{
		if (bSkipBase && Work.bSeekFree && Localized != ECookPackageWrite::Failed)
		{
			if (Work.bNativeScript)
			{
				TagSaveRoots(*Work.Package, Work.ExportRoot);
				for (FObjectIterator It; It; ++It)
				{
					if (It->HasAnyFlags(RF_TagExp))
					{
						It->SetFlags(RF_MarkedByCooker);
					}
				}
			}
			Assets.FinishSeekFreeExports(FALSE, Work.ShaderCache);
		}
		Work.Package->PackageFlags = Work.InitialPackageFlags;
		return Localized;
	}

	CookerData.SetFileTime(*Work.DestinationFilename, GFileManager->GetFileTimestamp(*Work.SourceFilename));
	const ECookPackageWrite Result = WritePreparedPackage(Options, Work, Assets, CookerData, TextureCache);
	Work.Package->PackageFlags = Work.InitialPackageFlags;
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
	// Persist shader work before this package can be considered current on resume.
	if (!SaveLocalShaderCaches())
	{
		return ECookPackageWrite::Failed;
	}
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
		if (!TextureCache.Flush())
		{
			return ECookPackageWrite::Failed;
		}
		UObject* SaveRoot = Work.ExportRoot ? static_cast<UObject*>(Work.ExportRoot) : Work.World;
		const FCookerConformSource Conform = LoadCookerConformSource(Work.DestinationFilename, SaveRoot);
		if (Conform.bAbort)
		{
			return ECookPackageWrite::Failed;
		}
		CookerData.SetFileCookedVersion(Filename, GPackageFileCookedContentVersion);
		const UBOOL bSaved = UObject::SavePackage(&Package, SaveRoot, RF_Standalone,
			Filename, GWarn, Conform.Linker, bByteSwap, TRUE, SAVE_None);
		Result = bSaved ? ECookPackageWrite::Saved : ECookPackageWrite::Failed;
	}

	CookerData.GatherCookedBulkDataInfos(&Package);
	if (Result == ECookPackageWrite::Failed || (Result == ECookPackageWrite::PayloadsSaved && !TextureCache.Flush()) || !CookerData.SaveToDisk())
	{
		return ECookPackageWrite::Failed;
	}
	if (Work.bSeekFree)
	{
		Assets.FinishSeekFreeExports(Work.bNativeScript || Work.bStartup, Work.ShaderCache);
	}
	return Result;
}
}
