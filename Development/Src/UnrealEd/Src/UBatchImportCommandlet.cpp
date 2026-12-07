/* Native authoring of editable game content directly from packed retail archives. */
#include "../Inc/Editor.h"
#include "EngineMaterialClasses.h"
#include "EngineAnimClasses.h"
#include "EngineSoundClasses.h"
#include "FConfigCacheIni.h"
#include "UnStaticMesh.h"
#include "UnSkeletalMesh.h"
#include "PackedDonorExport.inl"
#include "ScriptAssetPackage.h"

namespace UE3::RetailEditor
{
void CreateAssetOnlyEngine();
UBOOL HydrateRetailSoundWave(USoundNodeWave& Wave);
UBOOL HydrateRetailTextureMovie(UTextureMovie& Movie);
UBOOL HydrateRetailSkeletalMesh(USkeletalMesh& Mesh);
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
struct FPackedInput
{
	FFilename Source, Destination, Relative;
	FName Name, Language;
	DWORD Flags;
	UBOOL bScriptArchive;
	TSet<FName> ForcedOwners;
	TMap<INT, INT> UnionExports, UnionImports;
	TArray<FName> LocalizedOwners;
	TArray<INT> Dependencies;
};

// One path node per logical UObject, not one package-sized donor per carrier.
// Native UE3 permits distinct classes with the same Outer and FName.
struct FPackedPathKey
{
	INT Parent;
	FName Name, ClassName, ClassPackage;
	friend UBOOL operator==(const FPackedPathKey& A, const FPackedPathKey& B)
	{
		return A.Parent == B.Parent && A.Name == B.Name &&
			A.ClassName == B.ClassName && A.ClassPackage == B.ClassPackage;
	}
	friend DWORD GetTypeHash(const FPackedPathKey& Key)
	{
		DWORD Hash = DWORD(Key.Parent) * 16777619u ^ GetTypeHash(Key.Name);
		Hash = Hash * 16777619u ^ GetTypeHash(Key.ClassName);
		return Hash * 16777619u ^ GetTypeHash(Key.ClassPackage);
	}
};

struct FPackedBaseUnion
{
	struct FNode
	{
		FPackedPathKey Key;
		FName Owner;
		INT Source = INDEX_NONE, Row = INDEX_NONE;
		UBOOL Required = FALSE;
		UObject* Live = NULL;
	};
	struct FOwner
	{
		INT Standalone = INDEX_NONE;
		INT Remaining = 0;
		UBOOL Deferred = FALSE;
		UPackage* Package = NULL;
		UObjectReferencer* Pins = NULL;
		TArray<INT> Bound;
		TSet<INT> ReferencedRows;
		FString File;
	};
	TMap<FPackedPathKey, INT> Paths;
	TArray<FNode> Nodes;
	TMap<FName, FOwner> Owners;
	TMap<ULinkerLoad*, const FPackedInput*> Loading;
	TMap<INT, ULinkerLoad*> Donors;

	~FPackedBaseUnion()
	{
		for (TMap<FName, FOwner>::TIterator It(Owners); It; ++It)
			if (It.Value().Pins)
				It.Value().Pins->RemoveFromRoot();
	}

	INT Node(INT Parent, FName Name, FName ClassName, FName ClassPackage)
	{
		const FPackedPathKey Key{ Parent, Name, ClassName, ClassPackage };
		if (const INT* Found = Paths.Find(Key))
			return *Found;
		FNode New;
		New.Key = Key;
		New.Owner = Parent == INDEX_NONE ? Name : Nodes(Parent).Owner;
		const INT Id = Nodes.AddItem(New);
		Paths.Set(Key, Id);
		return Id;
	}

	UBOOL Index(ULinkerLoad& Physical, INT Source, TArray<FPackedInput>& Inputs, const TMap<FName, INT>& Files)
	{
		FPackedInput& Input = Inputs(Source);
		// Memoize mixed import/export outer chains, including rejected roots.
		TArray<INT> Cache;
		const INT Imports = Physical.ImportMap.Num();
		Cache.Init(-2, Imports + 1 + Physical.ExportMap.Num());
		auto Path = [&](auto&& Self, INT Slot) -> INT
		{
			if (!Slot || !Cache.IsValidIndex(Imports + Slot))
				return INDEX_NONE;
			INT& Id = Cache(Imports + Slot);
			if (Id != -2)
				return Id;
			Id = INDEX_NONE;
			const FObjectResource& Row = Slot > 0
				? static_cast<const FObjectResource&>(Physical.ExportMap(Slot - 1))
				: static_cast<const FObjectResource&>(Physical.ImportMap(-Slot - 1));
			INT Parent = INDEX_NONE;
			if (Row.OuterIndex)
			{
				Parent = Self(Self, Row.OuterIndex);
				if (Parent == INDEX_NONE)
					return Id;
			}
			else
			{
				const INT* File = Files.Find(Row.ObjectName);
				if ((File && Inputs(*File).bScriptArchive) ||
					(Slot > 0 && !Physical.ExportMap(Slot - 1).HasAnyFlags(EF_ForcedExport)))
					return Id;
			}
			const FName ClassName = Slot > 0 ? Physical.GetExportClassName(Slot - 1) : Physical.ImportMap(-Slot - 1).ClassName;
			FName ClassPackage = Slot > 0 ? Physical.GetExportClassPackage(Slot - 1) : Physical.ImportMap(-Slot - 1).ClassPackage;
			if (Input.bScriptArchive && ClassPackage == Physical.LinkerRoot->GetFName())
				ClassPackage = Input.Name;
			if (Parent != INDEX_NONE || (ClassName == NAME_Package && ClassPackage == NAME_Core))
				Id = Node(Parent, Row.ObjectName, ClassName, ClassPackage);
			return Id;
		};
		for (INT I = 0; I < Physical.ExportMap.Num(); ++I)
		{
			const INT Id = Path(Path, I + 1);
			if (Id == INDEX_NONE)
				continue;
			Input.UnionExports.Set(I, Id);
			FNode& N = Nodes(Id);
			if (N.Row == INDEX_NONE || (Input.bScriptArchive && !Inputs(N.Source).bScriptArchive))
			{
				N.Source = Source; N.Row = I;
			}
			// A physical export may name an imported outer without duplicating its
			// package row. Only namespace groups can exist without an export payload.
			for (INT At = Id; At != INDEX_NONE && !Nodes(At).Required; At = Nodes(At).Key.Parent)
			{
				FNode& Ancestor = Nodes(At);
				Ancestor.Required = TRUE;
				if (Ancestor.Source == INDEX_NONE && Ancestor.Key.ClassName == NAME_Package &&
					Ancestor.Key.ClassPackage == NAME_Core)
					Ancestor.Source = Source;
			}
		}
		for (INT I = 0; I < Imports; ++I)
		{
			const INT Id = Path(Path, -I - 1);
			if (Id != INDEX_NONE)
				Input.UnionImports.Set(I, Id);
		}
		return TRUE;
	}

