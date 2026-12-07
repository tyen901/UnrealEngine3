// Native cooked packages choose a language by filename. Authored language
// packages can be sparse: expose a logical view only when loaded by the bare
// package name. Opening a language file explicitly edits just that source.
namespace
{
struct FLocaleSourceRow
{
	ULinkerLoad* Linker;
	INT Index;
};

struct FLocaleChild
{
	INT Parent;
	FName Name;
	friend DWORD GetTypeHash(const FLocaleChild& K) { return GetTypeHash(K.Name) ^ (DWORD(K.Parent) * 16777619u); }
	friend UBOOL operator==(const FLocaleChild& A, const FLocaleChild& B) { return A.Parent == B.Parent && A.Name == B.Name; }
};

struct FLocaleSourceView
{
	struct FNode
	{
		FName ClassName, ClassPackage;
		FLocaleSourceRow Row;
	};
	typedef TArray<INT,TInlineAllocator<1> > FChildren;
	ULinkerLoad* Primary;
	TMap<FLocaleChild, FChildren> Children;
	TArray<FNode> Nodes;
	TMap<ULinkerLoad*, TArray<INT> > RowIds;
	TArray<ULinkerLoad*> Layers;
	TMap<ULinkerLoad*, INT> NetBases;
	TArray<FLocaleSourceRow> Fallbacks;

	INT Find(INT Parent, FName Name, FName ClassName, FName ClassPackage, UClass* BaseClass = NULL) const
	{
		const FChildren* Siblings = Children.Find(FLocaleChild{ Parent, Name });
		if (Siblings)
		{
			for (INT I = 0; I < Siblings->Num(); ++I)
			{
				const INT Id = (*Siblings)(I);
				const FNode& N = Nodes(Id);
				if (N.Row.Linker && N.ClassName == ClassName && N.ClassPackage == ClassPackage)
					return Id;
			}
			if (BaseClass)
				for (INT I = 0; I < Siblings->Num(); ++I)
				{
					const INT Id = (*Siblings)(I);
					const FLocaleSourceRow& R = Nodes(Id).Row;
					UClass* Type = R.Linker ? R.Linker->ResolvePackedExportClass(R.Index) : NULL;
					if (Type && Type->IsChildOf(BaseClass))
						return Id;
				}
		}
		return INDEX_NONE;
	}

	INT ObjectId(UObject* Object) const
	{
		if (Object == Primary->LinkerRoot)
			return INDEX_NONE;
		if (Object && Object->GetOuter())
		{
			const TArray<INT>* Ids = RowIds.Find(Object->GetLinker());
			if (Ids && Ids->IsValidIndex(Object->GetLinkerIndex()))
				return (*Ids)(Object->GetLinkerIndex());
			const INT Parent = ObjectId(Object->GetOuter());
			const INT Id = Find(Parent, Object->GetFName(), Object->GetClass()->GetFName(),
				Object->GetClass()->GetOutermost()->GetFName());
			if (Id != INDEX_NONE)
				return Id;
		}
		return -2; // Not a member of this logical package.
	}

