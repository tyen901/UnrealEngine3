/* Native unattended import of editable world and package text. */
#include "../Inc/Editor.h"
#include "EngineMaterialClasses.h"
#include "EngineAnimClasses.h"
#include "EngineSoundClasses.h"
#include "FConfigCacheIni.h"
#include "UnStaticMesh.h"
#include "UnSkeletalMesh.h"
#include "PackedObjectGraph.inl"

namespace UE3::RetailEditor
{
void CreateAssetOnlyEngine();
UBOOL HydrateRetailSoundWave(USoundNodeWave& Dest, USoundNodeWave& Source);
UBOOL HydrateRetailTextureMovie(UTextureMovie& Dest, UTextureMovie& Source);
UBOOL HydrateRetailSkeletalMesh(USkeletalMesh& Mesh);
UClass* StaticClassLevelFactory();
}

BEGIN_COMMANDLET(BatchImport,Editor)
	void CreateCustomEngine() override
	{
		UE3::RetailEditor::CreateAssetOnlyEngine();
	}
END_COMMANDLET
IMPLEMENT_CLASS(UBatchImportCommandlet);

namespace UE3::RetailEditor
{
UClass* StaticClassBatchImportCommandlet() { return UBatchImportCommandlet::StaticClass(); }
}

namespace
{
struct FPackageImport
{
	FFilename Input, Output;
	UPackage* Package;
};


struct FPackedInput
{
	FFilename Source, Destination, Relative;
	FName Name, Language;
	DWORD Flags;
	TArray<INT> Dependencies;
};

void CollectPackedDependencies(ULinkerLoad& Linker, TArray<FPackedInput>& Inputs, INT InputIndex,
	const TMap<FName, INT>& Owners, TArray<INT>& Seen)
{
	TArray<INT>& Dependencies = Inputs(InputIndex).Dependencies;
	auto FindOwner = [&](FName Name) -> INT
	{
		const INT* Owner = Owners.Find(Name);
		return Owner && *Owner != InputIndex && Inputs(*Owner).Language == NAME_None ? *Owner + 1 : INDEX_NONE;
	};
	auto IncludeOwner = [&](INT Slot)
	{
		if (Slot > 0 && Seen(Slot - 1) != InputIndex + 1)
		{
			Seen(Slot - 1) = InputIndex + 1;
			Dependencies.AddItem(Slot - 1);
		}
	};

	TSet<INT> SeenForcedRoots;
	auto IncludePositiveRef = [&](INT Slot)
	{
		if (Slot <= 0 || !Linker.ExportMap.IsValidIndex(Slot - 1))
			return;
		const FObjectExport& Export = Linker.ExportMap(Slot - 1);
		if (Export.OuterIndex != ROOTPACKAGE_INDEX || !Export.HasAnyFlags(EF_ForcedExport))
			return;
		UBOOL AlreadySeen;
		SeenForcedRoots.Add(Slot, &AlreadySeen);
		if (!AlreadySeen && Linker.GetExportClassName(Slot - 1) == NAME_Package)
			IncludeOwner(FindOwner(Export.ObjectName));
	};

	// Retail DependsMap rows may be empty even when native object data uses
	// imports. Every import path terminates at a root import or crosses into a
	// positive outer. Visit those boundaries once, independent of DependsMap.
	for (INT I = 0; I < Linker.ImportMap.Num(); ++I)
	{
		const FObjectImport& Import = Linker.ImportMap(I);
		if (Import.OuterIndex == ROOTPACKAGE_INDEX && Import.ClassName == NAME_Package)
			IncludeOwner(FindOwner(Import.ObjectName));
		else if (Import.OuterIndex > 0)
			IncludePositiveRef(Import.OuterIndex);
	}
	// No ancestry walk: any nested reference's last edge into a forced root is
	// itself an OuterIndex in one of the two tables. Other positive references
	// can name the root directly, even when it has no children.
	for (INT E = 0; E < Linker.ExportMap.Num(); ++E)
	{
		const FObjectExport& Export = Linker.ExportMap(E);
		IncludePositiveRef(Export.ClassIndex);
		IncludePositiveRef(Export.SuperIndex);
		IncludePositiveRef(Export.OuterIndex);
		IncludePositiveRef(Export.ArchetypeIndex);
		if (Linker.DependsMap.IsValidIndex(E))
		{
			const TArray<INT>& Depends = Linker.DependsMap(E);
			for (INT D = 0; D < Depends.Num(); ++D)
				IncludePositiveRef(Depends(D));
		}
	}
}

struct FPackedDependencyOrder
{
	const TArray<FPackedInput>& Inputs;
	TArray<TArray<INT> >& Components;
	TArray<INT> Indices, Stack;
	TSet<INT> OnStack;
	INT NextIndex;

	FPackedDependencyOrder(const TArray<FPackedInput>& In, TArray<TArray<INT> >& Out)
		: Inputs(In), Components(Out), NextIndex(0)
	{
		Indices.Add(In.Num());
		for (INT I = 0; I < Indices.Num(); ++I)
			Indices(I) = INDEX_NONE;
		for (INT I = 0; I < Indices.Num(); ++I)
			if (Inputs(I).Language == NAME_None && Indices(I) == INDEX_NONE)
				Visit(I);
	}