	void PreferStandaloneRows(ULinkerLoad& Physical, INT Source, INT RootId)
	{
		TArray<INT> Cache;
		Cache.Init(-2, Physical.ExportMap.Num());
		auto Match = [&](auto&& Self, INT Row) -> INT
		{
			INT& Id = Cache(Row);
			if (Id != -2)
				return Id;
			Id = INDEX_NONE;
			const FObjectExport& Export = Physical.ExportMap(Row);
			if (Export.OuterIndex < 0 || (!Export.OuterIndex && Export.HasAnyFlags(EF_ForcedExport)))
				return Id;
			const INT Parent = Export.OuterIndex ? Self(Self, Export.OuterIndex - 1) : RootId;
			if (Parent != INDEX_NONE)
			{
				const FPackedPathKey Key{Parent, Export.ObjectName, Physical.GetExportClassName(Row),
					Physical.GetExportClassPackage(Row)};
				if (const INT* Found = Paths.Find(Key))
				{
					Id = *Found;
					FNode& N = Nodes(Id);
					if (N.Required)
					{
						N.Source = Source;
						N.Row = Row;
					}
				}
			}
			return Id;
		};
		for (INT I = 0; I < Physical.ExportMap.Num(); ++I)
			Match(Match, I);
	}

	UBOOL Plan(TArray<FPackedInput>& Inputs, const FString& Destination,
		TMap<FName, FString>& AuthoredFiles, TMap<FName, FString>& PhysicalFiles)
	{
		// Only reopen the tables of real owners that also have embedded copies.
		// A file's existence says nothing about which exact typed exports it owns.
		for (INT I = 0; I < Inputs.Num(); ++I)
		{
			FPackedInput& Input = Inputs(I);
			if (!Input.Destination.Len())
				continue;
			const FPackedPathKey Key{INDEX_NONE, Input.Name, NAME_Package, NAME_Core};
			const INT* RootId = Paths.Find(Key);
			if (!RootId || Nodes(*RootId).Source == INDEX_NONE)
				continue;
			UObject::BeginLoad();
			ULinkerLoad* Linker = UObject::GetPackageLinker(NULL, *Input.Source, LOAD_NoVerify | LOAD_Quiet, NULL, NULL);
			UObject::EndLoad();
			if (!Linker)
				return FALSE;
			PreferStandaloneRows(*Linker, I, *RootId);
			UObject::ResetLoaders(Linker->LinkerRoot);
			FOwner& Owner = Owners.FindOrAdd(Input.Name);
			Owner.Standalone = I;
			Owner.File = Input.Destination;
			Nodes(*RootId).Source = I;
			Nodes(*RootId).Row = INDEX_NONE; // the real LinkerRoot, not an export slot
			Input.ForcedOwners.Add(Input.Name);
		}
		for (INT I = 0; I < Nodes.Num(); ++I)
		{
			FNode& N = Nodes(I);
			if (N.Source == INDEX_NONE)
				continue;
			if (FOwner* Owner = Owners.Find(N.Owner))
				if (Owner->Standalone != INDEX_NONE)
				{
					if (N.Source == Owner->Standalone && N.Row != INDEX_NONE)
						Owner->ReferencedRows.Add(N.Row);
					else if (N.Source != Owner->Standalone && N.Row != INDEX_NONE)
					{
						Inputs(N.Source).ForcedOwners.Add(N.Owner);
						Owner->Deferred = TRUE;
					}
					continue;
				}
			Inputs(N.Source).ForcedOwners.Add(N.Owner);
			if (N.Key.Parent == INDEX_NONE)
			{
				const FString File = Destination * TEXT("Packages") * (N.Owner.ToString() + TEXT(".upk"));
				Owners.FindOrAdd(N.Owner).File = File;
				AuthoredFiles.Set(N.Owner, File);
				PhysicalFiles.Set(N.Owner, Inputs(N.Source).Source);
			}
		}
		for (INT I = 0; I < Inputs.Num(); ++I)
		{
			FPackedInput& In = Inputs(I);
			TSet<INT> Edges;
			for (TMap<INT, INT>::TIterator It(In.UnionExports); It; ++It)
			{
				const INT Source = Nodes(It.Value()).Source;
				if (Source == INDEX_NONE) It.RemoveCurrent();
				else if (Nodes(It.Value()).Key.Parent != INDEX_NONE) Edges.Add(Source);
			}
			for (TMap<INT, INT>::TIterator It(In.UnionImports); It; ++It)
			{
				const INT Source = Nodes(It.Value()).Source;
				if (Source == INDEX_NONE)
					It.RemoveCurrent();
				else if (Nodes(It.Value()).Key.Parent != INDEX_NONE)
					Edges.Add(Source);
			}
			for (TSet<INT>::TConstIterator It(Edges); It; ++It)
				if (*It != I)
					In.Dependencies.AddItem(*It);
			for (TSet<FName>::TConstIterator It(In.ForcedOwners); It; ++It)
				++Owners.Find(*It)->Remaining;
		}
		Paths.Empty(); // The runtime works directly in the physical row tables.
		return TRUE;
	}

