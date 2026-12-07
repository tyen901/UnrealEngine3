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

struct FLocaleSourceView
{
	ULinkerLoad* Primary;
	TMap<FString, FLocaleSourceRow> Rows;
	TArray<ULinkerLoad*> Layers;
	TMap<ULinkerLoad*, INT> NetBases;
	TArray<FLocaleSourceRow> Fallbacks;

	void Add(ULinkerLoad* Layer, INT NetBase)
	{
		Layers.AddItem(Layer);
		NetBases.Set(Layer, NetBase);
		for (INT I = 0; I < Layer->ExportMap.Num(); ++I)
		{
			const FString Path = Layer->GetExportPathName(I, TEXT("")).Mid(1);
			if (!Rows.Find(Path))
			{
				const FLocaleSourceRow Row{ Layer, I };
				Rows.Set(Path, Row);
				if (Layer != Primary)
					Fallbacks.AddItem(Row);
			}
		}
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
		for (TMap<FString, FLocaleSourceRow>::TIterator It(View->Rows); It; ++It)
			if (It.Value().Linker == Source)
				It.RemoveCurrent();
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