	INT Visit(INT Index)
	{
		const INT Start = Indices(Index) = NextIndex++;
		INT Low = Start;
		Stack.AddItem(Index);
		OnStack.Add(Index);
		const TArray<INT>& Edges = Inputs(Index).Dependencies;
		for (INT I = 0; I < Edges.Num(); ++I)
		{
			const INT Dep = Edges(I);
			if (Indices(Dep) == INDEX_NONE)
				Low = Min(Low, Visit(Dep));
			else if (OnStack.Contains(Dep))
				Low = Min(Low, Indices(Dep));
		}
		if (Low == Start)
		{
			TArray<INT>& Cohort = *new(Components) TArray<INT>;
			INT Member;
			do
			{
				Member = Stack.Pop();
				OnStack.Remove(OnStack.FindId(Member));
				Cohort.AddItem(Member);
			}
			while (Member != Index);
		}
		return Low;
	}
};

UBOOL IsPackedAuthoringInput(const FFilename& Relative)
{
	const FString Extension = Relative.GetExtension().ToLower();
	if (Extension == TEXT("me1"))
		return TRUE;
	if (Extension != TEXT("upk"))
		return FALSE;

	// These root-level stores belong to Cook, not to the editable package graph.
	if (Relative != Relative.GetCleanFilename())
		return TRUE;
	const FString Product = Relative.GetBaseFilename().ToLower();
	return Product != TEXT("globalpersistentcookerdata") && Product != TEXT("guidcache") &&
		!Product.StartsWith(TEXT("refshadercache-")) && !Product.StartsWith(TEXT("localshadercache-"));
}

IMPLEMENT_COMPARE_CONSTREF(FString, PackedSourcePath,
{
	const INT Order = appStricmp(*A, *B);
	return Order ? Order : appStrcmp(*A, *B);
})

UBOOL PlanPackedInputs(FString SourceRoot, const FString& DestinationRoot,
	TArray<FPackedInput>& Inputs, TArray<TArray<INT> >& Cohorts)
{
	while (SourceRoot.EndsWith(TEXT("\\")) || SourceRoot.EndsWith(TEXT("/")))
		SourceRoot = SourceRoot.LeftChop(1);
	if (!SourceRoot.Len() || !appDirectoryExists(*SourceRoot))
	{
		warnf(NAME_Error, TEXT("Missing packed retail source root: %s"), *SourceRoot);
		return FALSE;
	}

	TArray<FString> Files;
	appFindFilesInDirectory(Files, *SourceRoot, TRUE, FALSE);
	Sort<USE_COMPARE_CONSTREF(FString, PackedSourcePath)>(Files.GetData(), Files.Num());
	TMap<FName, INT> Owners;
	for (INT I = 0; I < Files.Num(); ++I)
	{
		const FFilename Source(Files(I));
		const FFilename Relative = *Source.Mid(SourceRoot.Len() + 1);
		if (!IsPackedAuthoringInput(Relative))
			continue;
		const FName Name(*Source.GetBaseFilename());
		if (Owners.Find(Name))
		{
			warnf(NAME_Error, TEXT("Ambiguous packed package identity: %s"), *Source);
			return FALSE;
		}
		Owners.Set(Name, Inputs.Num());
		FPackedInput& Input = *new(Inputs) FPackedInput;
		Input.Source = Source;
		Input.Relative = Relative;
		Input.Name = Name;
		Input.Language = NAME_None;
	}

	for (INT I = 0; I < Inputs.Num(); ++I)
	{
		FPackedInput& Input = Inputs(I);
		const FString Stem = Input.Name.ToString();
		const INT Delimiter = Stem.InStr(TEXT("_"), TRUE);
		if (Delimiter != INDEX_NONE)
		{
			const FString Language = Stem.Mid(Delimiter + 1).ToUpper();
			const FString Product = Stem.Left(Delimiter);
			if (appGetRetailCookedLanguageExtensions().ContainsItem(Language) &&
				(Product.EndsWith(TEXT("_LOC")) || Product == TEXT("Startup") || Owners.Find(FName(*Product))))
				Input.Language = FName(*Language);
		}
	}

	UBOOL ValidInventory = TRUE;
	TArray<INT> Seen;
	Seen.AddZeroed(Inputs.Num());
	for (INT I = 0; I < Inputs.Num(); ++I)
	{
		FPackedInput& Input = Inputs(I);
		UObject::BeginLoad();
		ULinkerLoad* Linker = UObject::GetPackageLinker(NULL, *Input.Source, LOAD_NoVerify | LOAD_Quiet, NULL, NULL);
		UObject::EndLoad();
		if (!Linker)
		{
			warnf(NAME_Error, TEXT("Cannot open packed package tables: %s"), *Input.Source);
			ValidInventory = FALSE;
			continue;
		}
		Input.Flags = Linker->Summary.PackageFlags;
		if (!(Input.Flags & PKG_Cooked) || (Input.Flags & PKG_ContainsScript))
		{
			warnf(NAME_Error, TEXT("Not a packed retail asset or map (package flags 0x%08x): %s"), Input.Flags, *Input.Source);
			UObject::ResetLoaders(Linker->LinkerRoot);
			ValidInventory = FALSE;
			continue;
		}
		if (Input.Language == NAME_None)
		{
			Input.Destination = DestinationRoot * (Input.Relative.GetBaseFilename(FALSE) +
				((Input.Flags & PKG_ContainsMap) ? TEXT(".me1") : TEXT(".upk")));
			CollectPackedDependencies(*Linker, Inputs, I, Owners, Seen);
		}
		UObject::ResetLoaders(Linker->LinkerRoot);
	}
	if (!ValidInventory)
		return FALSE;
	FPackedDependencyOrder Order(Inputs, Cohorts);
	return Inputs.Num() != 0;
}

UBOOL AddJob(TArray<FPackageImport>& Jobs, const FString& Input, const FString& Output)
{
	if (!Input.Len() || !Output.Len())
		return FALSE;
	FPackageImport& Job = *new(Jobs) FPackageImport;
	Job.Input = *Input;
	Job.Output = *Output;
	Job.Package = NULL;
	const FString Dir = Job.Output.GetPath();
	return !Dir.Len() || GFileManager->MakeDirectory(*Dir, TRUE);
}

UBOOL ImportPackageText(const FPackageImport& Job, ET3DObjectPass Pass, TArray<UObject*>& Imported)
{
	FString Text, Header;
	if (!appLoadFileToString(Text, *Job.Input))
		return FALSE;
	const TCHAR* Body = *Text;
	if (!ParseLine(&Body, Header))
		return FALSE;
	const TCHAR* Cursor = *Header;
	FName Name(NAME_None);
	if (!GetBEGIN(&Cursor, TEXT("TopLevelPackage")) || !Parse(Cursor, TEXT("Name="), Name) ||
		Name != Job.Package->GetFName())
	{
		warnf(NAME_Error, TEXT("T3D package header does not match %s: %s"), *Job.Output, *Header);
		return FALSE;
	}
	return ImportT3DHierarchy(Job.Package, Body, Pass, GWarn, &Imported);
}

UBOOL FinalizeObjects(TArray<UObject*>& Imported)
{
	UMaterial* Special = NULL;
	UBOOL NeedsMaterials = FALSE;
	for (INT I = 0; I < Imported.Num(); ++I)
		if (Imported(I)->IsA(UMaterialInterface::StaticClass()) || Imported(I)->IsA(UStaticMesh::StaticClass()))
			NeedsMaterials = TRUE;
	if (NeedsMaterials)
	{
		GEngine->LoadConfig();
		Special = LoadObject<UMaterial>(NULL, *GEngine->DefaultMaterialName, NULL, LOAD_None, NULL);
		if (!Special || Special->GetPathName() != GEngine->DefaultMaterialName || !Special->bUsedAsSpecialEngineMaterial ||
			(Special->GetOutermost()->PackageFlags & PKG_Cooked))
		{
			warnf(NAME_Error, TEXT("Missing authored special material %s"), *GEngine->DefaultMaterialName);
			return FALSE;
		}
		GEngine->InitializeObjectReferences();
		Special->PostEditChange();
	}
	TSet<UMaterialInstance*> Pending;
	for (INT I = 0; I < Imported.Num(); ++I)
	{
		UObject* Obj = Imported(I);
		Obj->PostEditImport();
		if (UMaterialInstance* Instance = Cast<UMaterialInstance>(Obj))
			Pending.Add(Instance);
		else if (Obj != Special && !Obj->IsA(UStaticMesh::StaticClass()))
		{
			if (Obj->IsA(UTextureMovie::StaticClass()))
				Obj->PreEditChange(NULL); // PostLoad already opened the old decoder.
			Obj->PostEditChange();
		}
	}
	while (Pending.Num())
	{
		const INT Before = Pending.Num();
		for (TSet<UMaterialInstance*>::TIterator It(Pending); It; ++It)
		{
			UMaterialInstance* Instance = *It;
			if (!Pending.Contains(Cast<UMaterialInstance>(Instance->Parent)))
			{
				Instance->PostEditChange();
				It.RemoveCurrent();
			}
		}
		if (Before == Pending.Num())
		{
			warnf(NAME_Error, TEXT("Material instance parent cycle in the imported packages"));
			return FALSE;
		}
	}
	for (INT I = 0; I < Imported.Num(); ++I)
		if (Imported(I)->IsA(UStaticMesh::StaticClass()))
			Imported(I)->PostEditChange();
	return TRUE;
}

UObject* FindAuthoredMapObject(UObject* Source, UPackage* SourcePackage, UPackage* DestPackage)
{
	if (!Source)
		return NULL;
	if (Source == SourcePackage)
		return DestPackage;
	UObject* Outer = FindAuthoredMapObject(Source->GetOuter(), SourcePackage, DestPackage);
	return Outer ? UObject::StaticFindObjectFast(Source->GetClass(), Outer, Source->GetFName(), TRUE) : NULL;
}

struct FNativeBspImport
{
	UPackage* SourcePackage;
	UPackage* DestPackage;
	ULevel* SourceLevel;
	ULinkerLoad* SourceLinker;
	TMap<UObject*, UObject*> Mapped;
	TSet<UObject*> Payload;