	UPackage* Root(FName Name)
	{
		FOwner& Owner = *Owners.Find(Name);
		if (!Owner.Remaining)
		{
			UPackage* Live = FindObject<UPackage>(NULL, *Name.ToString());
			return Live && Live->IsFullyLoaded() ? Live : UObject::LoadPackage(NULL, *Owner.File, LOAD_Quiet);
		}
		if (Owner.Standalone != INDEX_NONE && !Owner.Deferred)
			return UObject::CreatePackage(NULL, *Name.ToString());
		if (!Owner.Pins)
		{
			Owner.Package = UObject::CreatePackage(NULL, *Name.ToString());
			if (Owner.Standalone == INDEX_NONE)
				Owner.Package->PackageFlags |= PKG_ServerSideOnly;
			Owner.Pins = ConstructObject<UObjectReferencer>(UObjectReferencer::StaticClass(),
				UObject::GetTransientPackage(), NAME_None, RF_Transient);
			Owner.Pins->AddToRoot();
			Owner.Pins->ReferencedObjects.AddItem(Owner.Package);
		}
		return Owner.Package;
	}

	UObject* Object(INT Id)
	{
		FNode& N = Nodes(Id);
		if (N.Live)
			return N.Live;
		if (N.Key.Parent == INDEX_NONE)
			return Root(N.Owner);
		if (N.Row != INDEX_NONE)
			if (ULinkerLoad* Physical = Donors.FindRef(N.Source))
				return Physical->CreatePackedExport(N.Row);
		UObject* Outer = Object(N.Key.Parent);
		if (!Outer)
			return NULL;
		if (N.Required && N.Row == INDEX_NONE && N.Key.ClassName == NAME_Package && N.Key.ClassPackage == NAME_Core)
			return UObject::CreatePackage(Outer, *N.Key.Name.ToString());
		UObject* ClassPackage = UObject::StaticFindObjectFast(UPackage::StaticClass(), NULL, N.Key.ClassPackage, TRUE);
		UClass* Class = ClassPackage ? Cast<UClass>(UObject::StaticFindObjectFast(UClass::StaticClass(),
			ClassPackage, N.Key.ClassName, TRUE)) : NULL;
		return Class ? UObject::StaticFindObjectFast(Class, Outer, N.Key.Name, TRUE) : NULL;
	}

	void Retain(ULinkerLoad& Linker, INT Index, UObject* Object)
	{
		const FPackedInput* Input = Loading.FindRef(&Linker);
		const INT* Id = Input ? Input->UnionExports.Find(Index) : NULL;
		if (Id && !Nodes(*Id).Live)
		{
			FNode& N = Nodes(*Id);
			FOwner& Owner = *Owners.Find(N.Owner);
			if (Owner.Standalone != INDEX_NONE && !Owner.Deferred)
				return;
			if (!Owner.Pins)
				Root(N.Owner);
			Owner.Bound.AddItem(*Id);
			Owner.Pins->ReferencedObjects.AddItem(Object);
			N.Live = Object;
		}
	}

	UBOOL IsDeferredStandalone(FName Name) const
	{
		const FOwner* Owner = Owners.Find(Name);
		return Owner && Owner->Deferred;
	}

	void RetainStandalone(UObject* Object)
	{
		const FName Name = Object->GetOutermost()->GetFName();
		FOwner* Owner = Owners.Find(Name);
		if (!Owner || !Owner->Deferred)
			return;
		// Keep the native save roots, not the physical carrier or its linker.
		// Private rows explicitly addressed by other carriers must also survive.
		if (Object->HasAnyFlags(RF_Public | RF_Standalone) || Object->IsA(UWorld::StaticClass()) ||
			Owner->ReferencedRows.Contains(Object->GetLinkerIndex()))
		{
			if (!Owner->Pins)
				Root(Name);
			Owner->Pins->ReferencedObjects.AddItem(Object);
		}
	}

