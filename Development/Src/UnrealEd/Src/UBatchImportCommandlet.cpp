/* Native unattended import of editable world and package text. */
#include "../Inc/Editor.h"
#include "../Inc/UnEdTextureImport.h"
#include "EngineMaterialClasses.h"
#include "PackageSaveRoots.h"
#include "FConfigCacheIni.h"

extern UBOOL GAuthoringMaterialResources;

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
	FFilename Input, Source, Output;
	UPackage* Package;
};

UBOOL AddJob(TArray<FPackageImport>& Jobs, const FString& Input, const FString& Source, const FString& Physical = FString())
{
	if (!Input.Len() || !Source.Len())
		return FALSE;
	FPackageImport& Job = *new(Jobs) FPackageImport;
	Job.Input = *Input;
	Job.Source = *Source;
	Job.Output = *(Physical.Len() ? Physical : Source);
	if (Job.Source.GetCleanFilename() != Job.Output.GetCleanFilename())
	{
		warnf(NAME_Error, TEXT("Staged path changes package identity: %s -> %s"), *Job.Source, *Job.Output);
		return FALSE;
	}
	Job.Package = NULL;
	const FString Dir = Job.Output.GetPath();
	return !Dir.Len() || GFileManager->MakeDirectory(*Dir, TRUE);
}

UBOOL ReadPackageBody(const FPackageImport& Job, FString& Text, const TCHAR*& Body)
{
	FString Header;
	if (!appLoadFileToString(Text, *Job.Input))
		return FALSE;
	Body = *Text;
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
	return TRUE;
}

UBOOL FinalizeObjects(TArray<UObject*>& Imported)
{
	TSet<UObject*> Seen;
	INT Count = 0;
	for (INT I = 0; I < Imported.Num(); ++I)
	{
		UObject* Obj = Imported(I);
		if (!Seen.Contains(Obj)) { Seen.Add(Obj); Imported(Count++) = Obj; }
	}
	Imported.Remove(Count, Imported.Num() - Count);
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
		// Material instances and static mesh builds use this fallback. Do not load
		// unrelated editor materials while their authoring packages are being created.
		GEngine->DefaultMaterial = Special;
		if (Imported.ContainsItem(Special))
			Special->PostEditChange();
	}
	enum EInstanceState { Unvisited, Visiting, Finished };
	TMap<UMaterialInstance*, EInstanceState> Instances;
	for (INT I = 0; I < Imported.Num(); ++I)
	{
		UObject* Obj = Imported(I);
		// Apply has finalized 2D faces with their exported settings.
		if (Obj->IsA(UTexture2D::StaticClass()) || UE3::RetailEditor::DeferInterchangeCubeEdit(Obj))
			continue;
		Obj->PostEditImport();
		if (UMaterialInstance* Instance = Cast<UMaterialInstance>(Obj))
			Instances.Set(Instance, Unvisited);
		else if (Obj != Special && !Obj->IsA(UStaticMesh::StaticClass()))
			Obj->PostEditChange();
	}
	TArray<UMaterialInstance*> Chain;
	for (TMap<UMaterialInstance*, EInstanceState>::TIterator It(Instances); It; ++It)
	{
		UMaterialInstance* Instance = It.Key();
		while (EInstanceState* State = Instances.Find(Instance))
		{
			if (*State == Finished) break;
			if (*State == Visiting)
			{
				warnf(NAME_Error, TEXT("Material instance parent cycle at %s"), *Instance->GetPathName());
				return FALSE;
			}
			*State = Visiting;
			Chain.AddItem(Instance);
			Instance = Cast<UMaterialInstance>(Instance->Parent);
		}
		while (Chain.Num())
		{
			Instance = Chain.Pop();
			Instance->PostEditChange();
			*Instances.Find(Instance) = Finished;
		}
	}
	for (INT I = 0; I < Imported.Num(); ++I)
		if (Imported(I)->IsA(UStaticMesh::StaticClass()))
			Imported(I)->PostEditChange();
	return TRUE;
}