	UBOOL IsSourcePayload(UObject* Obj) const
	{
		return Obj == SourceLevel->Model || Obj == SourceLevel->Model->Polys ||
			(Obj->IsA(UModelComponent::StaticClass()) && SourceLevel->ModelComponents.ContainsItem(static_cast<UModelComponent*>(Obj))) ||
			Obj->IsA(UShadowMap1D::StaticClass()) || Obj->IsA(UShadowMap2D::StaticClass()) ||
			Obj->IsA(ULightMapTexture2D::StaticClass()) || Obj->IsA(UShadowMapTexture2D::StaticClass());
	}

	void GetReferences(UObject* Obj, TArray<UObject*>& Refs) const
	{
		FArchiveObjectReferenceCollector Collector(&Refs, NULL, FALSE, FALSE, FALSE, TRUE);
		Collector.SetPortFlags(PPF_Duplicate);
		Obj->Serialize(Collector);
	}

	UBOOL IsCookedRef(UObject* Obj) const
	{
		return Obj->GetOutermost() == SourcePackage || (Obj->GetOutermost()->PackageFlags & PKG_Cooked) ||
			(SourceLinker && Obj->GetLinker() == SourceLinker);
	}

	UBOOL Bind(UObject* Source)
	{
		if (!Source || Mapped.Find(Source) || Payload.Contains(Source))
			return TRUE;
		if (Source->GetOutermost() != SourcePackage)
			return !IsCookedRef(Source);
		if (!IsSourcePayload(Source))
		{
			UObject* Dest = FindAuthoredMapObject(Source, SourcePackage, DestPackage);
			if (!Dest && Source->IsA(UPackage::StaticClass()) && Bind(Source->GetOuter()))
				Dest = UObject::CreatePackage(Mapped.FindRef(Source->GetOuter()), *Source->GetName());
			if (!Dest)
				return FALSE;
			Mapped.Set(Source, Dest);
			return TRUE;
		}
		if (UTexture2D* Texture = Cast<UTexture2D>(Source))
		{
			if (Texture->SourceArt.IsStoredInSeparateFile())
				return FALSE;
			for (INT I = 0; I < Texture->Mips.Num(); ++I)
			{
				if (Texture->Mips(I).Data.IsStoredInSeparateFile())
				{
					warnf(NAME_Error, TEXT("Baked BSP texture is not stored in the source map: %s"), *Texture->GetFullName());
					return FALSE;
				}
			}
		}
		Payload.Add(Source);
		TArray<UObject*> Refs;
		GetReferences(Source, Refs);
		Refs.AddUniqueItem(Source->GetOuter());
		for (INT I = 0; I < Refs.Num(); ++I)
		{
			if (!Bind(Refs(I)))
			{
				warnf(NAME_Error, TEXT("Cannot bind %s referenced by BSP %s"), *Refs(I)->GetFullName(), *Source->GetFullName());
				return FALSE;
			}
		}
		return TRUE;
	}