	template<typename TSaveStandalone>
	UBOOL Finish(FName Name, TSaveStandalone&& SaveStandalone)
	{
		FOwner& Owner = *Owners.Find(Name);
		if (--Owner.Remaining || (Owner.Standalone != INDEX_NONE && !Owner.Deferred))
			return TRUE;
		if (Owner.Deferred)
		{
			if (!SaveStandalone(Owner.Standalone, Owner.Package))
				return FALSE;
		}
		else
		{
			Owner.Package->PackageFlags &= ~PKG_ServerSideOnly;
			Owner.Package->MarkAsFullyLoaded();
			if (!GFileManager->MakeDirectory(*FFilename(Owner.File).GetPath(), TRUE) ||
				!UObject::SavePackage(Owner.Package, NULL, RF_Public | RF_Standalone, *Owner.File, GWarn) ||
				!GPackageFileCache->CachePackage(*Owner.File, TRUE, FALSE))
				return FALSE;
			warnf(TEXT("Saved editable %s"), *Owner.File);
		}
		for (INT I = 0; I < Owner.Bound.Num(); ++I)
			Nodes(Owner.Bound(I)).Live = NULL;
		Owner.Bound.Empty();
		Owner.Pins->RemoveFromRoot();
		Owner.Pins = NULL;
		Owner.Package = NULL;
		return TRUE;
	}
};

FPackedBaseUnion* GPackedBaseUnion = NULL;

UBOOL ResolvePackedUnionExport(ULinkerLoad& Physical, INT Index, UObject*& Resolved)
{
	FPackedBaseUnion* Union = GPackedBaseUnion;
	const FPackedInput* Input = Union ? Union->Loading.FindRef(&Physical) : NULL;
	const INT* Id = Input ? Input->UnionExports.Find(Index) : NULL;
	if (!Id)
		return FALSE;
	const FPackedBaseUnion::FNode& Node = Union->Nodes(*Id);
	if (Node.Key.Parent != INDEX_NONE && Union->Donors.FindRef(Node.Source) == &Physical && Node.Row == Index)
		return FALSE;
	Resolved = Union->Object(*Id);
	if (!Resolved)
		warnf(NAME_Error, TEXT("Cannot resolve forced export %d (%s %s.%s) in %s"), Index + 1,
			*Node.Key.ClassName.ToString(), *Node.Owner.ToString(), *Node.Key.Name.ToString(), *Physical.Filename);
	return TRUE;
}

ULinkerLoad* OpenPackedArchive(const FPackedInput& Input, DWORD Flags)
{
	if (!Input.bScriptArchive)
		return UObject::GetPackageLinker(NULL, *Input.Source, Flags, NULL, NULL);

	// The basename belongs to the rebuilt script package already loaded by
	// the commandlet. Open the cooked archive under a separate physical root.
	const FName Alias = UObject::MakeUniqueObjectName(NULL, UPackage::StaticClass(), FName(TEXT("_PackedScript")));
	return ULinkerLoad::CreateLinker(UObject::CreatePackage(NULL, *Alias.ToString()),
		*Input.Source, Flags | LOAD_NoVerify);
}

UBOOL CollectPackedOwners(ULinkerLoad& Linker, TSet<FName>* References, TSet<FName>* Forced)
{
	if (References)
		for (INT I = 0; I < Linker.ImportMap.Num(); ++I)
		{
			const FObjectImport& Import = Linker.ImportMap(I);
			if (Import.OuterIndex == ROOTPACKAGE_INDEX && Import.ClassName == NAME_Package)
				References->Add(Import.ObjectName);
		}

	UBOOL bHasPhysicalExports = FALSE;
	for (INT I = 0; I < Linker.ExportMap.Num(); ++I)
	{
		const FObjectExport& Export = Linker.ExportMap(I);
		if (Export.OuterIndex != ROOTPACKAGE_INDEX)
			continue;
		if (!Export.HasAnyFlags(EF_ForcedExport))
			bHasPhysicalExports = TRUE;
		else if (Linker.GetExportClassName(I) == NAME_Package)
		{
			if (Forced)
				Forced->Add(Export.ObjectName);
		}
	}
	return bHasPhysicalExports;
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
	if (Extension == TEXT("me1") || Extension == TEXT("u"))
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
	TArray<FPackedInput>& Inputs, TArray<TArray<INT> >& Cohorts,
	TMap<FName, FString>& AuthoredFiles, TMap<FName, FString>& PhysicalFiles, FPackedBaseUnion& Union)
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
		Input.bScriptArchive = Relative.GetExtension().ToLower() == TEXT("u");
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
	TArray<TSet<FName> > References;
	for (INT I = 0; I < Inputs.Num(); ++I)
		new(References) TSet<FName>;
	for (INT I = 0; I < Inputs.Num(); ++I)
	{
		FPackedInput& Input = Inputs(I);
		UObject::BeginLoad();
		ULinkerLoad* Linker = OpenPackedArchive(Input, LOAD_NoVerify | LOAD_Quiet);
		UObject::EndLoad();
		if (!Linker)
		{
			warnf(NAME_Error, TEXT("Cannot open packed package tables: %s"), *Input.Source);
			ValidInventory = FALSE;
			continue;
		}
		Input.Flags = Linker->Summary.PackageFlags;
		const UBOOL bContainsScript = (Input.Flags & PKG_ContainsScript) != 0;
		if (!Input.bScriptArchive && (!(Input.Flags & PKG_Cooked) || bContainsScript))
		{
			warnf(NAME_Error, TEXT("Unexpected input flags 0x%08x for %s"), Input.Flags, *Input.Source);
			ValidInventory = FALSE;
		}
		else if (Input.Language == NAME_None)
		{
			const UBOOL bHasPhysicalExports = CollectPackedOwners(*Linker, &References(I), NULL);
			ValidInventory &= Union.Index(*Linker, I, Inputs, Owners);
			if (!Input.bScriptArchive && (bHasPhysicalExports || (Input.Flags & PKG_ContainsMap)))
			{
				Input.Destination = DestinationRoot * (Input.Relative.GetBaseFilename(FALSE) +
					((Input.Flags & PKG_ContainsMap) ? TEXT(".me1") : TEXT(".upk")));
				AuthoredFiles.Set(Input.Name, Input.Destination);
				PhysicalFiles.Set(Input.Name, Input.Source);
			}
		}
		else
		{
			TSet<FName> OwnersInLocale;
			CollectPackedOwners(*Linker, NULL, &OwnersInLocale);
			for (TSet<FName>::TConstIterator Owner(OwnersInLocale); Owner; ++Owner)
				Input.LocalizedOwners.AddItem(*Owner);
		}
		UObject::ResetLoaders(Linker->LinkerRoot);
	}
	if (!ValidInventory)
		return FALSE;

	if (!Union.Plan(Inputs, DestinationRoot, AuthoredFiles, PhysicalFiles))
		return FALSE;
	TArray<INT> Seen;
	Seen.AddZeroed(Inputs.Num());
	for (INT I = 0; I < Inputs.Num(); ++I)
		for (TSet<FName>::TConstIterator It(References(I)); It; ++It)
			if (const INT* Owner = Owners.Find(*It))
				if (*Owner != I && Inputs(*Owner).Language == NAME_None && Seen(*Owner) != I + 1)
				{
					Seen(*Owner) = I + 1;
					Inputs(I).Dependencies.AddUniqueItem(*Owner);
				}
	FPackedDependencyOrder Order(Inputs, Cohorts);
	return Inputs.Num() != 0;
}

UBOOL HydratePackedPayload(const UE3::RetailEditor::FPackedDonorExport& Item, const FString& PackedRoot, FFeedbackContext& Warn)
{
	using namespace UE3::RetailEditor;
	UObject& Object = *Item.Source;
	UBOOL Complete = TRUE;
	if (UTexture2D* Texture = Cast<UTexture2D>(&Object))
	{
		const FObjectExport& Export = Item.Linker->ExportMap(Item.ExportIndex);
		const FString PackedBulkPackage = !Export.HasAnyFlags(EF_ForcedExport) ? Item.Linker->Filename : FString();
		Complete = HydrateRetailTexture2D(*Texture, PackedRoot, PackedBulkPackage);
	}
	else if (USoundNodeWave* Wave = Cast<USoundNodeWave>(&Object))
		Complete = HydrateRetailSoundWave(*Wave);
	else if (UTextureMovie* Movie = Cast<UTextureMovie>(&Object))
		Complete = HydrateRetailTextureMovie(*Movie);
	else if (UStaticMesh* Mesh = Cast<UStaticMesh>(&Object))
		Complete = HydrateRetailStaticMesh(*Mesh);
	else if (USkeletalMesh* Mesh = Cast<USkeletalMesh>(&Object))
		Complete = HydrateRetailSkeletalMesh(*Mesh);
	else if (UAnimSequence* Sequence = Cast<UAnimSequence>(&Object))
	{
		if (!Sequence->RawAnimData.Num() && Sequence->CompressedTrackOffsets.Num())
			Complete = Sequence->DecodeCompressedRawTracks(Sequence->RawAnimData);
	}
	if (!Complete)
		Warn.Logf(NAME_Error, TEXT("Cannot author packed payload %s"), *Object.GetPathName());
	return Complete;
}

