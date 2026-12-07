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
			Obj->PostEditChange();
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

UBOOL ImportMap(const FPackageImport& Job)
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
		if (!ImportMap(Jobs(0)))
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
