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
		UBOOL Failed = FALSE;

		FArchive(ULinkerLoad& InPhysical, UPackage* InScript) : Physical(InPhysical), Script(InScript) {}

		UBOOL Index(const TSet<FName>& Owners)
		{
			const INT Count = Physical.ExportMap.Num();
			Roots.Init(INDEX_NONE, Count);
			Bindings.AddZeroed(Count);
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

		UBOOL Resolve(INT I, UObject*& Out)
		{
			const INT Root = Roots(I);
			const FObjectExport& E = Physical.ExportMap(I);
			if (SelectedRoots.Contains(Root))
			{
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

	static UBOOL Resolve(ULinkerLoad& Physical, INT I, UObject*& Out)
	{
		for (FPackedScriptExportScope* Scope = Active; Scope; Scope = Scope->Previous)
			if (FArchive** Found = Scope->Archives.Find(&Physical))
				return (*Found)->Resolve(I, Out);
		return FALSE;
	}

public:
	FPackedScriptExportScope() : Previous(Active), PreviousResolver(ULinkerLoad::PackedScriptExportResolver) { Active = this; }
	FPackedScriptExportScope(const FPackedScriptExportScope&) = delete;
	FPackedScriptExportScope& operator=(const FPackedScriptExportScope&) = delete;
	~FPackedScriptExportScope()
	{
		for (TMap<ULinkerLoad*, FArchive*>::TIterator It(Archives); It; ++It)
			delete It.Value();
		ULinkerLoad::PackedScriptExportResolver = PreviousResolver;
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
			if (!A.SelectedRoots.Contains(Root))
				continue;
			UObject* Object = Physical.CreatePackedExport(I);
			const FObjectExport& E = Physical.ExportMap(I);
			if (Object && !A.Failed && !E._Object)
				continue; // Borrowed row: the canonical archive owns preload and capture.
			if (Object)
				Physical.Preload(Object);
			const FName Owner = Physical.ExportMap(Root).ObjectName;
			if (A.Failed || !Object || E._Object != Object || Object->GetFName() != E.ObjectName ||
				Object->GetOutermost()->GetFName() != Owner || (I != Root &&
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
