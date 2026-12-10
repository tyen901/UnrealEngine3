#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "UnTerrain.h"
#include "EngineMaterialClasses.h"
#include "EngineMeshClasses.h"
#include "EngineSequenceClassesProfile.h"
#include "../Inc/SavePackageHelper.h"
#include "FFeedbackContextAnsi.h"
#include "ShaderCache.h"
#include "RetailAuthoringShaders.h"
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
// This path checks serialized placement intent before world initialization. AllComponents
// and bAttached are transient and can only be asserted after normal world attachment.
UBOOL MatchesPlacedReference(const UObject* Object, UClass* Type, const FString& Expected)
{
	if (Expected == TEXT("-"))
		return Object == NULL;
	return Object && Object->IsA(Type) && !Object->IsTemplate() &&
		!appStricmp(*Object->GetPathName().Replace(TEXT(":"), TEXT(".")), *Expected);
}

INT CheckPlacedSections(const FString& MapFile, const FString& Manifest)
{
	FString Text;
	if (!appLoadFileToString(Text, *Manifest))
	{
		warnf(NAME_Error, TEXT("Placed section preflight cannot read %s"), *Manifest);
		return 1;
	}
	// The placed references need native objects, not compiled GPU permutations.
	FScopedAuthoringMaterialResources SerializedResources(FALSE);
	UPackage* Package = UObject::LoadPackage(NULL, *MapFile, LOAD_None);
	UWorld* World = Package ? FindObject<UWorld>(Package, TEXT("TheWorld")) : NULL;
	ULevel* Level = World ? World->PersistentLevel : NULL;
	if (!Level)
	{
		warnf(NAME_Error, TEXT("Placed section preflight cannot open the persistent level in %s"), *MapFile);
		return 1;
	}

	TArray<FString> Rows;
	Text.ParseIntoArray(&Rows, TEXT("\n"), TRUE);
	INT Checked = 0;
	UBOOL Passed = TRUE;
	for (INT RowIndex = 0; RowIndex < Rows.Num(); ++RowIndex)
	{
		TArray<FString> F;
		Rows(RowIndex).Replace(TEXT("\r"), TEXT("")).ParseIntoArray(&F, TEXT("\t"), FALSE);
		if (F.Num() == 3 && F(0) == TEXT("level"))
		{
			const UBOOL Matches = MatchesPlacedReference(Level, ULevel::StaticClass(), F(1)) &&
				MatchesPlacedReference(World, UWorld::StaticClass(), F(2)) &&
				Level->GetOuter() == World;
			if (!Matches)
			{
				warnf(NAME_Error, TEXT("Placed section preflight level identity mismatch: %s / %s"), *F(1), *F(2));
				Passed = FALSE;
			}
			++Checked;
			continue;
		}
		if (F.Num() == 4 && F(0) == TEXT("stream"))
		{
			const AWorldInfo* Info = Level->GetWorldInfo();
			const FString Name = F(1).Mid(F(1).InStr(TEXT("."), TRUE) + 1);
			ULevelStreaming* Stream = FindObject<ULevelStreaming>(World, *Name);
			const UBOOL Matches = MatchesPlacedReference(Stream, ULevelStreaming::StaticClass(), F(1)) &&
				Info && Info->StreamingLevels.ContainsItem(Stream) &&
				!appStricmp(*Stream->GetClass()->GetPathName(), *F(2)) &&
				!appStricmp(*Stream->PackageName.ToString(), *F(3));
			if (!Matches)
			{
				warnf(NAME_Error, TEXT("Placed section preflight stream %s does not bind class %s to %s in WorldInfo"),
					*F(1), *F(2), *F(3));
				Passed = FALSE;
			}
			++Checked;
			continue;
		}
		if (F.Num() == 3 && F(0) == TEXT("actor"))
		{
			const FString Name = F(1).Mid(F(1).InStr(TEXT("."), TRUE) + 1);
			AActor* Actor = FindObject<AActor>(Level, *Name);
			const UBOOL Matches = MatchesPlacedReference(Actor, AActor::StaticClass(), F(1)) &&
				Actor->GetOuter() == Level && Level->Actors.ContainsItem(Actor) &&
				!appStricmp(*Actor->GetClass()->GetPathName(), *F(2));
			if (!Matches)
			{
				warnf(NAME_Error, TEXT("Placed section preflight actor %s expected %s in owning level; got %s"),
					*F(1), *F(2), Actor ? *Actor->GetFullName() : TEXT("None"));
				Passed = FALSE;
			}
			++Checked;
			continue;
		}
		if (F.Num() != 14)
		{
			warnf(NAME_Error, TEXT("Placed section preflight row %d must contain 14 tab-separated fields"), RowIndex + 1);
			return 1;
		}
		const UBOOL HasSection = F(4) != TEXT("-");
		const TCHAR* Cursor = *F(4);
		while (*Cursor >= TEXT('0') && *Cursor <= TEXT('9')) ++Cursor;
		if (HasSection && (!F(4).Len() || F(4).Len() > 5 || *Cursor))
		{
			warnf(NAME_Error, TEXT("Placed section preflight row %d has an invalid LOD0 section"), RowIndex + 1);
			return 1;
		}
		const INT Section = HasSection ? appAtoi(*F(4)) : INDEX_NONE;
		const FString ActorName = F(0).Mid(F(0).InStr(TEXT("."), TRUE) + 1);
		const FString ComponentName = F(1).Mid(F(1).InStr(TEXT("."), TRUE) + 1);
		AStaticMeshActor* Actor = FindObject<AStaticMeshActor>(Level, *ActorName);
		UStaticMeshComponent* Component = Actor ? FindObject<UStaticMeshComponent>(Actor, *ComponentName) : NULL;
		auto Require = [&](UBOOL Test, const TCHAR* Edge, const FString& Expected, const UObject* Actual)
		{
			if (!Test)
			{
				warnf(NAME_Error, TEXT("Placed section preflight %s LOD0 section %d: %s expected %s; got %s"),
					*F(0), Section, Edge, *Expected, Actual ? *Actual->GetFullName() : TEXT("None"));
				Passed = FALSE;
			}
			return Test;
		};
		if (!Require(MatchesPlacedReference(Actor, AStaticMeshActor::StaticClass(), F(0)) &&
			Actor->GetOuter() == Level && Level->Actors.ContainsItem(Actor), TEXT("level actor"), F(0), Actor))
			continue;
		if (!Require(MatchesPlacedReference(Component, UStaticMeshComponent::StaticClass(), F(1)) &&
			Component->GetOuter() == Actor, TEXT("component identity"), F(1), Component))
			continue;
		Require(Actor->StaticMeshComponent == Component, TEXT("primary render component"), F(1), Actor->StaticMeshComponent);
		Require(Actor->Components.ContainsItem(Component), TEXT("owned Components membership"), F(1), NULL);
		Require(MatchesPlacedReference(Actor->CollisionComponent, UPrimitiveComponent::StaticClass(), F(2)) &&
			(!Actor->CollisionComponent || (Actor->CollisionComponent->GetOuter() == Actor &&
				Actor->Components.ContainsItem(Actor->CollisionComponent))),
			TEXT("owned collision component"), F(2), Actor->CollisionComponent);
		UStaticMesh* Mesh = Component->StaticMesh;
		if (!Require(MatchesPlacedReference(Mesh, UStaticMesh::StaticClass(), F(3)), TEXT("mesh binding"), F(3), Mesh))
			continue;
		UMaterialInterface* Material = NULL;
		if (HasSection)
		{
			if (!Require(Mesh && Mesh->LODModels.Num() && Mesh->LODModels(0).Elements.IsValidIndex(Section),
				TEXT("section bounds"), F(4), Mesh))
				continue;
			const FStaticMeshElement& Element = Mesh->LODModels(0).Elements(Section);
			const UBOOL EmptySection = Element.NumTriangles == 0;
			Require(!EmptySection || F(5) == TEXT("-"), TEXT("nonempty authored material section"), F(5), Mesh);
			if (!EmptySection)
				Material = Component->GetMaterial(Element.MaterialIndex, 0);
		}
		Require(MatchesPlacedReference(Material, UMaterialInterface::StaticClass(), F(5)), TEXT("section material"), F(5), Material);

		UMaterialInstance* Instance = Cast<UMaterialInstance>(Material);
		UMaterialInterface* Parent = Instance ? Instance->Parent : NULL;
		Require(MatchesPlacedReference(Parent, UMaterialInterface::StaticClass(), F(6)), TEXT("material instance parent"), F(6), Parent);
		if (F(7) != TEXT("-"))
		{
			const FName Name(*F(7), FNAME_Find);
			const UMaterialInstanceConstant* Constant = Cast<UMaterialInstanceConstant>(Material);
			const FTextureParameterValue* Override = NULL;
			if (Constant && Name != NAME_None)
			{
				for (INT Index = 0; Index < Constant->TextureParameterValues.Num(); ++Index)
				{
					if (Constant->TextureParameterValues(Index).ParameterName == Name)
					{
						Override = &Constant->TextureParameterValues(Index);
						break;
					}
				}
			}
			UTexture* Local = Override ? Override->ParameterValue : NULL;
			Require(Override && MatchesPlacedReference(Local, UTexture::StaticClass(), F(8)),
				TEXT("authored instance texture override"), F(8), Local);
			UTexture* Effective = NULL;
			const UBOOL Resolved = Instance && Name != NAME_None && Instance->GetTextureParameterValue(Name, Effective);
			if (F(8) != TEXT("-"))
			{
				Require(Resolved && Effective == Local, TEXT("effective instance texture parameter"), F(8), Effective);
			}
			else
			{
				// Null is a serialized override row, but native lookup then asks the authored parent.
				UTexture* Inherited = NULL;
				const UBOOL ParentResolved = Parent && Name != NAME_None && Parent->GetTextureParameterValue(Name, Inherited);
				Require(Resolved == ParentResolved && Effective == Inherited &&
					(!Inherited || !Inherited->IsTemplate()), TEXT("inherited texture parameter"),
					Inherited ? Inherited->GetPathName() : FString(TEXT("-")), Effective);
			}
		}
		else if (F(8) != TEXT("-"))
		{
			Require(FALSE, TEXT("missing texture parameter name"), F(8), NULL);
		}

		const FLightMap* Map = Component->LODData.Num() ? Component->LODData(0).LightMap.GetReference() : NULL;
		const FLightMap2D* Baked = Map ? Map->GetLightMap2D() : NULL;
		if (F(9) == TEXT("texture2D"))
		{
			Require(Baked != NULL, TEXT("baked lightmap type"), F(9), Component);
			for (INT Slot = 0; Baked && Slot < NUM_STORED_LIGHTMAP_COEF; ++Slot)
			{
				const UTexture2D* Texture = Baked->GetTexture(Slot);
				Require(MatchesPlacedReference(Texture, ULightMapTexture2D::StaticClass(), F(10 + Slot)) &&
					(!Texture || (Texture->SizeX > 0 && Texture->SizeY > 0 && Texture->Mips.Num() &&
						Texture->Mips(0).Data.GetBulkDataSize() > 0)),
					*FString::Printf(TEXT("baked lightmap slot %d"), Slot), F(10 + Slot), Texture);
			}
		}
		else if (F(9) == TEXT("vertex"))
		{
			const FLightMap1D* VertexMap = Map ? Map->GetLightMap1D() : NULL;
			Require(VertexMap && VertexMap->NumSamples() > 0, TEXT("vertex lightmap samples"), F(9), Component);
		}
		else
			Require(F(9) == TEXT("-") && !Map, TEXT("baked lightmap type"), F(9), Component);
		++Checked;
	}
	warnf(TEXT("Placed section preflight %s: %d/%d contract rows checked, no world initialized"),
		Passed && Checked ? TEXT("passed") : TEXT("failed"), Checked, Rows.Num());
	return Passed && Checked ? 0 : 1;
}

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
		const FString Filename = Directory * (FString(TEXT("MapCheck_")) + Map.GetBaseFilename() + TEXT(".txt"));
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
	FString PlacementManifest;
	if (Parse(*Params, TEXT("PlacedSections="), PlacementManifest, FALSE))
	{
		if (Tokens.Num() != 1)
		{
			warnf(NAME_Error, TEXT("Usage: PerformMapCheck <map-file> -PlacedSections=<manifest>"));
			return 1;
		}
		return CheckPlacedSections(Tokens(0), PlacementManifest);
	}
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
