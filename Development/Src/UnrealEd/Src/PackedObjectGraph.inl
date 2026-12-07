// Direct, in-memory replay of native package exports into editable UObject graphs.
#include "CrossLevelReferences.h"

namespace UE3::RetailEditor
{
struct FPackedDonorExport
{
	ULinkerLoad* Linker = NULL;
	INT ExportIndex = INDEX_NONE;
	UObject* Source = NULL;
	UPackage* LogicalOwner = NULL;
	FName LogicalName = NAME_None;
	FName Language = NAME_None;
	UBOOL bForced = FALSE;

	// The outer BeginLoad must still be open: EndLoad dissociates forced exports.
	static UBOOL Capture(ULinkerLoad& Physical, INT Index, FPackedDonorExport& Out,
		FName Language = NAME_None)
	{
		if (!Physical.ExportMap.IsValidIndex(Index) || !(Physical.Summary.PackageFlags & PKG_Cooked))
			return FALSE;
		const FObjectExport& Export = Physical.ExportMap(Index);
		UObject* Source = Export._Object;
		if (!Source || Source->GetFName() != Export.ObjectName ||
			Source->GetClass()->GetFName() != Physical.GetExportClassName(Index) ||
			Source->GetClass()->GetOutermost()->GetFName() != Physical.GetExportClassPackage(Index))
			return FALSE;
		if ((!Export.HasAnyFlags(EF_ForcedExport) || !Source->IsA(UPackage::StaticClass())) &&
			(Source->GetLinker() != &Physical || Source->GetLinkerIndex() != Index))
			return FALSE;
		Out.Linker = &Physical;
		Out.ExportIndex = Index;
		Out.Source = Source;
		Out.LogicalOwner = Source->GetOutermost();
		Out.LogicalName = Out.LogicalOwner->GetFName();
		Out.Language = Language;
		Out.bForced = FALSE;
		INT OwnerIndex = Index + 1;
		for (INT Depth = 0; OwnerIndex > ROOTPACKAGE_INDEX && Depth < Physical.ExportMap.Num(); ++Depth)
		{
			if (!Physical.ExportMap.IsValidIndex(OwnerIndex - 1))
				return FALSE;
			const FObjectExport& Owner = Physical.ExportMap(OwnerIndex - 1);
			Out.bForced |= Owner.HasAnyFlags(EF_ForcedExport);
			OwnerIndex = Owner.OuterIndex;
		}
		return OwnerIndex <= ROOTPACKAGE_INDEX;
	}
};

using FPackedPayloadMaterializer = UBOOL (*)(const FPackedDonorExport&, UObject&, const FString&, FFeedbackContext&);

// Each physical cooked product is replayed independently. A logical package
// name has only one meaning inside an editor/cooker package-cache scope.
struct FPackedProductScope
{
	ULinkerLoad* Physical;
	FName Language;
	const TMap<FName, FString>& BaseFiles;
};

struct FPackedGraphPackage
{
	UPackage* Donor;
	UPackage* Editable;
	ULinkerLoad* PhysicalProduct;
	FName Language;
};

class FPackedObjectGraph
{
public:
	TArray<FPackedGraphPackage> Packages;
	TMap<UObject*, UObject*> Objects;

	FPackedObjectGraph() = default;
	FPackedObjectGraph(const FPackedObjectGraph&) = delete;
	FPackedObjectGraph& operator=(const FPackedObjectGraph&) = delete;

	~FPackedObjectGraph()
	{
		if (KeepAlive)
			KeepAlive->RemoveFromRoot();
	}