	UObject* Copy(UObject* Source)
	{
		if (UObject* ExistingCopy = Mapped.FindRef(Source))
			return ExistingCopy;
		UObject* DestOuter = Mapped.FindRef(Source->GetOuter());
		if (!DestOuter)
		{
			warnf(NAME_Error, TEXT("Unmapped native BSP owner for %s"), *Source->GetFullName());
			return NULL;
		}
		FObjectDuplicationParameters Params(Source, DestOuter);
		Params.DestName = Source->GetFName();
		Params.FlagMask = RF_Load & ~(RF_LoadContextFlags | RF_HasStack | RF_Native);
		Params.DuplicationSeed = Mapped;
		TMap<UObject*, UObject*> Created;
		Params.CreatedObjects = &Created;
		UObject* Result = UObject::StaticDuplicateObjectEx(Params);
		for (TMap<UObject*, UObject*>::TConstIterator It(Created); It; ++It)
		{
			if (!Payload.Contains(It.Key()) || It.Value()->GetOutermost() != DestPackage)
			{
				warnf(NAME_Error, TEXT("BSP duplication attempted to copy non-payload object %s"), *It.Key()->GetFullName());
				return NULL;
			}
			if (UTexture2D* Texture = Cast<UTexture2D>(It.Value()))
				Texture->TextureFileCacheName = NAME_None; // All copied bulk data is inline.
			Mapped.Set(It.Key(), It.Value());
		}
		return Result;
	}

