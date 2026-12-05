#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "UnTerrain.h"
#include "EngineSequenceClassesProfile.h"
#include "../Inc/SavePackageHelper.h"
#include "FFeedbackContextAnsi.h"
#include "MaterialShared.h"
#include "ShaderCache.h"
#include "../Inc/PackageHelperFunctions.h"

namespace UE3::RetailEditor
{
BEGIN_COMMANDLET(PerformMapCheck,Editor)
END_COMMANDLET

BEGIN_COMMANDLET(PerformTerrainMaterialDump,Editor)
END_COMMANDLET

BEGIN_COMMANDLET(ReplaceActor,Editor)
END_COMMANDLET

static_assert(sizeof(UReplaceActorCommandlet) == 0x7c);
static_assert(sizeof(UPerformMapCheckCommandlet) == 0x7c);
static_assert(sizeof(UPerformTerrainMaterialDumpCommandlet) == 0x7c);

namespace
{
void FindMapFiles(const TArray<FString>& Tokens, TArray<FFilename>& Maps)
{
	const FString Wildcard = Tokens.Num() ? Tokens(0) : FString(TEXT("*.")) + FURL::DefaultMapExt;
	NormalizePackageNames(TArray<FString>(), Maps, Wildcard, NORMALIZE_ExcludeContentPackages);
}

UBOOL SkipMap(const UPackage& Package)
{
	return (Package.PackageFlags & (PKG_Trash | PKG_PlayInEditor)) != 0;
}

class FMapCheckReport : public FFeedbackContextAnsi
{
public:
	explicit FMapCheckReport(const FFilename& Map)
		: Previous(GWarn)
	{
		const FString Directory = appGameLogDir() * TEXT("MapChecks");
		GFileManager->MakeDirectory(*Directory, TRUE);
		const FString Filename = Directory * (TEXT("MapCheck_") + Map.GetBaseFilename() + TEXT(".txt"));
		Report = GFileManager->CreateFileWriter(*Filename);
		if (!Report)
		{
			Previous->Logf(NAME_Warning, TEXT("Could not write map check report %s"), *Filename);
		}
		GWarn = this;
	}

	~FMapCheckReport()
	{
		GWarn = Previous;
		delete Report;
	}

	void Serialize(const TCHAR* Message, EName Event) override
	{
		if (Report)
		{
			Report->Logf(TEXT("%s"), Message);
		}
		else
		{
			Previous->Serialize(Message, Event);
		}
	}

	void MapCheck_Add(MapCheckType Type, UObject* Object, const TCHAR* Message, const TCHAR*, MapCheckGroup) override
	{
		const FString Name = Object ? Object->GetPathName() : FString();
		Serialize(*FString::Printf(TEXT("{%s} %s"), *Name, Message),
			(Type & (MCTYPE_CRITICALERROR | MCTYPE_ERROR)) ? NAME_Error : NAME_Log);
	}

private:
	FFeedbackContext* Previous;
	FArchive* Report;
};

template<class ActorType>
void ReportReferencedActors(TArray<ActorType*>& Actors, UPackage* Package, UBOOL bShowReferencers,
	UBOOL bShowNames, UBOOL bLogNames)
{
	if (bShowReferencers)
	{
		TFindObjectReferencers<ActorType> References(Actors, Package);
		for (INT Index = 0; Index < Actors.Num(); ++Index)
		{
			ActorType* Actor = Actors(Index);
			debugf(TEXT("\t%i) %s"), Index, *Actor->GetFullName());

			TArray<UObject*> Referencers;
			References.MultiFind(Actor, Referencers);
			INT Count = 0;
			for (INT Reference = Referencers.Num() - 1; Reference >= 0; --Reference)
			{
				if (!Referencers(Reference)->IsIn(Actor))
				{
					debugf(TEXT("\t\t%i) %s"), Count++, *Referencers(Reference)->GetFullName());
				}
			}
			if (Count == 0)
			{
				for (INT Reference = Referencers.Num() - 1; Reference >= 0; --Reference)
				{
					debugf(TEXT("\t\t%i) %s"), Count++, *Referencers(Reference)->GetFullName());
				}
			}
		}
	}
	else if (bShowNames || bLogNames)
	{
		for (INT Index = 0; Index < Actors.Num(); ++Index)
		{
			if (bShowNames)
			{
				warnf(TEXT("\t%i) %s"), Index, *Actors(Index)->GetFullName());
			}
			else
			{
				debugf(TEXT("\t%i) %s"), Index, *Actors(Index)->GetFullName());
			}
		}
	}
}

struct FStaticReferenceReport
{
	struct FSummary
	{
		TMap<INT, INT> Counts;
		INT Referenced = 0;
		INT Candidates = 0;
	};