	UBOOL Build(const TArray<UPackage*>& CanonicalDonorRoots, const TArray<FPackedDonorExport>& Selected,
		const TMap<UObject*, UObject*>& AuthoredDependencies, const FString& PackedRoot,
		FPackedPayloadMaterializer Materialize, FFeedbackContext& Warn, const FPackedProductScope* Scope = NULL,
		const TSet<UPackage*>* Published = NULL)
	{
		if (KeepAlive || !CanonicalDonorRoots.Num() || !Selected.Num() || !Materialize)
		{
			Warn.Logf(NAME_Error, TEXT("Packed graph requires donor roots, selected exports and a native payload owner"));
			return FALSE;
		}
		TGuardValue<UBOOL> NoTextLookup(GIsImportingT3D, FALSE);
		// Material-instance constructors run before their serialized Parent is installed.
		// Don't let a render fallback reopen the cooked default-material package onto an editable root.
		TGuardValue<UBOOL> NoRenderFallback(GForceMinimalShaderCompilation, TRUE);
		bScoped = Scope != NULL;
		PublishedRoots = Published;
		KeepAlive = ConstructObject<UObjectReferencer>(UObjectReferencer::StaticClass(),
			UObject::GetTransientPackage(), NAME_None, RF_Transient);
		KeepAlive->AddToRoot();

		for (INT I = 0; I < CanonicalDonorRoots.Num(); ++I)
			if (!AddDonorRoot(CanonicalDonorRoots(I), Warn))
				return FALSE;
		if (Scope && (!Scope->Physical || !DonorRoots.Contains(Scope->Physical->LinkerRoot) ||
			(Scope->Language != NAME_None && !FFilename(Scope->Physical->Filename).GetBaseFilename().EndsWith(
				FString(TEXT("_")) + Scope->Language.ToString()))))
		{
			Warn.Logf(NAME_Error, TEXT("Packed product scope does not match the physical archive and language"));
			return FALSE;
		}

		TArray<UPackage*> OutputRoots;
		if (!Scope)
			OutputRoots = CanonicalDonorRoots;
		for (INT I = 0; I < Selected.Num(); ++I)
		{
			const FPackedDonorExport& Entry = Selected(I);
			UObject* Source = Entry.Source;
			if (!Source || !Entry.Linker || !Entry.Linker->ExportMap.IsValidIndex(Entry.ExportIndex) ||
				!(Entry.Linker->Summary.PackageFlags & PKG_Cooked) || !Entry.LogicalOwner ||
				Source->GetOutermost() != Entry.LogicalOwner || Entry.LogicalOwner->GetFName() != Entry.LogicalName ||
				(Scope && (Entry.Linker != Scope->Physical || Entry.Language != Scope->Language)) ||
				Source->HasAnyFlags(RF_NeedLoad | RF_NeedPostLoad | RF_ClassDefaultObject | RF_Native | RF_Transient) ||
				Source->IsA(UField::StaticClass()) || Entries.Find(Source))
			{
				Warn.Logf(NAME_Error, TEXT("Invalid or conflicting physical packed export (%d): %s"),
					Entry.ExportIndex, Source ? *Source->GetFullName() : TEXT("None"));
				return FALSE;
			}
			if (Entry.LogicalOwner != Entry.Linker->LinkerRoot && (!Scope || !Entry.bForced))
			{
				Warn.Logf(NAME_Error, TEXT("Foreign logical owner %s requires a matching native forced-export scope"),
					*Entry.LogicalName.ToString());
				return FALSE;
			}
			if (!DonorRoots.Contains(Entry.LogicalOwner))
			{
				if (!Scope || !AddDonorRoot(Entry.LogicalOwner, Warn))
					return FALSE;
			}
			if (Scope)
				OutputRoots.AddUniqueItem(Entry.LogicalOwner);
			// Retain the physical linker even after native EndLoad unlinks a forced export.
			DonorLinkers.Add(Entry.Linker);
			KeepAlive->ReferencedObjects.AddItem(Source);
			Entries.Set(Source, &Entry);
		}
		for (TSet<ULinkerLoad*>::TConstIterator It(DonorLinkers); It; ++It)
			KeepAlive->ReferencedObjects.AddItem(*It);
		for (TMap<UObject*, UObject*>::TConstIterator It(AuthoredDependencies); It; ++It)
		{
			if (!It.Key() || !It.Value() || Entries.Find(It.Key()) || DonorRoots.Contains(Cast<UPackage>(It.Key())) ||
				It.Key()->GetClass() != It.Value()->GetClass() || !IsAuthored(It.Value(), TRUE) ||
				It.Key()->GetPathName(It.Key()->GetOutermost()) != It.Value()->GetPathName(It.Value()->GetOutermost()))
			{
				Warn.Logf(NAME_Error, TEXT("Mismatched authored dependency for packed graph: %s"),
					It.Key() ? *It.Key()->GetFullName() : TEXT("None"));
				return FALSE;
			}
			Bind(It.Key(), It.Value());
		}

		TArray<FName> Names;
		for (INT I = 0; I < OutputRoots.Num(); ++I)
		{
			UPackage* Source = OutputRoots(I);
			FName Name = Source->GetFName();
			if (Scope && Source != Scope->Physical->LinkerRoot && Scope->Language != NAME_None)
			{
				const FString PhysicalName = Name.ToString();
				const FString Suffix = FString(TEXT("_")) + Scope->Language.ToString();
				if (PhysicalName.EndsWith(*Suffix))
				{
					const FName Base(*PhysicalName.LeftChop(Suffix.Len()));
					if (Scope->BaseFiles.Find(Base))
						Name = Base;
				}
			}
			Names.AddItem(Name);
			const FName Alias = UObject::MakeUniqueObjectName(NULL, UPackage::StaticClass(), FName(TEXT("_PackedDonor")));
			if (!Source->Rename(*Alias.ToString(), NULL, REN_ForceNoResetLoaders | REN_DoNotDirty))
				return FALSE;
		}
		for (INT I = 0; I < OutputRoots.Num(); ++I)
		{
			UPackage* Source = OutputRoots(I);
			const FString Name = Names(I).ToString();
			if (UObject::StaticFindObjectFast(UObject::StaticClass(), NULL, Names(I)))
			{
				Warn.Logf(NAME_Error, TEXT("Authored package name is already occupied: %s"), *Name);
				return FALSE;
			}
			UPackage* Dest = UObject::CreatePackage(NULL, *Name);
			if (!Dest || Dest->GetFName() != Names(I))
				return FALSE;
			if (Scope && Source != Scope->Physical->LinkerRoot)
			{
				const FString* BasePath = Scope->BaseFiles.Find(Names(I));
				if (!BasePath || UObject::LoadPackage(Dest, **BasePath, LOAD_Quiet) != Dest ||
					(Dest->PackageFlags & (PKG_Cooked | PKG_ContainsScript)))
				{
					Warn.Logf(NAME_Error, TEXT("No complete editable base owner for packed scope %s: %s"),
						*Scope->Physical->Filename, *Name);
					return FALSE;
				}
				OverlayRoots.Add(Dest);
			}
			else
			{
				const DWORD Retained = PKG_AllowDownload | PKG_ClientOptional | PKG_ServerSideOnly |
					PKG_ContainsMap | PKG_ContainsFaceFXData | PKG_OnlyAffectSameLevelStaticLighting;
				Dest->PackageFlags = Source->PackageFlags & Retained;
			}
			Dest->MakeNewGuid();
			Packages.AddItem(FPackedGraphPackage{ Source, Dest, Scope ? Scope->Physical : NULL,
				Scope ? Scope->Language : FName(NAME_None) });
			Bind(Source, Dest);
		}

		for (INT I = 0; I < Selected.Num(); ++I)
			if (!Allocate(Selected(I).Source, Warn))
				return FALSE;
		for (INT I = 0; I < Selected.Num(); ++I)
			if (!Replay(Selected(I).Source, Warn))
				return FALSE;

		// Asset owners can now read the actual physical source and write decoded
		// native bulk into objects whose materials, parents and peers already bind.
		for (INT I = 0; I < Selected.Num(); ++I)
		{
			const FPackedDonorExport& Entry = Selected(I);
			UObject* Dest = Objects.FindRef(Entry.Source);
			if ((!Entry.Source->IsA(UPackage::StaticClass()) && !Materialize(Entry, *Dest, PackedRoot, Warn)) ||
				!Audit(*Dest, Warn))
				return FALSE;
		}
		if (!BindCrossLevelTables(Warn))
			return FALSE;
		// The package cache still maps these names to their cooked donors.
		// The reconstructed roots are new, complete graphs, not partial disk loads.
		for (INT I = 0; I < Packages.Num(); ++I)
			if (!OverlayRoots.Contains(Packages(I).Editable))
				Packages(I).Editable->MarkAsFullyLoaded();
		Entries.Empty(); // Input records are owned by the caller and need not outlive Build.
		return TRUE;
	}

private:
	UObjectReferencer* KeepAlive = NULL;
	UBOOL bScoped = FALSE;
	const TSet<UPackage*>* PublishedRoots = NULL;
	TSet<UPackage*> DonorRoots;
	TSet<ULinkerLoad*> DonorLinkers;
	TMap<UObject*, const FPackedDonorExport*> Entries;
	TMap<UObject*, FDuplicatedObjectInfo*> NativeBindings;
	TIndirectArray<FDuplicatedObjectInfo> BindingStorage;
	TSet<UObject*> EditableObjects;
	TSet<UPackage*> OverlayRoots;
	TSet<UObject*> Copying;
	TSet<UObject*> Copied;
	TArray<BYTE> Scratch;