UBOOL ResolvePackedCanonicalExport(ULinkerLoad& Physical, INT Index, UObject*& Resolved);

#include "PackedScriptExports.inl"

TBitArray<> PackedExportContext(const ULinkerLoad& Physical)
{
	// CreateExport can clear a failed row's context while resolving a dependency.
	TBitArray<> InContext(FALSE, Physical.ExportMap.Num());
	for (INT I = 0; I < Physical.ExportMap.Num(); ++I)
		InContext(I) = (Physical.ExportMap(I).ObjectFlags & Physical._ContextFlags) != 0;
	return InContext;
}

UBOOL LoadPackedArchiveExports(ULinkerLoad& Physical, const TBitArray<>& InContext)
{
	for (INT I = 0; I < Physical.ExportMap.Num(); ++I)
	{
		const FObjectExport& Export = Physical.ExportMap(I);
		if (!Export._Object && !InContext(I))
			continue;
		UObject* Object = Physical.CreatePackedExport(I);
		if (!Object)
		{
			warnf(NAME_Error, TEXT("Cannot load packed export %d (%s) from %s"), I + 1,
				*Export.ObjectName.ToString(), *Physical.Filename);
			return FALSE;
		}
		// Canonical aliases return a live object without claiming a physical export slot.
		Physical.Preload(Object);
	}
	Physical.LinkerRoot->MarkAsFullyLoaded();
	return TRUE;
}

UBOOL LoadPackedCohort(const TArray<FPackedInput>& Inputs, const TArray<INT>& Cohort,
	TArray<UPackage*>& Donors, TArray<UE3::RetailEditor::FPackedDonorExport>& Items, FPackedBaseUnion& Union)
{
	using namespace UE3::RetailEditor;
	TGuardValue<UBOOL> NoShaders(GForceMinimalShaderCompilation, TRUE);
	TGuardValue<UBOOL> DonorEditor(GIsEditor, FALSE);
	TGuardValue<UBOOL> DonorCommandlet(GIsUCC, FALSE);
	TArray<ULinkerLoad*> Linkers;
	TArray<TBitArray<> > ExportContexts;
	FPackedScriptExportScope ScriptExports;
	UBOOL Complete = TRUE;
	UObject::BeginLoad();
	for (INT I = 0; I < Cohort.Num() && Complete; ++I)
	{
		const FPackedInput& Input = Inputs(Cohort(I));
		if (!Input.bScriptArchive && !Input.Destination.Len() && !Input.ForcedOwners.Num())
		{
			Linkers.AddItem(NULL);
			Donors.AddItem(NULL);
			new(ExportContexts) TBitArray<>;
			continue;
		}
		ULinkerLoad* Linker = OpenPackedArchive(Input, LOAD_Quiet | LOAD_NoVerify | LOAD_NoSeekFreeLinkerDetatch);
		if (!Linker || !Linker->LinkerRoot || (!Input.bScriptArchive && !(Linker->Summary.PackageFlags & PKG_Cooked)))
		{
			warnf(NAME_Error, TEXT("Cannot load packed source %s"), *Input.Source);
			Complete = FALSE;
			break;
		}
		Linkers.AddItem(Linker);
		Donors.AddItem(Linker->LinkerRoot);
		if (Input.bScriptArchive)
			new(ExportContexts) TBitArray<>;
		else
			ExportContexts.AddItem(PackedExportContext(*Linker));
		Union.Loading.Set(Linker, &Input);
		Union.Donors.Set(Cohort(I), Linker);
		for (TSet<FName>::TConstIterator It(Input.ForcedOwners); It; ++It)
			Union.Root(*It);
		if (Input.bScriptArchive)
		{
			UPackage* Authored = Cast<UPackage>(UObject::StaticFindObjectFast(UPackage::StaticClass(), NULL, Input.Name, TRUE));
			if (!ScriptExports.Bind(*Linker, Authored, Input.ForcedOwners))
			{
				Complete = FALSE;
				break;
			}
		}
	}
	// Native imports may require objects already in memory. Bind their actual
	// physical slot before any seek-free payload in this component is preloaded.
	for (INT I = 0; I < Linkers.Num() && Complete; ++I)
		if (ULinkerLoad* Linker = Linkers(I))
			for (TMap<INT, INT>::TConstIterator It(Inputs(Cohort(I)).UnionImports); It; ++It)
			{
				FObjectImport& Import = Linker->ImportMap(It.Key());
				Import.XObject = Union.Object(It.Value());
				if (!Import.XObject)
				{
					warnf(NAME_Error, TEXT("Cannot bind imported asset %s in %s"), *Import.ObjectName.ToString(), *Linker->Filename);
					Complete = FALSE;
					break;
				}
			}
	// A cooked import in this component can look up Script.Asset by live name.
	for (INT I = 0; I < Linkers.Num() && Complete; ++I)
		if (ULinkerLoad* Linker = Linkers(I))
		{
			const FPackedInput& Input = Inputs(Cohort(I));
			if (Input.bScriptArchive)
			{
				UPackage* Authored = Cast<UPackage>(UObject::StaticFindObjectFast(UPackage::StaticClass(), NULL, Input.Name, TRUE));
				Complete = LoadPackedScriptAssets(*Linker, Authored, Input.ForcedOwners, Items);
			}
		}
	for (INT I = 0; I < Linkers.Num() && Complete; ++I)
	{
		ULinkerLoad* Linker = Linkers(I);
		if (!Linker || Inputs(Cohort(I)).bScriptArchive)
			continue;
		if (!LoadPackedArchiveExports(*Linker, ExportContexts(I)))
		{
			Complete = FALSE;
			break;
		}
		for (INT E = 0; E < Linker->ExportMap.Num(); ++E)
		{
			if (!Linker->ExportMap(E)._Object)
				continue;
			FPackedDonorExport Item;
			if (!FPackedDonorExport::Capture(*Linker, E, Item))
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
	if (GPackedBaseUnion)
		if (const FPackedInput* Input = GPackedBaseUnion->Loading.FindRef(&Physical))
			if (Input->UnionExports.Find(Index))
				return ResolvePackedUnionExport(Physical, Index, Resolved);
	if (!GPackedCanonicalFiles || !Physical.ExportMap(Index).HasAnyFlags(EF_ForcedExport))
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
	if (File && Physical.Filename == *File)
		return FALSE; // This archive physically owns the editable objects.

	UPackage* Package = Cast<UPackage>(UObject::StaticFindObjectFast(UPackage::StaticClass(), NULL, Owner.ObjectName, TRUE));
	if (!File && (!Package || !(Package->PackageFlags & PKG_ContainsScript) || (Package->PackageFlags & PKG_Cooked)))
		return FALSE;
	if (!Package)
		Package = UObject::CreatePackage(NULL, *Owner.ObjectName.ToString());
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
		warnf(NAME_Error, TEXT("No canonical export %s in %s (referenced by %s)"), *Path, File ? **File : TEXT("rebuilt script package"), *Physical.Filename);
		Resolved = NULL;
	}
	return TRUE;
}

UBOOL PublishPackedPackage(UPackage* Package, const FPackedInput& Input, UBOOL& WorldReferencesReady)
{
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
	return TRUE;
}

UBOOL AuthorPackedCohort(const TArray<FPackedInput>& Inputs, const TArray<INT>& Cohort, const FString& PackedRoot,
	const FString& ContentRoot, const TMap<FName, FString>& PhysicalFiles,
	UBOOL& WorldReferencesReady, FPackedBaseUnion& Union, FPackedScriptAssets& ScriptAssets)
{
	using namespace UE3::RetailEditor;
	TArray<UPackage*> Donors;
	TArray<FPackedDonorExport> Items;
	{
		TGuardValue<FPackedBaseUnion*> Active(GPackedBaseUnion, &Union);
		TGuardValue<const TMap<FName, FString>*> Canonical(GPackedCanonicalFiles, &PhysicalFiles);
		TGuardValue<ULinkerLoad::FPackedForcedExportResolver> Resolve(
			ULinkerLoad::PackedForcedExportResolver, &ResolvePackedCanonicalExport);
		const INT Errors = GWarn->Errors.Num();
		if (!LoadPackedCohort(Inputs, Cohort, Donors, Items, Union) || Errors != GWarn->Errors.Num())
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
				Union.Retain(*Item.Linker, Item.ExportIndex, Object);
				// A disjoint asset can have no external reference until a later carrier.
				if (!Object->IsA(UPackage::StaticClass()) && Object->GetOuter()->IsA(UPackage::StaticClass()))
					Object->SetFlags(RF_Public | RF_Standalone);
			}
			if (UPackage* Group = Cast<UPackage>(Object))
				Group->PackageFlags &= EditableFlags;
			else if (!HydratePackedPayload(Item, PackedRoot, *GWarn))
				return FALSE;
			if (Item.LogicalOwner == Item.Linker->LinkerRoot)
				Union.RetainStandalone(Object);
		}
	}

	if (!ScriptAssets.Publish(Items, ContentRoot))
		return FALSE;

	// Native save tags the same UObject identities. Drop cooked loader state for
	// the entire dependency cohort before any member is saved.
	Union.Loading.Empty();
	Union.Donors.Empty();
	for (INT I = 0; I < Donors.Num(); ++I)
	{
		UPackage* Package = Donors(I);
		if (!Package)
			continue;
		ULinkerLoad* Linker = ULinkerLoad::FindExistingLinkerForPackage(Package);
		if (Linker)
			Package->LookupAllOutstandingCrossLevelExports(Linker);
		UObject::ResetLoaders(Package);
		Package->PackageFlags &= EditableFlags;
	}

	const auto SaveStandalone = [&](INT InputIndex, UPackage* Package)
	{
		return PublishPackedPackage(Package, Inputs(InputIndex), WorldReferencesReady);
	};
	for (INT I = 0; I < Cohort.Num(); ++I)
	{
		UPackage* Package = Donors(I);
		const FPackedInput& Input = Inputs(Cohort(I));
		for (TSet<FName>::TConstIterator It(Input.ForcedOwners); It; ++It)
		{
			if (!Union.Finish(*It, SaveStandalone))
				return FALSE;
		}
		if (Input.Destination.Len() && !Union.IsDeferredStandalone(Input.Name) &&
			!PublishPackedPackage(Package, Input, WorldReferencesReady))
			return FALSE;
	}
	return TRUE;
}