	UBOOL bShowReferencers;
	UBOOL bShowNames;
	UBOOL bLogNames;
	FSummary Meshes;
	FSummary Lights;

	void Scan(UPackage* Package, INT MapIndex)
	{
		UWorld* World = FindObject<UWorld>(Package, TEXT("TheWorld"));
		if (!World)
		{
			return;
		}

		TArray<ULevel*> Levels(World->Levels);
		Levels.AddUniqueItem(World->PersistentLevel);
		for (INT Index = 0; Index < Levels.Num(); ++Index)
		{
			if (ULevel* Level = Levels(Index))
			{
				ScanLevel(*Level, Package, MapIndex);
			}
		}
	}

	void ScanLevel(ULevel& Level, UPackage* Package, INT MapIndex)
	{
		TArray<AActor*> OriginalActors(Level.Actors);
		for (INT Index = Level.Actors.Num() - 1; Index >= 0; --Index)
		{
			AActor* Actor = Level.Actors(Index);
			if (Cast<AStaticMeshActor>(Actor))
			{
				++Meshes.Candidates;
				Level.Actors.Remove(Index);
			}
			else if (ALight* Light = Cast<ALight>(Actor))
			{
				if (Light->IsStatic())
				{
					++Lights.Candidates;
					Level.Actors.Remove(Index);
				}
			}
		}

		TArray<AStaticMeshActor*> ReferencedMeshes;
		TArchiveObjectReferenceCollector<AStaticMeshActor> MeshCollector(&ReferencedMeshes, Package, FALSE, TRUE, TRUE, TRUE);
		Level.Serialize(MeshCollector);
		AddResults(ReferencedMeshes, Package, MapIndex, Meshes);

		TArray<ALight*> ReferencedLights;
		TArchiveObjectReferenceCollector<ALight> LightCollector(&ReferencedLights, Package, FALSE, TRUE, TRUE, TRUE);
		Level.Serialize(LightCollector);
		for (INT Index = ReferencedLights.Num() - 1; Index >= 0; --Index)
		{
			if (!ReferencedLights(Index)->IsStatic())
			{
				ReferencedLights.Remove(Index);
			}
		}
		AddResults(ReferencedLights, Package, MapIndex, Lights);

		Level.Actors = OriginalActors;
	}