UBOOL ImportMap(TArray<FPackageImport>& Jobs)
{
	const FPackageImport& Job = Jobs(0);
	GEngine->LoadConfig();
	GEngine->InitializeObjectReferences();
	// Build a real saveable package without starting a renderer in the commandlet.
	UWorld::CreateNewInPackage(UObject::CreatePackage(NULL, NULL));
	UPackage* Pkg = GWorld->GetOutermost();
	const FString Name = Job.Source.GetBaseFilename();
	// Rename without REN_Test treats an existing package as a fatal engine error.
	if (!Pkg->Rename(*Name, NULL, REN_Test) || !Pkg->Rename(*Name, NULL, REN_ForceNoResetLoaders))
		return FALSE;
	UFactory* Factory = ConstructObject<UFactory>(UE3::RetailEditor::StaticClassLevelFactory());
	const INT Errors = GWarn->Errors.Num();
	FString Text;
	const TCHAR* Body = NULL;
	for (INT I = 1; I < Jobs.Num(); ++I)
	{
		Jobs(I).Package = Pkg;
		TGuardValue<FString> SourceFile(UFactory::CurrentFilename, Jobs(I).Input);
		if (Jobs(I).Source != Job.Source || Jobs(I).Output != Job.Output || !ReadPackageBody(Jobs(I), Text, Body) ||
			!ImportT3DHierarchy(Pkg, Body, T3D_Allocate, GWarn)) return FALSE;
	}
	TArray<UObject*> Cubes;
	TGuardValue<TArray<UObject*>*> DeferCubes(UE3::RetailEditor::PendingInterchangeCubeEdits(), &Cubes);
	TArray<UObject*> Declared;
	TGuardValue<TArray<UObject*>*> ExplicitExports(UE3::Package::AdditionalSaveRoots(), &Declared);
	if (ImportObject<UWorld>(Pkg, GWorld->GetFName(), RF_Transactional, *Job.Input, NULL, Factory) != GWorld)
		return FALSE;
	TArray<UObject*> Imported;
	for (INT I = 1; I < Jobs.Num(); ++I)
	{
		TGuardValue<FString> SourceFile(UFactory::CurrentFilename, Jobs(I).Input);
		if (!ReadPackageBody(Jobs(I), Text, Body) ||
			!ImportT3DHierarchy(Pkg, Body, T3D_Apply, GWarn, &Imported)) return FALSE;
	}
	Declared.Append(Imported);
	if (Imported.Num() && !FinalizeObjects(Imported))
		return FALSE;
	for (INT I = 0; I < Cubes.Num(); ++I)
	{
		Cubes(I)->PostEditImport();
		Cubes(I)->PostEditChange();
	}
	TGuardValue<UBOOL> Staging(UE3::Package::SavingUnpublishedPackage(), Job.Output != Job.Source);
	return Errors == GWarn->Errors.Num() && GWorld->SaveWorld(*Job.Output, FALSE, FALSE, FALSE);
}
}