FName LocaleOwnerName(FName Name, FName Language)
{
	const FString Suffix = FString(TEXT("_")) + Language.ToString();
	const FString Stem = Name.ToString();
	return Stem.EndsWith(*Suffix) ? Name : FName(*(Stem + Suffix));
}

void LocaleOwners(const FPackedInput& Input, TSet<FName>& Names)
{
	Names.Add(Input.Name);
	for (INT I = 0; I < Input.LocalizedOwners.Num(); ++I)
		Names.Add(LocaleOwnerName(Input.LocalizedOwners(I), Input.Language));
}

struct FPackedLocaleAssetKey
{
	UObject* Outer;
	FName Name, ClassPackage, Class;

	friend UBOOL operator==(const FPackedLocaleAssetKey& A, const FPackedLocaleAssetKey& B)
	{
		return A.Outer == B.Outer && A.Name == B.Name &&
			A.ClassPackage == B.ClassPackage && A.Class == B.Class;
	}

	friend DWORD GetTypeHash(const FPackedLocaleAssetKey& Key)
	{
		return PointerHash(Key.Outer) ^ GetTypeHash(Key.Name) ^
			(GetTypeHash(Key.ClassPackage) * 16777619u) ^ (GetTypeHash(Key.Class) * 31u);
	}
};

struct FPackedLocaleOwner
{
	UPackage* Package = NULL;
	UObjectReferencer* Pins = NULL;
	FFilename File;
	DWORD Flags = 0;
	TMap<FPackedLocaleAssetKey, FName> Sources;
};

struct FPackedLocaleState
{
	TMap<FName, INT> Remaining;
	TMap<FName, FPackedLocaleOwner> Open;

	explicit FPackedLocaleState(const TArray<FPackedInput>& Inputs)
	{
		for (INT I = 0; I < Inputs.Num(); ++I)
			if (Inputs(I).Language != NAME_None)
			{
				TSet<FName> Owners;
				LocaleOwners(Inputs(I), Owners);
				for (TSet<FName>::TConstIterator It(Owners); It; ++It)
					++Remaining.FindOrAdd(*It);
			}
	}
	~FPackedLocaleState()
	{
		for (TMap<FName, FPackedLocaleOwner>::TIterator It(Open); It; ++It)
			It.Value().Pins->RemoveFromRoot();
	}