	UBOOL CheckCopies()
	{
		for (TSet<UObject*>::TConstIterator It(Payload); It; ++It)
		{
			UObject* Source = *It;
			UObject* Copy = Mapped.FindRef(Source);
			if (!Copy || Copy->GetClass() != Source->GetClass() || Copy->GetOutermost() != DestPackage ||
				Copy->GetPathName(DestPackage) != Source->GetPathName(SourcePackage))
				return FALSE;
			TArray<UObject*> Refs;
			GetReferences(Copy, Refs);
			for (INT I = 0; I < Refs.Num(); ++I)
			{
				if (IsCookedRef(Refs(I)))
				{
					warnf(NAME_Error, TEXT("BSP %s retains a cooked reference to %s"), *Copy->GetFullName(), *Refs(I)->GetFullName());
					return FALSE;
				}
			}
		}
		return TRUE;
	}
};

UBOOL ImportNativeBsp(UWorld* World, const FString& SourceFilename)
{
	TGuardValue<UBOOL> LookupOnly(GIsImportingT3D, FALSE);
	UPackage* DestPackage = World->GetOutermost();
	const FFilename File(SourceFilename);
	if (File.GetExtension() != TEXT("me1") || FName(*File.GetBaseFilename()) != DestPackage->GetFName() ||
		GFileManager->FileSize(*File) < 0)
	{
		warnf(NAME_Error, TEXT("Native map source does not match %s: %s"), *DestPackage->GetName(), *File);
		return FALSE;
	}

	// Load under a separate root: references from the editable world must not
	// bind to retail objects that happen to have the same original paths.
	UPackage* Alias = UObject::CreatePackage(NULL, TEXT("_RetailBSPSource_"));
	UPackage* SourcePackage = UObject::LoadPackage(Alias, *File, LOAD_None);
	UWorld* SourceWorld = SourcePackage
		? FindObject<UWorld>(SourcePackage, *World->GetName()) : NULL;
	if (SourcePackage != Alias || !(SourcePackage->PackageFlags & PKG_Cooked) ||
		!SourceWorld || !SourceWorld->PersistentLevel || !SourceWorld->PersistentLevel->Model)
	{
		warnf(NAME_Error, TEXT("Cannot read native cooked BSP from %s"), *File);
		return FALSE;
	}
	ULevel* SourceLevel = SourceWorld->PersistentLevel;
	ULevel* DestLevel = World->PersistentLevel;
	FNativeBspImport Transfer = { SourcePackage, DestPackage, SourceLevel, SourceWorld->GetLinker() };
	if (!Transfer.Bind(SourceLevel->Model))
		return FALSE;
	for (INT I = 0; I < SourceLevel->ModelComponents.Num(); ++I)
		if (!Transfer.Bind(SourceLevel->ModelComponents(I)))
			return FALSE;

	UModel* Model = Cast<UModel>(Transfer.Copy(SourceLevel->Model));
	if (!Model)
		return FALSE;
	TArray<UModelComponent*> Components;
	for (INT I = 0; I < SourceLevel->ModelComponents.Num(); ++I)
	{
		UModelComponent* Source = SourceLevel->ModelComponents(I);
		UModelComponent* Component = Source ? Cast<UModelComponent>(Transfer.Copy(Source)) : NULL;
		if (Source && !Component)
			return FALSE;
		Components.AddItem(Component);
	}
	if (!Transfer.CheckCopies())
		return FALSE;

	TSet<FGuid> BakedGuids;
	for (INT I = 0; I < Components.Num(); ++I)
	{
		if (!Components(I))
			continue;
		const TIndirectArray<FModelElement>& Elements = Components(I)->GetElements();
		for (INT J = 0; J < Elements.Num(); ++J)
		{
			const FModelElement& Element = Elements(J);
			for (INT K = 0; K < Element.IrrelevantLights.Num(); ++K)
				BakedGuids.Add(Element.IrrelevantLights(K));
			if (IsValidRef(Element.LightMap))
				for (INT K = 0; K < Element.LightMap->LightGuids.Num(); ++K)
					BakedGuids.Add(Element.LightMap->LightGuids(K));
			for (INT K = 0; K < Element.ShadowMaps.Num(); ++K)
				if (Element.ShadowMaps(K))
					BakedGuids.Add(Element.ShadowMaps(K)->GetLightGuid());
		}
	}

	// The baked element associations key off the original light GUIDs. The
	// text importer may invalidate them when it finishes editing a light.
	for (TObjectIterator<ULightComponent> It; It; ++It)
	{
		ULightComponent* Source = *It;
		if (Source->GetOutermost() == SourcePackage)
		{
			ULightComponent* Dest = Cast<ULightComponent>(FindAuthoredMapObject(Source, SourcePackage, DestPackage));
			if (Dest)
			{
				Dest->LightGuid = Source->LightGuid;
				Dest->LightmapGuid = Source->LightmapGuid;
				Dest->bHasLightEverBeenBuiltIntoLightMap = Source->bHasLightEverBeenBuiltIntoLightMap;
			}
			else if ((Source->LightGuid.IsValid() && BakedGuids.Contains(Source->LightGuid)) ||
				(Source->LightmapGuid.IsValid() && BakedGuids.Contains(Source->LightmapGuid)))
			{
				warnf(NAME_Error, TEXT("No authored light for baked BSP reference %s"), *Source->GetFullName());
				return FALSE;
			}
		}
	}
	DestLevel->Model = Model;
	DestLevel->ModelComponents = Components;
	warnf(TEXT("Authored native BSP from %s: %i nodes, %i model components"), *File, Model->Nodes.Num(), Components.Num());
	return TRUE;
}


UBOOL HydratePackedPayload(const UE3::RetailEditor::FPackedDonorExport& Item, UObject& Object, const FString& PackedRoot, FFeedbackContext& Warn)
{
	using namespace UE3::RetailEditor;
	UBOOL Complete = TRUE;
	if (UTexture2D* Texture = Cast<UTexture2D>(&Object))
	{
		const FObjectExport& Export = Item.Linker->ExportMap(Item.ExportIndex);
		const FString PackedBulkPackage = !Export.HasAnyFlags(EF_ForcedExport) ? Item.Linker->Filename : FString();
		Complete = HydrateRetailTexture2D(*Texture, *CastChecked<UTexture2D>(Item.Source), PackedRoot, PackedBulkPackage);
	}
	else if (USoundNodeWave* Wave = Cast<USoundNodeWave>(&Object))
		Complete = HydrateRetailSoundWave(*Wave, *CastChecked<USoundNodeWave>(Item.Source));
	else if (UTextureMovie* Movie = Cast<UTextureMovie>(&Object))
		Complete = HydrateRetailTextureMovie(*Movie, *CastChecked<UTextureMovie>(Item.Source));
	else if (UStaticMesh* Mesh = Cast<UStaticMesh>(&Object))
		Complete = HydrateRetailStaticMesh(*Mesh);
	else if (USkeletalMesh* Mesh = Cast<USkeletalMesh>(&Object))
		Complete = HydrateRetailSkeletalMesh(*Mesh);
	else if (UAnimSequence* Sequence = Cast<UAnimSequence>(&Object))
	{
		UAnimSequence* Original = CastChecked<UAnimSequence>(Item.Source);
		if (!Sequence->RawAnimData.Num() && Original->CompressedTrackOffsets.Num())
			Complete = Original->DecodeCompressedRawTracks(Sequence->RawAnimData);
	}
	if (!Complete)
		Warn.Logf(NAME_Error, TEXT("Cannot author packed payload %s"), *Object.GetPathName());
	return Complete;
}

UBOOL LoadPackedCohort(const TArray<FPackedInput>& Inputs, const TArray<INT>& Cohort,
	TArray<UPackage*>& Donors, TArray<UE3::RetailEditor::FPackedDonorExport>& Items,
	ULinkerLoad** ScopedLinker = NULL)
{
	using namespace UE3::RetailEditor;
	TGuardValue<UBOOL> NoShaders(GForceMinimalShaderCompilation, TRUE);
	TGuardValue<UBOOL> DonorEditor(GIsEditor, FALSE);
	TGuardValue<UBOOL> DonorCommandlet(GIsUCC, FALSE);
	TArray<ULinkerLoad*> Linkers;
	UBOOL Complete = TRUE;
	UObject::BeginLoad();
	for (INT I = 0; I < Cohort.Num() && Complete; ++I)
	{
		const FPackedInput& Input = Inputs(Cohort(I));
		ULinkerLoad* Linker = UObject::GetPackageLinker(NULL, *Input.Source,
			LOAD_Quiet | LOAD_NoSeekFreeLinkerDetatch, NULL, NULL);
		if (!Linker || !Linker->LinkerRoot || !(Linker->Summary.PackageFlags & PKG_Cooked))
		{
			warnf(NAME_Error, TEXT("Cannot load packed source %s"), *Input.Source);
			Complete = FALSE;
			break;
		}
		Linkers.AddItem(Linker);
		Donors.AddUniqueItem(Linker->LinkerRoot);
		if (ScopedLinker)
			*ScopedLinker = Linker;
	}
	for (INT I = 0; I < Linkers.Num() && Complete; ++I)
	{
		ULinkerLoad* Linker = Linkers(I);
		const FName Language = Inputs(Cohort(I)).Language;
		Linker->LoadAllObjects(TRUE);
		for (INT E = 0; E < Linker->ExportMap.Num(); ++E)
		{
			if (!Linker->ExportMap(E)._Object)
				continue;
			FPackedDonorExport Item;
			if (!FPackedDonorExport::Capture(*Linker, E, Item, Language))
			{
				warnf(NAME_Error, TEXT("Cannot capture packed export %i in %s"), E + 1, *Linker->Filename);
				Complete = FALSE;
				break;
			}
			Items.AddItem(Item);
		}
	}
	UObject::EndLoad();
	return Complete;
}

const TMap<FName, FString>* GPackedCanonicalFiles = NULL;

UBOOL ResolvePackedCanonicalExport(ULinkerLoad& Physical, INT Index, UObject*& Resolved)
{
	if (!GPackedCanonicalFiles)
		return FALSE;
	INT Root = Index;
	for (INT Depth = 0; Depth < Physical.ExportMap.Num(); ++Depth)
	{
		const INT Outer = Physical.ExportMap(Root).OuterIndex;
		if (!Outer)
			break;
		if (Outer < 0 || !Physical.ExportMap.IsValidIndex(Outer - 1))
			return FALSE;
		Root = Outer - 1;
	}
	const FObjectExport& Owner = Physical.ExportMap(Root);
	if (Owner.OuterIndex || !Owner.HasAnyFlags(EF_ForcedExport) ||
		Physical.GetExportClassName(Root) != NAME_Package || Owner.ObjectName == Physical.LinkerRoot->GetFName())
		return FALSE;
	const FString* File = GPackedCanonicalFiles->Find(Owner.ObjectName);
	if (!File)
		return FALSE;

	const FString OwnerName = Owner.ObjectName.ToString();
	UPackage* Package = UObject::CreatePackage(NULL, *OwnerName);
	if (Index == Root)
	{
		Resolved = Package;
		return TRUE;
	}
	UClass* Class = Physical.ResolvePackedExportClass(Index);
	const FString Path = Physical.GetExportPathName(Index, NULL, TRUE);
	Resolved = Class ? UObject::StaticFindObject(Class, NULL, *Path, TRUE) : NULL;
	if (!Resolved && Class)
		Resolved = UObject::StaticLoadObject(Class, NULL, *Path, NULL, LOAD_Quiet, NULL);
	if (!Resolved || Resolved->GetOutermost() != Package || Resolved->GetClass() != Class)
	{
		warnf(NAME_Error, TEXT("No canonical export %s in %s (referenced by %s)"), *Path, **File, *Physical.Filename);
		Resolved = NULL;
	}
	return TRUE;
}

UBOOL AuthorPackedCohort(const TArray<FPackedInput>& Inputs, const TArray<INT>& Cohort, const FString& PackedRoot,
	const TMap<FName, FString>& AuthoredFiles, UBOOL& WorldReferencesReady)
{
	using namespace UE3::RetailEditor;
	TArray<UPackage*> Donors;
	TArray<FPackedDonorExport> Items;
	{
		TGuardValue<const TMap<FName, FString>*> Canonical(GPackedCanonicalFiles, &AuthoredFiles);
		TGuardValue<ULinkerLoad::FPackedForcedExportResolver> Resolve(
			ULinkerLoad::PackedForcedExportResolver, &ResolvePackedCanonicalExport);
		const INT Errors = GWarn->Errors.Num();
		if (!LoadPackedCohort(Inputs, Cohort, Donors, Items) || Errors != GWarn->Errors.Num())
			return FALSE;
	}

	const DWORD EditableFlags = PKG_AllowDownload | PKG_ClientOptional | PKG_ServerSideOnly |
		PKG_ContainsMap | PKG_ContainsFaceFXData | PKG_OnlyAffectSameLevelStaticLighting;
	{
		TGuardValue<UBOOL> NoRenderFallback(GForceMinimalShaderCompilation, TRUE);
		for (INT I = 0; I < Items.Num(); ++I)
		{
			const FPackedDonorExport& Item = Items(I);
			UObject* Object = Item.Source;
			if (Item.LogicalOwner != Item.Linker->LinkerRoot)
			{
				warnf(NAME_Error, TEXT("No standalone packed owner for %s in %s"), *Object->GetFullName(), *Item.Linker->Filename);
				return FALSE;
			}
			if (UPackage* Group = Cast<UPackage>(Object))
				Group->PackageFlags &= EditableFlags;
			else if (!HydratePackedPayload(Item, *Object, PackedRoot, *GWarn))
				return FALSE;
		}
	}

	// Native save tags the same UObject identities. Drop cooked loader state for
	// the entire dependency cohort before any member is saved.
	for (INT I = 0; I < Donors.Num(); ++I)
	{
		UPackage* Package = Donors(I);
		ULinkerLoad* Linker = ULinkerLoad::FindExistingLinkerForPackage(Package);
		if (Linker)
			Package->LookupAllOutstandingCrossLevelExports(Linker);
		UObject::ResetLoaders(Package);
		Package->PackageFlags &= EditableFlags;
	}

	for (INT I = 0; I < Cohort.Num(); ++I)
	{
		UPackage* Package = Donors(I);
		const FPackedInput& Input = Inputs(Cohort(I));
		if (!GFileManager->MakeDirectory(*Input.Destination.GetPath(), TRUE))
			return FALSE;
		UBOOL Saved;
		if (Input.Flags & PKG_ContainsMap)
		{
			UWorld* World = FindObject<UWorld>(Package, TEXT("TheWorld"));
			if (!World)
				return FALSE;
			TGuardValue<UWorld*> AuthoredWorld(GWorld, World);
			if (!WorldReferencesReady)
			{
				GEngine->LoadConfig();
				GEngine->InitializeObjectReferences();
				WorldReferencesReady = TRUE;
			}
			World->Init();
			Saved = World->SaveWorld(*Input.Destination, FALSE, FALSE, FALSE);
		}
		else
			Saved = UObject::SavePackage(Package, NULL, RF_Public | RF_Standalone, *Input.Destination, GWarn);
		if (!Saved || !GPackageFileCache->CachePackage(*Input.Destination, TRUE, FALSE))
		{
			warnf(NAME_Error, TEXT("Cannot publish editable package %s from %s"), *Input.Destination, *Input.Source);
			return FALSE;
		}
		warnf(TEXT("Saved editable %s"), *Input.Destination);
	}
	return TRUE;
}

UBOOL AuthorPackedScope(const TArray<FPackedInput>& Inputs, INT Index, const FString& PackedRoot,
	const FString& OutputRoot, const TMap<FName, FString>& AuthoredFiles)
{
	using namespace UE3::RetailEditor;
	const FPackedInput& Input = Inputs(Index);
	TArray<INT> Work;
	Work.AddItem(Index);
	TArray<UPackage*> Donors;
	TArray<FPackedDonorExport> Items;
	ULinkerLoad* Physical = NULL;
	if (!LoadPackedCohort(Inputs, Work, Donors, Items, &Physical))
		return FALSE;

	TSet<UPackage*> ScopedOwners;
	for (INT I = 0; I < Items.Num(); ++I)
		ScopedOwners.Add(Items(I).LogicalOwner);
	TMap<UObject*, UObject*> BaseDependencies;
	for (FObjectIterator It; It; ++It)
	{
		UObject* Object = *It;
		UPackage* Owner = Object->GetOutermost();
		if (ScopedOwners.Contains(Owner) || (Owner->PackageFlags & PKG_Cooked))
			continue;
		const FString* ExpectedPath = AuthoredFiles.Find(Owner->GetFName());
		ULinkerLoad* Linker = Object->GetLinker();
		if (!Linker && Object == Owner)
			Linker = ULinkerLoad::FindExistingLinkerForPackage(Owner);
		if (ExpectedPath && Linker && Linker->LinkerRoot == Owner &&
			appConvertRelativePathToFull(Linker->Filename) == appConvertRelativePathToFull(*ExpectedPath))
			BaseDependencies.Set(Object, Object);
	}

	const FPackedProductScope Scope{Physical, Input.Language, AuthoredFiles};
	FPackedObjectGraph Graph;
	if (!Graph.Build(Donors, Items, BaseDependencies, PackedRoot, HydratePackedPayload, *GWarn, &Scope))
		return FALSE;

	const FString Directory = OutputRoot * Input.Relative;
	if (!GFileManager->MakeDirectory(*Directory, TRUE))
		return FALSE;
	for (INT I = 0; I < Graph.Packages.Num(); ++I)
	{
		const FPackedGraphPackage& Pair = Graph.Packages(I);
		FFilename File(Directory * (Pair.Editable->GetName() + TEXT(".upk")));
		if (Pair.Donor != Physical->LinkerRoot)
			File = File.GetLocalizedFilename(*Input.Language.ToString());
		if (!UObject::SavePackage(Pair.Editable, NULL, RF_Public | RF_Standalone, *File, GWarn))
			return FALSE;
		warnf(TEXT("Saved editable scope %s"), *File);
		UObject::ResetLoaders(Pair.Editable);
		UObject::ResetLoaders(Pair.Donor);
	}
	for (INT I = 0; I < Donors.Num(); ++I)
		UObject::ResetLoaders(Donors(I));
	return TRUE;
}

UBOOL AuthorPackedInventory(const FString& SourceRoot, const FString& ContentRoot)
{
	TArray<FPackedInput> Inputs;
	TArray<TArray<INT> > Cohorts;
	FString Source = appConvertRelativePathToFull(SourceRoot);
	FString Destination = appConvertRelativePathToFull(ContentRoot);
	FMapPackageFileCache::NormalizePathSeparators(Source);
	FMapPackageFileCache::NormalizePathSeparators(Destination);
	const auto Delimited = [](const FString& Path)
	{
		return Path.EndsWith(PATH_SEPARATOR) ? Path : Path + PATH_SEPARATOR;
	};
	if (!SourceRoot.Len() || !ContentRoot.Len() || Delimited(Source).StartsWith(*Delimited(Destination)) ||
		Delimited(Destination).StartsWith(*Delimited(Source)))
	{
		warnf(NAME_Error, TEXT("Packed source and editable Content must be disjoint"));
		return FALSE;
	}
	if (!PlanPackedInputs(Source, Destination, Inputs, Cohorts))
		return FALSE;
	TMap<FName, FString> AuthoredFiles;
	for (INT I = 0; I < Inputs.Num(); ++I)
		if (Inputs(I).Language == NAME_None)
		{
			if (!GPackageFileCache->CachePackage(*Inputs(I).Source, TRUE, FALSE))
				return FALSE;
			AuthoredFiles.Set(Inputs(I).Name, Inputs(I).Destination);
		}
	const UBOOL EngineWasRooted = GEngine->HasAnyFlags(RF_RootSet);
	if (!EngineWasRooted)
		GEngine->AddToRoot();
	UBOOL Complete = TRUE;
	UBOOL WorldReferencesReady = FALSE;
	for (INT I = 0; I < Cohorts.Num() && Complete; ++I)
	{
		warnf(TEXT("Authoring packed cohort %i/%i (%i packages), starting with %s"),
			I + 1, Cohorts.Num(), Cohorts(I).Num(), *Inputs(Cohorts(I)(0)).Relative);
		Complete = AuthorPackedCohort(Inputs, Cohorts(I), Source, AuthoredFiles, WorldReferencesReady);
		if (Complete && (Cohorts(I).Num() > 1 || (I & 7) == 7))
			UObject::CollectGarbage(RF_Native);
	}
	const FString ScopedOutput = FFilename(Destination).GetPath() * TEXT("LocalizedContent");
	for (INT I = 0; I < Inputs.Num() && Complete; ++I)
		if (Inputs(I).Language != NAME_None)
		{
			UObject::CollectGarbage(RF_Native);
			Complete = AuthorPackedScope(Inputs, I, Source, ScopedOutput, AuthoredFiles);
		}
	if (!EngineWasRooted)
		GEngine->RemoveFromRoot();
	return Complete;
}

UBOOL ImportMap(const FPackageImport& Job, const FString& NativeMapSource)
{
	GEngine->LoadConfig();
	GEngine->InitializeObjectReferences();
	{
		TGuardValue<UBOOL> EditorWorld(GIsUCC, FALSE);
		UWorld::CreateNew();
	}
	UPackage* Pkg = GWorld->GetOutermost();
	const FString Name = Job.Output.GetBaseFilename();
	if (!Pkg->Rename(*Name, NULL, REN_Test) || !Pkg->Rename(*Name, NULL, REN_ForceNoResetLoaders))
		return FALSE;
	UFactory* Factory = ConstructObject<UFactory>(UE3::RetailEditor::StaticClassLevelFactory());
	const INT Errors = GWarn->Errors.Num();
	return ImportObject<UWorld>(Pkg, GWorld->GetFName(), RF_Transactional, *Job.Input, NULL, Factory) == GWorld &&
		Errors == GWarn->Errors.Num() &&
		(!NativeMapSource.Len() || ImportNativeBsp(GWorld, NativeMapSource)) &&
		Errors == GWarn->Errors.Num() && GWorld->SaveWorld(*Job.Output, FALSE, FALSE, FALSE);
}
}