	void Add(ULinkerLoad* Layer, INT NetBase)
	{
		Layers.AddItem(Layer);
		NetBases.Set(Layer, NetBase);
		TArray<INT>& Ids = RowIds.FindOrAdd(Layer);
		Ids.Init(-2, Layer->ExportMap.Num());
		auto Index = [&](auto&& Self, INT I) -> INT
		{
			if (!Ids.IsValidIndex(I) || Ids(I) == -3)
				appThrowf(TEXT("Invalid export outer in localized source %s"), *Layer->Filename);
			if (Ids(I) != -2)
				return Ids(I);
			Ids(I) = -3;
			const FObjectExport& E = Layer->ExportMap(I);
			const INT Parent = E.OuterIndex ? Self(Self, E.OuterIndex - 1) : INDEX_NONE;
			const FName Type = Layer->GetExportClassName(I), TypePackage = Layer->GetExportClassPackage(I);
			INT Id = Find(Parent, E.ObjectName, Type, TypePackage);
			if (Id == INDEX_NONE)
			{
				const FLocaleSourceRow Row{ Layer, I };
				Id = Nodes.AddItem(FNode{ Type, TypePackage, Row });
				Children.FindOrAdd(FLocaleChild{ Parent, E.ObjectName }).AddItem(Id);
				if (Layer != Primary)
					Fallbacks.AddItem(Row);
			}
			return Ids(I) = Id;
		};
		for (INT I = 0; I < Layer->ExportMap.Num(); ++I)
			Index(Index, I);
	}
};

TMap<ULinkerLoad*, FLocaleSourceView*> GLanguageViews;

FLocaleSourceView* LocaleSourceView(ULinkerLoad* Primary)
{
	if (!Primary)
		return NULL;
	if (FLocaleSourceView** Found = GLanguageViews.Find(Primary))
		return *Found;
	if ((Primary->Summary.PackageFlags & (PKG_Cooked | PKG_SparseLocalizedSource)) != PKG_SparseLocalizedSource)
		return NULL;
	const FString Base = Primary->LinkerRoot->GetName();
	const FFilename File(Primary->Filename);
	const FString Local = File.GetBaseFilename();
	const INT Split = Local.InStr(TEXT("_"), TRUE);
	if (Split == INDEX_NONE || Local.Left(Split) != Base)
		return NULL;

	FLocaleSourceView* View = new FLocaleSourceView;
	View->Primary = Primary;
	GLanguageViews.Set(Primary, View);
	View->Add(Primary, 0);
	INT NetCount = Primary->ExportMap.Num();
	TArray<FString> Files;
	if (Local.Mid(Split + 1) != TEXT("INT"))
		Files.AddItem(File.GetPath() * (Base + TEXT("_INT.upk")));
	Files.AddItem(File.GetPath() * (Base + TEXT(".upk")));
	Files.AddItem(File.GetPath() * (Base + TEXT(".me1")));
	for (INT I = 0; I < Files.Num(); ++I)
	{
		if (GFileManager->FileSize(*Files(I)) <= 0)
			continue;
		const FName Alias = UObject::MakeUniqueObjectName(NULL, UPackage::StaticClass(), FName(TEXT("LocalizedSourceReader")));
		UPackage* Reader = UObject::CreatePackage(NULL, *Alias.ToString());
		ULinkerLoad* Layer = ULinkerLoad::CreateLinker(Reader, *Files(I), LOAD_Quiet | LOAD_NoVerify);
		if (!Layer || (Layer->Summary.PackageFlags & (PKG_Cooked | PKG_ContainsScript)))
			appThrowf(TEXT("Cannot load editable fallback %s for %s"), *Files(I), *Primary->Filename);
		GLanguageViews.Set(Layer, View);
		View->Add(Layer, NetCount);
		NetCount += Layer->ExportMap.Num();
		if (!(Layer->Summary.PackageFlags & PKG_SparseLocalizedSource))
		{
			Primary->LinkerRoot->PackageFlags |= Layer->Summary.PackageFlags &
				(PKG_ContainsMap | PKG_ContainsFaceFXData | PKG_OnlyAffectSameLevelStaticLighting);
			break; // A complete source ends the native LANG -> INT -> neutral chain.
		}
	}
	if (!(Primary->LinkerRoot->PackageFlags & PKG_ServerSideOnly) && Primary->LinkerRoot->GetGenerationNetObjectCount().Num())
		Primary->LinkerRoot->PatchNetObjectList(NetCount);
	Primary->LinkerRoot->PackageFlags &= ~PKG_SparseLocalizedSource;
	return View;
}

void DetachLocaleSource(ULinkerLoad* Source)
{
	FLocaleSourceView* View = GLanguageViews.FindRef(Source);
	if (!View)
		return;
	GLanguageViews.Remove(Source);
	View->Layers.RemoveItem(Source);
	if (Source == View->Primary)
	{
		for (INT I = 0; I < View->Layers.Num(); ++I)
			GLanguageViews.Remove(View->Layers(I));
		delete View;
	}
	else
	{
		View->RowIds.Remove(Source);
		View->NetBases.Remove(Source);
		for (INT I = 0; I < View->Nodes.Num(); ++I)
			if (View->Nodes(I).Row.Linker == Source)
				View->Nodes(I).Row.Linker = NULL;
		for (INT I = View->Fallbacks.Num()-1; I >= 0; --I)
			if (View->Fallbacks(I).Linker == Source)
				View->Fallbacks.Remove(I);
	}
}
}

INT ULinkerLoad::GetRetailSourceNetIndex(INT Index)
{
	const FLocaleSourceView* View = GLanguageViews.FindRef(this);
	return View ? View->NetBases.FindRef(this) + Index : Index;
}

void ULinkerLoad::ResetRetailLocaleSources(UPackage* Root)
{
	ULinkerLoad* Primary = FindExistingLinkerForPackage(Root);
	FLocaleSourceView* View = GLanguageViews.FindRef(Primary);
	if (!View || View->Primary != Primary)
		return;
	// Use ResetLoaders on each real reader, including normal import dissociation.
	for (INT I = View->Layers.Num() - 1; I > 0; --I)
		UObject::ResetLoaders(View->Layers(I)->LinkerRoot);
}
