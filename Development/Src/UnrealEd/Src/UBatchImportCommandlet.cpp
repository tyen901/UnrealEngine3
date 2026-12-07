/* Native unattended import of editable world and package text. */
#include "../Inc/Editor.h"
#include "EngineMaterialClasses.h"
#include "FConfigCacheIni.h"

namespace UE3::RetailEditor
{
void CreateAssetOnlyEngine();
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