INT UBatchImportCommandlet::Main(const FString& Params)
{
	TArray<FPackageImport> Jobs;
	const TCHAR* Cursor = *Params;
	FString First;
	if (!ParseToken(Cursor, First, FALSE))
		return 1;
	// Load the project's actual script packages, not the installed game's cooked script.
	TArray<FString> Scripts;
	GConfig->GetArray(appEditorEngineScriptConfigSection(), TEXT("EditPackages"), Scripts, GEngineIni);
	for (INT I = 0; I < Scripts.Num(); ++I)
	{
		UPackage* Script = LoadPackage(NULL, *Scripts(I), LOAD_None);
		if (!Script || (Script->PackageFlags & PKG_Cooked))
		{
			warnf(NAME_Error, TEXT("Missing authored script package %s"), *Scripts(I));
			return 1;
		}
	}
	const FString PackedPrefix(TEXT("-PackedRoot="));
	if (First.StartsWith(PackedPrefix))
	{
		FString Output;
		const FString ContentPrefix(TEXT("-ContentRoot="));
		if (!ParseToken(Cursor, Output, FALSE) || !Output.StartsWith(ContentPrefix))
		{
			warnf(NAME_Error, TEXT("BatchImport -PackedRoot=<CookedPC> -ContentRoot=<authored Content>"));
			return 1;
		}
		return AuthorPackedInventory(First.Mid(PackedPrefix.Len()).TrimQuotes(),
			Output.Mid(ContentPrefix.Len()).TrimQuotes()) ? 0 : 1;
	}
	const FString BatchPrefix(TEXT("-PackageBatch="));
	if (First.StartsWith(BatchPrefix))
	{
		FString Lines, Line;
		if (!appLoadFileToString(Lines, *First.Mid(BatchPrefix.Len())))
			return 1;
		const TCHAR* Cursor = *Lines;
		while (ParseLine(&Cursor, Line, TRUE))
		{
			FString Input, Output;
			if (Line.Len() && (!Line.Split(TEXT("\t"), &Input, &Output) || !AddJob(Jobs, Input, Output)))
				return 1;
		}
	}
	else
	{
		FString Output;
		if (!ParseToken(Cursor, Output, FALSE) || !AddJob(Jobs, First, Output))
		{
			warnf(NAME_Error, TEXT("Usage: BatchImport <text> <output> or -PackageBatch=<TSV file>"));
			return 1;
		}
	}
	if (!Jobs.Num())
		return 1;
	TGuardValue<UBOOL> Importing(GIsImportingT3D, TRUE);
	if (Jobs.Num() == 1 && Jobs(0).Input.GetExtension() == TEXT("t3d"))
	{
		FString NativeMapSource;
		const FString SourcePrefix(TEXT("-NativeMapSource="));
		FString Token;
		while (ParseToken(Cursor, Token, FALSE))
		{
			if (Token.StartsWith(SourcePrefix))
			{
				NativeMapSource = Token.Mid(SourcePrefix.Len()).TrimQuotes();
				if (!NativeMapSource.Len())
					return 1;
				break;
			}
		}
		if (!ImportMap(Jobs(0), NativeMapSource))
			return 1;
		warnf(TEXT("Saved editable map %s"), *Jobs(0).Output);
		return 0;
	}
	for (INT I = 0; I < Jobs.Num(); ++I)
	{
		FPackageImport& Job = Jobs(I);
		if (Job.Input.GetExtension() != TEXT("t3dpkg"))
			return 1;
		Job.Package = GFileManager->FileSize(*Job.Output) >= 0 ? LoadPackage(NULL, *Job.Output, LOAD_None)
			: CreatePackage(NULL, *Job.Output.GetBaseFilename());
		if (!Job.Package || Job.Package->GetName() != Job.Output.GetBaseFilename() ||
			(Job.Package->PackageFlags & (PKG_Cooked | PKG_ContainsScript | PKG_ContainsMap)))
		{
			warnf(NAME_Error, TEXT("Not an editable asset package: %s"), *Job.Output);
			return 1;
		}
	}
	TArray<UObject*> Imported;
	const INT Errors = GWarn->Errors.Num();
	for (ET3DObjectPass Pass : { T3D_Allocate, T3D_Apply })
		for (INT I = 0; I < Jobs.Num(); ++I)
			if (!ImportPackageText(Jobs(I), Pass, Imported) || Errors != GWarn->Errors.Num())
			{
				warnf(NAME_Error, TEXT("Native T3D import failed: %s"), *Jobs(I).Input);
				return 1;
			}
	if (!FinalizeObjects(Imported) || Errors != GWarn->Errors.Num())
		return 1;
	for (INT I = 0; I < Jobs.Num(); ++I)
	{
		FPackageImport& Job = Jobs(I);
		if (!SavePackage(Job.Package, NULL, RF_Standalone | RF_Public, *Job.Output, GWarn))
			return 1;
		GPackageFileCache->CachePackage(*Job.Output, TRUE, FALSE);
		warnf(TEXT("Saved editable package %s"), *Job.Output);
	}
	return 0;
}
