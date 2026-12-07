// The physical .u is an asset donor, never a source of executable script. Keep
// cooked indices meaningful without putting compiled objects in cooked slots:
// EndLoad dissociates forced slots and DetachExport expects to own all others.
UBOOL ResolvePackedUnionExport(ULinkerLoad& Physical, INT Index, UObject*& Resolved);

class FPackedScriptExportScope
{
	struct FArchive
	{
		ULinkerLoad& Physical;
		UPackage* Script;
		TArray<INT> Roots;
		TSet<INT> ForcedRoots, SelectedRoots;
		TArray<UObject*> Bindings;
		TArray<BYTE> DirectRoots; // 0 = unresolved, 1 = compiled metadata, 2 = direct asset
		TBitArray<> InContext;
		UBOOL Failed = FALSE;

		FArchive(ULinkerLoad& InPhysical, UPackage* InScript) : Physical(InPhysical), Script(InScript) {}

		UBOOL Index(const TSet<FName>& Owners)
		{
			const INT Count = Physical.ExportMap.Num();
			Roots.Init(INDEX_NONE, Count);
			Bindings.AddZeroed(Count);
			DirectRoots.AddZeroed(Count);
			InContext.Init(FALSE, Count);
			for (INT I = 0; I < Count; ++I)
				InContext(I) = (Physical.ExportMap(I).ObjectFlags & Physical._ContextFlags) != 0;
			TArray<INT> Chain;
			for (INT I = 0; I < Count; ++I)
			{
				if (Roots(I) != INDEX_NONE)
					continue;
				Chain.Reset();
				INT At = I, Root = I;
				while (Roots(At) == INDEX_NONE)
				{
					Roots(At) = -2; // Visiting, not a resolved root.
					Chain.AddItem(At);
					const FObjectExport& E = Physical.ExportMap(At);
					if (E.OuterIndex <= 0)
					{
						Root = At;
						if (E.OuterIndex == 0 && E.HasAnyFlags(EF_ForcedExport) &&
							Physical.GetExportClassName(At) == NAME_Package)
						{
							ForcedRoots.Add(At);
							if (Owners.Contains(E.ObjectName))
								SelectedRoots.Add(At);
						}
						break;
					}
					At = E.OuterIndex - 1;
					if (!Roots.IsValidIndex(At) || Roots(At) == -2)
					{
						warnf(NAME_Error, TEXT("Invalid outer chain for export %d in %s"), I + 1, *Physical.Filename);
						return FALSE;
					}
					if (Roots(At) != INDEX_NONE)
					{
						Root = Roots(At);
						break;
					}
				}
				for (INT J = 0; J < Chain.Num(); ++J)
					Roots(Chain(J)) = Root;
			}
			return TRUE;
		}

		UBOOL IsDirect(INT I)
		{
			const INT Root = Roots(I);
			BYTE& Kind = DirectRoots(Root);
			if (!Kind)
			{
				const FObjectExport& E = Physical.ExportMap(Root);
				Kind = 1;
				// Classes (ClassIndex == 0), CDOs and their entire template trees
				// are products of Make, never binary imports from the original script.
				if (E.OuterIndex || E.HasAnyFlags(EF_ForcedExport) || !E.ClassIndex ||
					(E.ObjectFlags & (RF_ClassDefaultObject | RF_Native)))
					return FALSE;
				UClass* Type = Physical.ResolvePackedExportClass(Root);
				if (!Type)
				{
					Failed = TRUE;
					warnf(NAME_Error, TEXT("Cannot resolve asset class for %s in %s"), *E.ObjectName.ToString(), *Physical.Filename);
				}
				else if (!Type->IsChildOf(UField::StaticClass()) && !Type->IsChildOf(UMetaData::StaticClass()) &&
					!Type->IsChildOf(UTextBuffer::StaticClass()) && !Type->IsChildOf(UObjectReferencer::StaticClass()))
					Kind = 2;
			}
			return Kind == 2;
		}