	UBOOL AddDonorRoot(UPackage* Root, FFeedbackContext& Warn)
	{
		if (!Root || Root->GetOuter() || DonorRoots.Contains(Root) || (Root->PackageFlags & PKG_ContainsScript))
		{
			Warn.Logf(NAME_Error, TEXT("Invalid canonical packed donor root"));
			return FALSE;
		}
		DonorRoots.Add(Root);
		KeepAlive->ReferencedObjects.AddItem(Root);
		return TRUE;
	}

	UBOOL IsAuthored(UObject* Object, UBOOL bExplicitDependency = FALSE) const
	{
		UPackage* Root = Object->GetOutermost();
		ULinkerLoad* Linker = Object->GetLinker();
		if (!Linker && Object == Root)
			Linker = ULinkerLoad::FindExistingLinkerForPackage(Root);
		if (DonorRoots.Contains(Root) || DonorLinkers.Contains(Linker) ||
			(Root->PackageFlags & PKG_Cooked) || (Linker && (Linker->Summary.PackageFlags & PKG_Cooked)))
			return FALSE;
		return EditableObjects.Contains(Object) || OverlayRoots.Contains(Root) ||
			// SavePackage can detach a linker while the newly published objects stay alive.
			(PublishedRoots && PublishedRoots->Contains(Root)) ||
			((Root->PackageFlags & PKG_ContainsScript) != 0) ||
			Object->HasAnyFlags(RF_Native) ||
			// A loaded loose linker alone cannot distinguish a base package from
			// a previous locale. The scoped caller must bind the exact dependency.
			((!bScoped || bExplicitDependency) && Linker && Linker->LinkerRoot == Root);
	}