INT UBatchImportCommandlet::Main(const FString& Params)
{
	TGuardValue<UBOOL> AuthorResources(GAuthoringMaterialResources, TRUE);
	TArray<FPackageImport> Jobs;
	const TCHAR* Cursor = *Params;
	FString First;
	if (!ParseToken(Cursor, First, FALSE))
		return 1;
	const FString BatchPrefix(TEXT("-PackageBatch="));
	if (First.StartsWith(BatchPrefix))
	{
		FString Lines, Line;
		if (!appLoadFileToString(Lines, *First.Mid(BatchPrefix.Len()).TrimQuotes()))
			return 1;
		const TCHAR* Cursor = *Lines;
		while (ParseLine(&Cursor, Line, TRUE))
		{
			if (!Line.Len()) continue;
			FString Input, Paths, Source, Physical;
			if (!Line.Split(TEXT("\t"), &Input, &Paths))
				return 1;
			if (!Paths.Split(TEXT("\t"), &Source, &Physical))
				Source = Paths;
			else if (!Physical.Len() || Physical.InStr(TEXT("\t")) != INDEX_NONE)
				return 1;
			if (!AddJob(Jobs, Input, Source, Physical)) return 1;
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
	if (Jobs(0).Input.GetExtension() == TEXT("t3d"))
	{
		if (!ImportMap(Jobs))
			return 1;
		warnf(TEXT("Saved editable map %s"), *Jobs(0).Output);
		return 0;
	}
	TMap<FString,FPackageImport*> Outputs;
	for (INT I = 0; I < Jobs.Num(); ++I)
	{
		FPackageImport& Job = Jobs(I);
		if (Job.Input.GetExtension() != TEXT("t3dpkg"))
			return 1;
		if (FPackageImport** Known = Outputs.Find(Job.Source))
		{
			if ((*Known)->Output != Job.Output) return 1;
			Job.Package = (*Known)->Package;
			continue;
		}
		Job.Package = GFileManager->FileSize(*Job.Source) >= 0 ? LoadPackage(NULL, *Job.Source, LOAD_None)
			: CreatePackage(NULL, *Job.Source.GetBaseFilename());
		if (!Job.Package || Job.Package->GetName() != Job.Output.GetBaseFilename() ||
			(Job.Package->PackageFlags & (PKG_Cooked | PKG_ContainsScript | PKG_ContainsMap)))
		{
			warnf(NAME_Error, TEXT("Not an editable asset package: %s"), *Job.Output);
			return 1;
		}
		Outputs.Set(Job.Source, &Job);
	}
	TArray<UObject*> Imported;
	const INT Errors = GWarn->Errors.Num();
	// Keep at most one source text resident on Win32. A single package reads it
	// once; a dependency cycle first declares all identities across its members.
	FString Text;
	const TCHAR* Body = NULL;
	for (INT I = 0; I < Jobs.Num(); ++I)
	{
		TGuardValue<FString> SourceFile(UFactory::CurrentFilename, Jobs(I).Input);
		if (!ReadPackageBody(Jobs(I), Text, Body) ||
			!ImportT3DHierarchy(Jobs(I).Package, Body, T3D_Allocate, GWarn) || Errors != GWarn->Errors.Num())
		{
			warnf(NAME_Error, TEXT("Could not declare objects in %s"), *Jobs(I).Input);
			return 1;
		}
	}
	for (INT I = Jobs.Num() - 1; I >= 0; --I)
	{
		TGuardValue<FString> SourceFile(UFactory::CurrentFilename, Jobs(I).Input);
		if ((I != Jobs.Num() - 1 && !ReadPackageBody(Jobs(I), Text, Body)) ||
			!ImportT3DHierarchy(Jobs(I).Package, Body, T3D_Apply, GWarn, &Imported) || Errors != GWarn->Errors.Num())
		{
			warnf(NAME_Error, TEXT("Could not import properties from %s"), *Jobs(I).Input);
			return 1;
		}
	}
	Text.Empty();
	if (!FinalizeObjects(Imported) || Errors != GWarn->Errors.Num())
		return 1;
	// The exchange declarations, not the flags of objects from an older
	// version of this destination, are the authoritative asset roots. Save
	// also follows native references from those roots (including typed bulk).
	TMap<UPackage*, TArray<UObject*> > Roots;
	for (INT I = 0; I < Imported.Num(); ++I)
		Roots.FindOrAdd(Imported(I)->GetOutermost()).AddItem(Imported(I));
	for (TMap<FString,FPackageImport*>::TIterator It(Outputs); It; ++It)
	{
		const FPackageImport& Job = *It.Value();
		const UBOOL bStaged = Job.Output != Job.Source;
		TGuardValue<UBOOL> Staging(UE3::Package::SavingUnpublishedPackage(), bStaged);
		TGuardValue<TArray<UObject*>*> ExplicitExports(UE3::Package::AdditionalSaveRoots(), Roots.Find(Job.Package));
		if (!SavePackage(Job.Package, NULL, 0, *Job.Output, GWarn)) return 1;
		if (!bStaged) GPackageFileCache->CachePackage(*Job.Output, TRUE, FALSE);
		warnf(TEXT("Saved editable package %s"), *Job.Output);
	}
	return 0;
}