		UBOOL Resolve(INT I, UObject*& Out)
		{
			const INT Root = Roots(I);
			const FObjectExport& E = Physical.ExportMap(I);
			const UBOOL Direct = IsDirect(I);
			if (Direct || SelectedRoots.Contains(Root))
			{
				if (Direct && Physical.GetExportClassName(I) == NAME_Package)
				{
					UObject* Parent = E.OuterIndex ? Physical.CreatePackedExport(E.OuterIndex - 1) : Script;
					if (Parent && (Out = UObject::StaticFindObjectFast(UPackage::StaticClass(), Parent, E.ObjectName, TRUE)) != NULL)
						return TRUE; // Reuse the structural group, never rebind its compiled linker.
				}
				if (ResolvePackedUnionExport(Physical, I, Out))
				{
					Failed |= Out == NULL;
					return TRUE;
				}
				// No executable export, including one reached as an asset dependency,
				// may fall through to cooked serialization.
				UClass* Type = Physical.ResolvePackedExportClass(I);
				if (Type && !(E.ObjectFlags & (RF_Native | RF_ClassDefaultObject)) && !Type->IsChildOf(UField::StaticClass()))
					return FALSE;
				warnf(NAME_Error, TEXT("Not an asset export: %s [%d] in %s"), *E.ObjectName.ToString(), I + 1, *Physical.Filename);
			}
			else if (ForcedRoots.Contains(Root))
			{
				// Some children carry only their owner's forced-export flag.
				if (ResolvePackedCanonicalExport(Physical, I, Out))
				{
					Failed |= Out == NULL;
					return TRUE;
				}
				warnf(NAME_Error, TEXT("No canonical owner for %s [%d] in %s"), *E.ObjectName.ToString(), I + 1, *Physical.Filename);
			}
			else if (Physical.ExportMap(Root).OuterIndex == 0)
			{
				if ((Out = Bindings(I)) != NULL)
					return TRUE;
				UObject* Parent = E.OuterIndex == 0 ? Script : Physical.CreatePackedExport(E.OuterIndex - 1);
				UClass* Type = Physical.ResolvePackedExportClass(I);
				Out = Type && Parent ? UObject::StaticFindObjectFast(Type, Parent, E.ObjectName, TRUE) : NULL;
				if (Out && Out->GetOutermost() == Script && Out->HasAnyFlags(RF_ClassDefaultObject) == !!(E.ObjectFlags & RF_ClassDefaultObject))
				{
					Bindings(I) = Out;
					return TRUE;
				}
				warnf(NAME_Error, TEXT("Compiled script has no matching %s %s (referenced from %s)"),
					*Physical.GetExportClassName(I).ToString(), *Physical.GetExportPathName(I, *Script->GetPathName()), *Physical.Filename);
			}
			else
				warnf(NAME_Error, TEXT("Export %d in %s has no script or asset owner"), I + 1, *Physical.Filename);
			Out = NULL;
			Failed = TRUE;
			return TRUE;
		}
	};

	TMap<ULinkerLoad*, FArchive*> Archives;
	static FPackedScriptExportScope* Active;
	FPackedScriptExportScope* Previous;
	ULinkerLoad::FPackedForcedExportResolver PreviousResolver;
	ULinkerLoad::FPackedExportOverlay PreviousOverlay;

	static UBOOL Place(ULinkerLoad& Physical, INT I, UObject*& Parent)
	{
		for (FPackedScriptExportScope* Scope = Active; Scope; Scope = Scope->Previous)
			if (FArchive** A = Scope->Archives.Find(&Physical))
			{
				if (!(*A)->IsDirect(I))
					return FALSE;
				if (Parent == Physical.LinkerRoot)
					Parent = (*A)->Script;
				return TRUE;
			}
		return FALSE;
	}

	static UBOOL Resolve(ULinkerLoad& Physical, INT I, UObject*& Out)
	{
		for (FPackedScriptExportScope* Scope = Active; Scope; Scope = Scope->Previous)
			if (FArchive** Found = Scope->Archives.Find(&Physical))
				return (*Found)->Resolve(I, Out);
		return FALSE;
	}

public:
	FPackedScriptExportScope() : Previous(Active), PreviousResolver(ULinkerLoad::PackedScriptExportResolver),
		PreviousOverlay(ULinkerLoad::PackedExportOverlay) { Active = this; }
	FPackedScriptExportScope(const FPackedScriptExportScope&) = delete;
	FPackedScriptExportScope& operator=(const FPackedScriptExportScope&) = delete;
	~FPackedScriptExportScope()
	{
		for (TMap<ULinkerLoad*, FArchive*>::TIterator It(Archives); It; ++It)
			delete It.Value();
		ULinkerLoad::PackedScriptExportResolver = PreviousResolver;
		ULinkerLoad::PackedExportOverlay = PreviousOverlay;
		Active = Previous;
	}

	UBOOL Bind(ULinkerLoad& Physical, UPackage* Script, const TSet<FName>& Owners)
	{
		if (FArchive** Found = Archives.Find(&Physical))
			return (*Found)->Script == Script;
		if (!Script || Script == Physical.LinkerRoot || (Script->PackageFlags & PKG_Cooked))
		{
			warnf(NAME_Error, TEXT("Missing distinct compiled script package for %s"), *Physical.Filename);
			return FALSE;
		}
		FArchive* Source = new FArchive(Physical, Script);
		if (!Source->Index(Owners))
		{
			delete Source;
			return FALSE;
		}
		Archives.Set(&Physical, Source);
		ULinkerLoad::PackedScriptExportResolver = &Resolve;
		ULinkerLoad::PackedExportOverlay = &Place;
		return TRUE;
	}