	UObject* Resolve(UObject* Object) const
	{
		if (!Object)
			return NULL;
		if (UObject* Dest = Objects.FindRef(Object))
			return Dest;
		return IsAuthored(Object) ? Object : NULL;
	}

	void Bind(UObject* Source, UObject* Dest)
	{
		Objects.Set(Source, Dest);
		EditableObjects.Add(Dest);
		KeepAlive->ReferencedObjects.AddItem(Dest);
		FDuplicatedObjectInfo* Binding = new(BindingStorage) FDuplicatedObjectInfo;
		Binding->DupObject = Dest;
		NativeBindings.Set(Source, Binding);
	}

	static void DisableInstancing(FObjectInstancingGraph& Graph)
	{
		Graph.EnableObjectInstancing(FALSE);
		Graph.EnableComponentInstancing(FALSE);
		Graph.SetLoadingObject(TRUE);
	}

	UObject* Allocate(UObject* Source, FFeedbackContext& Warn)
	{
		if (UObject* Dest = Objects.FindRef(Source))
			return Dest;
		if (!Source->GetOuter() || (!Entries.Find(Source) && !Source->IsA(UPackage::StaticClass())))
		{
			Warn.Logf(NAME_Error, TEXT("Missing native owner in packed scope: %s"), *Source->GetFullName());
			return NULL;
		}
		UObject* Outer = Allocate(Source->GetOuter(), Warn);
		if (!Outer)
			return NULL;
		if (UObject* Existing = UObject::StaticFindObjectFast(UObject::StaticClass(), Outer, Source->GetFName()))
		{
			if (!OverlayRoots.Contains(Outer->GetOutermost()) || Existing->GetClass() != Source->GetClass() ||
				Existing->HasAnyFlags(RF_HasStack) != Source->HasAnyFlags(RF_HasStack))
			{
				Warn.Logf(NAME_Error, TEXT("Conflicting editable object identity for %s"), *Source->GetFullName());
				return NULL;
			}
			Bind(Source, Existing);
			return Existing;
		}
		const EObjectFlags Flags = Source->GetMaskedFlags(RF_Load &
			~(RF_LoadContextFlags | RF_Native | RF_ClassDefaultObject));
		FObjectInstancingGraph Graph;
		DisableInstancing(Graph);
		UObject* Dest = Source->IsA(UPackage::StaticClass())
			? UObject::CreatePackage(Outer, *Source->GetName())
			: UObject::StaticConstructObject(Source->GetClass(), Outer, Source->GetFName(),
				Flags, NULL, GError, INVALID_OBJECT, &Graph);
		if (!Dest || Dest->GetFName() != Source->GetFName() || Dest->GetOuter() != Outer)
			return NULL;
		Bind(Source, Dest);
		return Dest;
	}