	UBOOL BeginOwner(FName Name, FName Language, const FString& Content, const TMap<FName, FString>& BaseFiles)
	{
		if (Open.Find(Name))
			return TRUE;
		const FString Local = Name.ToString();
		const FString Base = Local.LeftChop(Language.ToString().Len() + 1);
		const FString* BaseFile = BaseFiles.Find(FName(*Base));
		UPackage* Package = UObject::CreatePackage(NULL, *Local);
		if (!Package)
			return FALSE;
		FPackedLocaleOwner& Owner = Open.FindOrAdd(Name);
		Owner.Package = Package;
		Owner.File = (BaseFile ? FFilename(*BaseFile).GetPath() : Content) * (Local + TEXT(".upk"));
		Owner.Pins = ConstructObject<UObjectReferencer>(UObjectReferencer::StaticClass(),
			UObject::GetTransientPackage(), NAME_None, RF_Transient);
		Owner.Pins->AddToRoot();
		Owner.Pins->ReferencedObjects.AddItem(Package);
		Package->MarkAsFullyLoaded();
		// Physical packages use independent net-index spaces. Native source save
		// rebuilds a single index space after the final contribution.
		Owner.Flags = Package->PackageFlags;
		Package->ClearAllNetObjectsInside(Package);
		Package->PackageFlags |= PKG_ServerSideOnly;
		return TRUE;
	}

	UBOOL FinishOwner(FName Name)
	{
		if (--*Remaining.Find(Name))
			return TRUE;
		FPackedLocaleOwner& Owner = *Open.Find(Name);
		Owner.Package->PackageFlags = Owner.Flags | PKG_SparseLocalizedSource;
		if (!GFileManager->MakeDirectory(*Owner.File.GetPath(), TRUE) ||
			!UObject::SavePackage(Owner.Package, NULL, RF_Public | RF_Standalone, *Owner.File, GWarn))
			return FALSE;
		warnf(TEXT("Saved editable locale %s"), *Owner.File);
		Owner.Pins->RemoveFromRoot();
		Open.Remove(Name);
		return TRUE;
	}
};

struct FPackedLocaleLoad
{
	const FPackedInput& Input;
	FPackedLocaleState& State;
	ULinkerLoad* Physical;
	UPackage* Carrier;
	UPackage* Context = NULL;
	INT ContextualAssets = 0;
};
FPackedLocaleLoad* GPackedLocale = NULL;

UBOOL ResolveLocalePackage(ULinkerLoad& Physical, INT Index, UObject*& Resolved)
{
	FPackedLocaleLoad& Load = *GPackedLocale;
	if (&Physical != Load.Physical || !Physical.ExportMap(Index).HasAnyFlags(EF_ForcedExport) ||
		Physical.GetExportClassName(Index) != NAME_Package)
		return FALSE;
	const FObjectExport& Export = Physical.ExportMap(Index);
	if (!Export.OuterIndex)
	{
		const FName Name = LocaleOwnerName(Export.ObjectName, Load.Input.Language);
		if (const FPackedLocaleOwner* Owner = Load.State.Open.Find(Name))
		{
			Resolved = Owner->Package;
			return TRUE;
		}
	}
	else if (Export.OuterIndex > 0)
	{
		UObject* Parent = Physical.CreatePackedExport(Export.OuterIndex - 1);
		Resolved = Parent ? UObject::CreatePackage(Parent, *Export.ObjectName.ToString()) : NULL;
		return TRUE;
	}
	return FALSE;
}

UBOOL PlaceLocaleExport(ULinkerLoad& Physical, INT Index, UObject*& Parent)
{
	FPackedLocaleLoad& Load = *GPackedLocale;
	if (&Physical != Load.Physical || !Parent)
		return FALSE;
	if (Parent == Physical.LinkerRoot)
		Parent = Load.Carrier;
	if (Physical.GetExportClassName(Index) == NAME_Package)
		return FALSE;
	if (Parent->IsA(UPackage::StaticClass()))
	{
		UPackage* Root = Parent->GetOutermost();
		FPackedLocaleOwner* Owner = Load.State.Open.Find(Root->GetFName());
		if (!Owner)
		{
			warnf(NAME_Error, TEXT("Localized physical export has an unowned parent: %s in %s"),
				*Parent->GetPathName(), *Physical.Filename);
			Parent = NULL;
			return TRUE;
		}
		const FString Group = Parent == Root ? FString() : Parent->GetPathName(Root);
		const FPackedLocaleAssetKey Key{ Parent, Physical.ExportMap(Index).ObjectName,
			Physical.GetExportClassPackage(Index), Physical.GetExportClassName(Index) };
		const FName* Prior = Owner->Sources.Find(Key);
		if (Prior && *Prior != Load.Input.Name)
		{
			// A second physical source is not evidence that its payload is identical.
			// Keep its actual object in this carrier; native references and descendants
			// follow the redirected outer without cloning or recopying either product.
			if (!Load.Context)
			{
				const FName Unique = UObject::MakeUniqueObjectName(Load.Carrier, UPackage::StaticClass(),
					FName(TEXT("PhysicalExports")));
				Load.Context = UObject::CreatePackage(Load.Carrier, *Unique.ToString());
			}
			const FString ContextGroup = Root->GetName() + (Group.Len() ? FString(TEXT(".")) + Group : FString());
			Parent = UObject::CreatePackage(Load.Context, *ContextGroup);
			++Load.ContextualAssets;
		}
		else if (!Prior)
			Owner->Sources.Set(Key, Load.Input.Name);
	}
	return TRUE;
}