	template<class ActorType>
	void AddResults(TArray<ActorType*>& Actors, UPackage* Package, INT MapIndex, FSummary& Summary)
	{
		if (Actors.Num())
		{
			ReportReferencedActors(Actors, Package, bShowReferencers, bShowNames, bLogNames);
			INT* Count = Summary.Counts.Find(MapIndex);
			Summary.Counts.Set(MapIndex, (Count ? *Count : 0) + Actors.Num());
			Summary.Referenced += Actors.Num();
		}
	}
};

IMPLEMENT_COMPARE_CONSTREF(INT, RetailReferencedActorCount, { return B - A; })

void WriteReferenceSummary(FStaticReferenceReport::FSummary& Summary, const TCHAR* Name, const TArray<FFilename>& Maps)
{
	Summary.Counts.ValueSort<COMPARE_CONSTREF_CLASS(INT, RetailReferencedActorCount)>();
	for (TMap<INT, INT>::TConstIterator It(Summary.Counts); It; ++It)
	{
		warnf(TEXT("%s: %-4i %s"), Name, It.Value(), *Maps(It.Key()));
	}
	warnf(TEXT("%s: %i of %i referenced in %i maps"), Name,
		Summary.Referenced, Summary.Candidates, Summary.Counts.Num());
}
}

INT UPerformMapCheckCommandlet::Main(const FString& Params)
{
	TArray<FString> Tokens, Switches;
	ParseCommandLine(*Params, Tokens, Switches);
	TArray<FFilename> Maps;
	FindMapFiles(Tokens, Maps);

	const UBOOL bStaticRefs = Switches.ContainsItem(TEXT("STATICREFS"));
	FStaticReferenceReport References{
		Switches.ContainsItem(TEXT("SHOWREFERENCERS")),
		Switches.ContainsItem(TEXT("OBJECTNAMES")),
		Switches.ContainsItem(TEXT("LOGOBJECTNAMES")), {}, {}
	};

	INT Checked = 0;
	for (INT Index = 0; Index < Maps.Num(); ++Index)
	{
		UPackage* Package = UObject::LoadPackage(NULL, *Maps(Index), LOAD_NoWarn);
		if (!Package)
		{
			continue;
		}
		if (SkipMap(*Package))
		{
			UObject::CollectGarbage(RF_Native);
			continue;
		}

		{
			FMapCheckReport Report(Maps(Index));
			if (bStaticRefs)
			{
				References.Scan(Package, Index);
			}
			else
			{
				for (TObjectIterator<AActor> It; It; ++It)
				{
					if (It->IsIn(Package) && !It->IsTemplate())
					{
						It->CheckForErrors();
					}
				}
			}
			SaveLocalShaderCaches();
			if (++Checked % 10 == 0)
			{
				UObject::CollectGarbage(RF_Native);
			}
		}
	}

	WriteReferenceSummary(References.Meshes, TEXT("Referenced StaticMeshActors"), Maps);
	WriteReferenceSummary(References.Lights, TEXT("Referenced Static Lights"), Maps);
	return 0;
}

INT UPerformTerrainMaterialDumpCommandlet::Main(const FString& Params)
{
	TArray<FString> Tokens, Switches;
	ParseCommandLine(*Params, Tokens, Switches);
	TArray<FFilename> Maps;
	FindMapFiles(Tokens, Maps);

	INT Checked = 0;
	for (INT Index = 0; Index < Maps.Num(); ++Index)
	{
		UPackage* Package = UObject::LoadPackage(NULL, *Maps(Index), LOAD_NoWarn);
		if (!Package)
		{
			continue;
		}
		if (SkipMap(*Package))
		{
			UObject::CollectGarbage(RF_Native);
			continue;
		}

		for (TObjectIterator<ATerrain> It; It; ++It)
		{
			ATerrain& Terrain = **It;
			if (!Terrain.IsIn(Package) || Terrain.IsTemplate())
			{
				continue;
			}

			warnf(TEXT("Terrain %s: %d components"), *Terrain.GetFullName(), Terrain.TerrainComponents.Num());
			for (INT ComponentIndex = 0; ComponentIndex < Terrain.TerrainComponents.Num(); ++ComponentIndex)
			{
				UTerrainComponent* Component = Terrain.TerrainComponents(ComponentIndex);
				if (Component)
				{
					UBOOL bTerrainResource = FALSE;
					FMaterialRenderProxy* Proxy = Terrain.GetCachedMaterial(Component->BatchMaterials(Component->FullBatch), bTerrainResource);
					const FMaterial* Material = Proxy ? Proxy->GetMaterial() : NULL;
					warnf(TEXT("\tComponent %d: %4u with FULL BATCH %s"), ComponentIndex,
						Component->GetMaxTriangleCount(), Material ? *Material->GetFriendlyName() : TEXT("NO MATERIAL"));
				}
			}
		}
		if (++Checked % 10 == 0)
		{
			UObject::CollectGarbage(RF_Native);
		}
	}
	return 0;
}

INT UReplaceActorCommandlet::Main(const FString& Params)
{
	const TCHAR* Command = *Params;
	FString ClassName;
	if (!ParseToken(Command, ClassName, FALSE))
	{
		return 1;
	}
	UClass* From = Cast<UClass>(StaticLoadObject(UClass::StaticClass(), NULL, *ClassName, NULL, LOAD_NoWarn | LOAD_Quiet, NULL));
	if (!From)
	{
		return 4;
	}
	if (!ParseToken(Command, ClassName, FALSE))
	{
		return 1;
	}
	UClass* To = Cast<UClass>(StaticLoadObject(UClass::StaticClass(), NULL, *ClassName, NULL, LOAD_NoWarn | LOAD_Quiet, NULL));
	if (!To)
	{
		return 5;
	}

	UClass* Common = From;
	while (Common && !To->IsChildOf(Common))
	{
		Common = Common->GetSuperClass();
	}
	check(Common);

	const UBOOL bFromWasRooted = From->HasAnyFlags(RF_RootSet);
	const UBOOL bToWasRooted = To->HasAnyFlags(RF_RootSet);
	From->AddToRoot();
	To->AddToRoot();

	TMap<UClass*, UClass*> ReplaceClass;
	ReplaceClass.Set(From, To);
	const TArray<FString> Files = GPackageFileCache->GetPackageFileList();
	for (INT Index = 0; Index < Files.Num(); ++Index)
	{
		const FFilename File(Files(Index));
		if (GFileManager->IsReadOnly(*File))
		{
			continue;
		}
		if (GWorld)
		{
			GWorld->CleanupWorld();
			GWorld->RemoveFromRoot();
			GWorld = NULL;
		}

		UPackage* Package = UObject::LoadPackage(NULL, *File, LOAD_None);
		if (Package)
		{
			GWorld = FindObject<UWorld>(Package, TEXT("TheWorld"));
		}
		if (!GWorld)
		{
			continue;
		}

		GWorld->AddToRoot();
		GWorld->Init();
		GWorld->GetWorldInfo()->PostEditChange();
		UBOOL bChanged = FALSE;
		for (FActorIterator It; It; ++It)
		{
			AActor* Actor = *It;
			if (Actor->GetClass() == From)
			{
				GWorld->CurrentLevel = Actor->GetLevel();
				AActor* Replacement = GWorld->SpawnActor(To, NAME_None, Actor->Location, Actor->Rotation, NULL, TRUE);
				if (!Replacement)
				{
					continue;
				}
				for (UProperty* Property = Common->PropertyLink; Property; Property = Property->PropertyLinkNext)
				{
					if (!(Property->PropertyFlags & (CPF_Native | CPF_Transient | CPF_Component)))
					{
						BYTE* Value = reinterpret_cast<BYTE*>(Actor) + Property->Offset;
						const BYTE* DefaultValue = reinterpret_cast<const BYTE*>(From->GetDefaultObject()) + Property->Offset;
						if (!Property->Identical(Value, DefaultValue))
						{
							Property->CopyCompleteValue(reinterpret_cast<BYTE*>(Replacement) + Property->Offset, Value);
						}
					}
				}

				GWorld->DestroyActor(Actor);
				TMap<AActor*, AActor*> ReplaceActor;
				ReplaceActor.Set(Actor, Replacement);
				FArchiveReplaceObjectRef<AActor> References(GWorld, ReplaceActor, FALSE, FALSE, FALSE);
				bChanged = TRUE;
			}
			else
			{
				FArchiveReplaceObjectRef<UClass> References(Actor, ReplaceClass, FALSE, FALSE, FALSE);
				bChanged |= References.GetCount() != 0;
			}
		}

		if (USequence* Sequence = GWorld->GetGameSequence())
		{
			FArchiveReplaceObjectRef<UClass> References(Sequence, ReplaceClass, FALSE, FALSE, FALSE);
			bChanged |= References.GetCount() != 0;
		}
		GWorld->PerformGarbageCollection();
		if (bChanged)
		{
			Package->MarkPackageDirty();
			SavePackageHelper(Package, File);
		}
		GWorld->CleanupWorld();
		GWorld->RemoveFromRoot();
		GWorld = NULL;
		UObject::CollectGarbage(RF_Native);
	}

	if (!bFromWasRooted)
	{
		From->RemoveFromRoot();
	}
	if (!bToWasRooted && To != From)
	{
		To->RemoveFromRoot();
	}
	if (!GWorld)
	{
		UWorld::CreateNew();
	}
	return 0;
}

IMPLEMENT_CLASS(UReplaceActorCommandlet);
IMPLEMENT_CLASS(UPerformMapCheckCommandlet);
IMPLEMENT_CLASS(UPerformTerrainMaterialDumpCommandlet);

UClass* StaticClassReplaceActorCommandlet() { return UReplaceActorCommandlet::StaticClass(); }
UClass* StaticClassPerformMapCheckCommandlet() { return UPerformMapCheckCommandlet::StaticClass(); }
UClass* StaticClassPerformTerrainMaterialDumpCommandlet() { return UPerformTerrainMaterialDumpCommandlet::StaticClass(); }
}
#endif