	class FWriter : public FDuplicateDataWriter
	{
	public:
		FWriter(FPackedObjectGraph& InGraph, UObject* Source, UObject* Dest, FObjectInstancingGraph& Instancing)
			: FDuplicateDataWriter(InGraph.NativeBindings, InGraph.Scratch, Source, Dest, 0, 0, &Instancing)
			, Graph(InGraph)
		{
		}

		virtual FArchive& operator<<(UObject*& Value) override
		{
			if (Value && !Graph.Resolve(Value) && !Unresolved)
				Unresolved = Value;
			// FDuplicateDataReader resolves this source pointer using the shared seed table.
			static_cast<FArchive&>(*this).Serialize(&Value, sizeof(Value));
			return *this;
		}

		UObject* Unresolved = NULL;
	private:
		FPackedObjectGraph& Graph;
	};

	UBOOL Replay(UObject* Source, FFeedbackContext& Warn)
	{
		if (Copied.Contains(Source) || Source->IsA(UPackage::StaticClass()))
			return TRUE;
		if (Copying.Contains(Source))
		{
			Warn.Logf(NAME_Error, TEXT("Packed archetype cycle: %s"), *Source->GetFullName());
			return FALSE;
		}

		Copying.Add(Source);
		UObject* SourceArchetype = Source->GetArchetype();
		if (Entries.Find(SourceArchetype) && !Replay(SourceArchetype, Warn))
			return FALSE;
		UObject* Archetype = Resolve(SourceArchetype);
		UObject* Dest = Objects.FindRef(Source);
		if (SourceArchetype && !Archetype)
		{
			Warn.Logf(NAME_Error, TEXT("Unbound packed archetype for %s"), *Source->GetFullName());
			return FALSE;
		}
		FObjectInstancingGraph Graph;
		DisableInstancing(Graph);
		if (Archetype && Dest->GetArchetype() != Archetype)
		{
			// Retail serializes tagged deltas against the archetype, so the exact
			// authored defaults must be installed before replay.
			Dest->SetArchetype(Archetype, TRUE, &Graph);
		}

		Scratch.Reset();
		const INT NumBindings = NativeBindings.Num();
		FWriter Writer(*this, Source, Dest, Graph);
		if (NativeBindings.Num() != NumBindings || Writer.UnserializedObjects.Num() != 1)
		{
			Warn.Logf(NAME_Error, TEXT("Unbound native component while replaying %s"), *Source->GetFullName());
			// The stock writer owns any implicit allocations it inserted.
			for (TMap<UObject*, FDuplicatedObjectInfo*>::TIterator It(NativeBindings); It; ++It)
				if (!Objects.Find(It.Key()))
				{
					delete It.Value();
					It.RemoveCurrent();
				}
			return FALSE;
		}
		Source->Serialize(Writer);
		if (Writer.Unresolved || Writer.IsError())
		{
			Warn.Logf(NAME_Error, TEXT("Unbound packed dependency of %s: %s"), *Source->GetFullName(),
				Writer.Unresolved ? *Writer.Unresolved->GetFullName() : TEXT("native serialization error"));
			return FALSE;
		}
		FDuplicateDataReader Reader(NativeBindings, Scratch);
		Dest->Serialize(Reader);
		if (Reader.IsError() || Reader.Tell() != Writer.TotalSize())
		{
			Warn.Logf(NAME_Error, TEXT("Native packed archive shape differs for %s"), *Source->GetFullName());
			return FALSE;
		}
		Copying.Remove(Copying.FindId(Source));
		Copied.Add(Source);
		return TRUE;
	}