	static UBOOL Load(ULinkerLoad& Physical, UPackage* Script, const TSet<FName>& Owners,
		TArray<UE3::RetailEditor::FPackedDonorExport>& Items)
	{
		if (!Active || !Active->Bind(Physical, Script, Owners))
			return FALSE;
		FArchive& A = **Active->Archives.Find(&Physical);
		for (INT I = 0; I < A.Roots.Num(); ++I)
		{
			const INT Root = A.Roots(I);
			if (!A.InContext(I))
				continue;
			const UBOOL Direct = A.IsDirect(I);
			if (!Direct && !A.SelectedRoots.Contains(Root))
				continue;
			UObject* Object = Physical.CreatePackedExport(I);
			const FObjectExport& E = Physical.ExportMap(I);
			const UBOOL CompiledGroup = Direct && Object && !E._Object && Object->IsA(UPackage::StaticClass());
			if (Object && !A.Failed && !E._Object && !CompiledGroup)
				continue; // Borrowed row: the canonical archive owns preload and capture.
			if (Object && !CompiledGroup)
				Physical.Preload(Object);
			const FName Owner = Direct ? Script->GetFName() : Physical.ExportMap(Root).ObjectName;
			if (A.Failed || !Object || (!CompiledGroup && E._Object != Object) || Object->GetFName() != E.ObjectName ||
				Object->GetOutermost()->GetFName() != Owner || (!CompiledGroup && (Direct || I != Root) &&
				(Object->GetLinker() != &Physical || Object->GetLinkerIndex() != I)))
			{
				warnf(NAME_Error, TEXT("Cannot read asset %s [%d] from %s"), *E.ObjectName.ToString(), I + 1, *Physical.Filename);
				return FALSE;
			}
			UE3::RetailEditor::FPackedDonorExport Item;
			Item.Linker = &Physical;
			Item.ExportIndex = I;
			Item.Source = Object;
			Item.LogicalOwner = Object->GetOutermost();
			Item.LogicalName = Owner;
			Items.AddItem(Item);
		}
		return !A.Failed;
	}
};

FPackedScriptExportScope* FPackedScriptExportScope::Active = NULL;

UBOOL LoadPackedScriptAssets(ULinkerLoad& Physical, UPackage* AuthoredScript, const TSet<FName>& SelectedOwners,
	TArray<UE3::RetailEditor::FPackedDonorExport>& Items)
{
	return FPackedScriptExportScope::Load(Physical, AuthoredScript, SelectedOwners, Items);
}

struct FPackedScriptAssets
{
	UObjectReferencer* Pins = NULL;

	~FPackedScriptAssets()
	{
		if (Pins)
			Pins->RemoveFromRoot();
	}

	UBOOL Publish(const TArray<UE3::RetailEditor::FPackedDonorExport>& Items, const FString& ContentRoot)
	{
		using namespace UE3::RetailEditor;
		TMap<UPackage*, TSet<UObject*> > Roots;
		for (INT I = 0; I < Items.Num(); ++I)
		{
			const FPackedDonorExport& Item = Items(I);
			if (Item.LogicalOwner == Item.Linker->LinkerRoot || !(Item.LogicalOwner->PackageFlags & PKG_ContainsScript))
				continue;
			UObject* Object = Item.Source;
			if (Object == Item.LogicalOwner || Object->IsA(UField::StaticClass()) || Object->IsTemplate(RF_ClassDefaultObject))
				continue;
			if (!Pins)
			{
				Pins = ConstructObject<UObjectReferencer>(UObjectReferencer::StaticClass(), UObject::GetTransientPackage(),
					NAME_None, RF_Transient);
				Pins->AddToRoot();
			}
			Pins->ReferencedObjects.AddItem(Object);
			while (Object->GetOuter() != Item.LogicalOwner)
				Object = Object->GetOuter();
			Roots.FindOrAdd(Item.LogicalOwner).Add(Object);
		}

		for (TMap<UPackage*, TSet<UObject*> >::TIterator It(Roots); It; ++It)
		{
			UPackage* Script = It.Key();
			const FString File = ScriptAssetFilename(FFilename(ContentRoot).GetPath(), *Script);
			if (!GFileManager->MakeDirectory(*FFilename(File).GetPath(), TRUE))
				return FALSE;
			// A private, empty root prevents any compiled class, CDO or bytecode being
			// exported. References back to those objects are real package imports.
			const FName Alias = UObject::MakeUniqueObjectName(NULL, UPackage::StaticClass(), FName(TEXT("_ScriptAssetSource")));
			UPackage* Source = UObject::CreatePackage(NULL, *Alias.ToString());
			TArray<UObject*> Moved;
			UBOOL OK = TRUE;
			for (TSet<UObject*>::TConstIterator Asset(It.Value()); Asset && OK; ++Asset)
			{
				OK = MoveScriptAsset(**Asset, *Source);
				if (OK)
				{
					(*Asset)->SetFlags(RF_Public | RF_Standalone);
					Moved.AddItem(*Asset);
				}
			}
			Source->MarkAsFullyLoaded();
			if (OK)
				OK = UObject::SavePackage(Source, NULL, RF_Public | RF_Standalone, *File, GWarn);
			// Restore canonical names even if saving failed. Other packages in the
			// cohort must serialize Script.Asset, not our temporary physical root.
			for (INT J = 0; J < Moved.Num(); ++J)
				if (!MoveScriptAsset(*Moved(J), *Script))
					OK = FALSE;
			if (!OK)
				return FALSE;
			warnf(TEXT("Saved editable assets of %s to %s"), *Script->GetName(), *File);
		}
		return TRUE;
	}
};