UBOOL AuthorPackedScope(const TArray<FPackedInput>& Inputs, INT Index, const FString& PackedRoot,
	const FString& OutputRoot, const TMap<FName, FString>& AuthoredFiles, FPackedLocaleState& State)
{
	using namespace UE3::RetailEditor;
	const FPackedInput& Input = Inputs(Index);
	TSet<FName> Names;
	LocaleOwners(Input, Names);
	TGuardValue<UBOOL> NoShaders(GForceMinimalShaderCompilation, TRUE);
	for (TSet<FName>::TConstIterator It(Names); It; ++It)
		if (!State.BeginOwner(*It, Input.Language, OutputRoot, AuthoredFiles))
			return FALSE;

	TArray<FPackedDonorExport> Items;
	const FName Alias = UObject::MakeUniqueObjectName(NULL, UPackage::StaticClass(), FName(TEXT("PackedLocaleSource")));
	UPackage* Reader = UObject::CreatePackage(NULL, *Alias.ToString());
	FPackedLocaleLoad Load{ Input, State, NULL, State.Open.Find(Input.Name)->Package };
	UBOOL Complete = TRUE;
	{
		TGuardValue<UBOOL> DonorEditor(GIsEditor, FALSE);
		TGuardValue<UBOOL> DonorCommandlet(GIsUCC, FALSE);
		TGuardValue<FPackedLocaleLoad*> Context(GPackedLocale, &Load);
		TGuardValue<ULinkerLoad::FPackedForcedExportResolver> Resolve(
			ULinkerLoad::PackedForcedExportResolver, &ResolveLocalePackage);
		TGuardValue<ULinkerLoad::FPackedExportOverlay> Overlay(ULinkerLoad::PackedExportOverlay, &PlaceLocaleExport);
		UObject::BeginLoad();
		Load.Physical = ULinkerLoad::CreateLinker(Reader, *Input.Source, LOAD_Quiet | LOAD_NoSeekFreeLinkerDetatch);
		if (!Load.Physical)
			Complete = FALSE;
		else
		{
			ULinkerLoad& Physical = *Load.Physical;
			Complete = LoadPackedArchiveExports(Physical, PackedExportContext(Physical));
			for (INT I = 0; Complete && I < Physical.ExportMap.Num(); ++I)
			{
				if (Physical.GetExportClassName(I) == NAME_Package)
					continue;
				UObject* Object = Physical.ExportMap(I)._Object;
				if (!Object)
					continue; // Excluded by this archive's native load context or borrowed.
				FPackedDonorExport& Item = *new(Items) FPackedDonorExport;
				Item.Source = Object;
				Item.Linker = &Physical;
				Item.ExportIndex = I;
			}
		}
		UObject::EndLoad();
	}
	for (INT I = 0; I < Items.Num() && Complete; ++I)
	{
		const FPackedDonorExport& Item = Items(I);
		UObject* Object = Item.Source;
		FPackedLocaleOwner* Owner = State.Open.Find(Object->GetOutermost()->GetFName());
		if (!Owner || !HydratePackedPayload(Item, PackedRoot, *GWarn))
			Complete = FALSE;
		else
		{
			// The cooked ObjectReferencer may be the only route to an otherwise
			// private resource. Editable owners must survive and save independently.
			if (Object->GetOuter()->IsA(UPackage::StaticClass()))
				Object->SetFlags(RF_Public | RF_Standalone);
			Owner->Pins->ReferencedObjects.AddItem(Object);
		}
	}
	UObject::ResetLoaders(Reader);
	if (Load.ContextualAssets)
		warnf(TEXT("Retained %i overlapping localized assets under %s"), Load.ContextualAssets, *Load.Context->GetPathName());
	for (TSet<FName>::TConstIterator It(Names); It && Complete; ++It)
		Complete = State.FinishOwner(*It);
	return Complete;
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
	TMap<FName, FString> AuthoredFiles, PhysicalFiles;
	FPackedBaseUnion Union;
	FPackedScriptAssets ScriptAssets;
	if (!PlanPackedInputs(Source, Destination, Inputs, Cohorts, AuthoredFiles, PhysicalFiles, Union))
		return FALSE;
	for (INT I = 0; I < Inputs.Num(); ++I)
		if (!Inputs(I).bScriptArchive && Inputs(I).Language == NAME_None &&
			!GPackageFileCache->CachePackage(*Inputs(I).Source, TRUE, FALSE))
			return FALSE;
	const UBOOL EngineWasRooted = GEngine->HasAnyFlags(RF_RootSet);
	if (!EngineWasRooted)
		GEngine->AddToRoot();
	UBOOL Complete = TRUE;
	UBOOL WorldReferencesReady = FALSE;
	for (INT I = 0; I < Cohorts.Num() && Complete; ++I)
	{
		warnf(TEXT("Authoring packed cohort %i/%i (%i packages), starting with %s"),
			I + 1, Cohorts.Num(), Cohorts(I).Num(), *Inputs(Cohorts(I)(0)).Relative);
		Complete = AuthorPackedCohort(Inputs, Cohorts(I), Source, Destination, PhysicalFiles,
			WorldReferencesReady, Union, ScriptAssets);
		if (Complete && (Cohorts(I).Num() > 1 || (I & 7) == 7))
			UObject::CollectGarbage(RF_Native);
	}
	FPackedLocaleState Locales(Inputs);
	const TArray<FString>& Languages = appGetRetailCookedLanguageExtensions();
	for (INT L = 0; L < Languages.Num() && Complete; ++L)
	{
		INT Processed = 0;
		const FName Language(*Languages(L));
		for (INT I = 0; I < Inputs.Num() && Complete; ++I)
		{
			if (Inputs(I).Language != Language)
				continue;
			if ((Processed & 7) == 0)
				UObject::CollectGarbage(RF_Native);
			++Processed;
			Complete = AuthorPackedScope(Inputs, I, Source, Destination, AuthoredFiles, Locales);
		}
	}
	if (!EngineWasRooted)
		GEngine->RemoveFromRoot();
	return Complete;
}

}

INT UBatchImportCommandlet::Main(const FString& Params)
{
	const TCHAR* Cursor = *Params;
	FString Source, Destination;
	const FString PackedPrefix(TEXT("-PackedRoot=")), ContentPrefix(TEXT("-ContentRoot="));
	if (!ParseToken(Cursor, Source, FALSE) || !Source.StartsWith(PackedPrefix) ||
		!ParseToken(Cursor, Destination, FALSE) || !Destination.StartsWith(ContentPrefix))
	{
		warnf(NAME_Error, TEXT("BatchImport -PackedRoot=<CookedPC> -ContentRoot=<authored Content>"));
		return 1;
	}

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
	return AuthorPackedInventory(Source.Mid(PackedPrefix.Len()).TrimQuotes(),
		Destination.Mid(ContentPrefix.Len()).TrimQuotes()) ? 0 : 1;
}