	UBOOL Audit(UObject& Dest, FFeedbackContext& Warn) const
	{
		TArray<UObject*> Refs;
		FArchiveObjectReferenceCollector Collector(&Refs, NULL, FALSE, FALSE, FALSE, TRUE);
		Dest.Serialize(Collector);
		for (INT I = 0; I < Refs.Num(); ++I)
		{
			UObject* Ref = Refs(I);
			if (Ref && (DonorRoots.Contains(Ref->GetOutermost()) || DonorLinkers.Contains(Ref->GetLinker()) ||
				(Ref->GetOutermost()->PackageFlags & PKG_Cooked) ||
				(Ref->GetLinker() && (Ref->GetLinker()->Summary.PackageFlags & PKG_Cooked)) ||
				(Objects.Find(Ref) && Objects.FindRef(Ref) != Ref) ||
				(bScoped && Ref->GetLinker() && !IsAuthored(Ref))))
			{
				ULinkerLoad* RefLinker = Ref->GetLinker();
				if (!RefLinker)
					RefLinker = ULinkerLoad::FindExistingLinkerForPackage(Ref->GetOutermost());
				Warn.Logf(NAME_Error, TEXT("Editable object %s still refers to donor %s (owner flags 0x%08x, archive %s)"),
					*Dest.GetFullName(), *Ref->GetFullName(), Ref->GetOutermost()->PackageFlags,
					RefLinker ? *RefLinker->Filename : TEXT("None"));
				return FALSE;
			}
		}
		return TRUE;
	}

	UBOOL BindCrossLevelTables(FFeedbackContext& Warn)
	{
		for (INT I = 0; I < Packages.Num(); ++I)
		{
			UPackage* Donor = Packages(I).Donor;
			UPackage* Editable = Packages(I).Editable;
			Editable->ImportGuids = Donor->ImportGuids;
			for (TMap<FGuid, UObject*>::TConstIterator It(Donor->ExportGuids); It; ++It)
			{
				UObject* Dest = Objects.FindRef(It.Value());
				if (!Dest || Dest->GetOutermost() != Editable)
				{
					Warn.Logf(NAME_Error, TEXT("Unbound cross-level export %s in %s"),
						*It.Key().String(), *Editable->GetName());
					return FALSE;
				}
				Editable->ExportGuids.Set(It.Key(), Dest);
				GCrossLevelReferenceManager->CrossLevelObjectToGuidMap.Set(Dest, It.Key());
			}
		}
		// A reference to an unloaded level may have a NULL value in the
		// serialized UObject. ULinkerSave finds its GUID by owner+offset.
		struct FPendingReference
		{
			FGuid Guid;
			UObject* Owner;
			DWORD Offset;
		};
		TArray<FPendingReference> Pending;
		for (TMultiMap<FGuid, FDelayedCrossLevelRef>::TConstIterator It(
			GCrossLevelReferenceManager->DelayedCrossLevelFixupMap); It; ++It)
		{
			if (Entries.Find(It.Value().Object))
			{
				UObject* Owner = Objects.FindRef(It.Value().Object);
				if (!Owner || It.Value().Offset >= DWORD(Owner->GetClass()->GetPropertiesSize()))
				{
					Warn.Logf(NAME_Error, TEXT("Unbound deferred cross-level reference %s"), *It.Key().String());
					return FALSE;
				}
				Pending.AddItem(FPendingReference{ It.Key(), Owner, It.Value().Offset });
			}
		}
		for (INT I = 0; I < Pending.Num(); ++I)
		{
			const FPendingReference& Ref = Pending(I);
			GCrossLevelReferenceManager->DelayedCrossLevelFixupMap.Add(
				Ref.Guid, FDelayedCrossLevelRef(Ref.Owner, Ref.Offset));
		}
		return TRUE;
	}
};
}
