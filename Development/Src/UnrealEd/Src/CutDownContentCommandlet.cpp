#include "EnginePrivate.h"
#include "../Inc/Editor.h"

BEGIN_COMMANDLET(CutDownContent,Editor)
	void CreateCustomEngine() override;
END_COMMANDLET

IMPLEMENT_CLASS(UCutDownContentCommandlet);
static_assert(sizeof(UCutDownContentCommandlet) == 0x7c);

void UCutDownContentCommandlet::CreateCustomEngine()
{
	UClass* EditorClass = UObject::StaticLoadClass(UEditorEngine::StaticClass(), NULL,
		TEXT("engine-ini:Engine.Engine.EditorEngine"), NULL, LOAD_DisallowFiles, NULL);
	EditorClass->GetDefaultObject(TRUE);
	GUglyHackFlags |= HACK_ClassLoadingDisabled;
	EditorClass->ConditionalLink();
	GUglyHackFlags &= ~HACK_ClassLoadingDisabled;

	GEngine = GEditor = ConstructObject<UEditorEngine>(EditorClass);
	GEditor->InitEditor();
}

INT UCutDownContentCommandlet::Main(const FString& Params)
{
	const TArray<FString> PackageFiles = GPackageFileCache->GetPackageFileList();
	if (PackageFiles.Num() == 0)
	{
		return 0;
	}

	const FString Root = TEXT("..") PATH_SEPARATOR TEXT("CutdownPackages");
	const FString MapDirectory = Root * TEXT("Maps");
	const FString ContentDirectory = Root * TEXT("Packages");
	GFileManager->MakeDirectory(*ContentDirectory, TRUE);
	GFileManager->MakeDirectory(*MapDirectory, TRUE);

	TArray<FString> BasePackages;
	FString Token;
	const TCHAR* Parms = *Params;
	while (ParseToken(Parms, Token, FALSE))
	{
		BasePackages.AddItem(FFilename(Token).GetBaseFilename());
	}

	for (INT PackageIndex = 0; PackageIndex < PackageFiles.Num(); ++PackageIndex)
	{
		const FFilename Filename(PackageFiles(PackageIndex));
		if (Filename.GetExtension() == TEXT("u"))
		{
			if (UObject::LoadPackage(NULL, *Filename, LOAD_None) == NULL)
			{
				warnf(NAME_Log, TEXT("Error loading %s!"), *Filename);
			}
		}
	}
	UObject::ResetLoaders(NULL);

	for (INT PackageIndex = 0; PackageIndex < PackageFiles.Num(); ++PackageIndex)
	{
		const FFilename Filename(PackageFiles(PackageIndex));
		if (!BasePackages.ContainsItem(Filename.GetBaseFilename()))
		{
			continue;
		}

		UObject::CollectGarbage(RF_Native | RF_Standalone);
		UPackage* Package = UObject::LoadPackage(NULL, *Filename, LOAD_None);
		if (Package == NULL)
		{
			warnf(NAME_Log, TEXT("Error loading %s!"), *Filename);
			continue;
		}

		warnf(NAME_Log, TEXT("Loaded %s (%d/%d)"), *Filename, PackageIndex, PackageFiles.Num());
		if (UWorld* World = FindObject<UWorld>(Package, TEXT("TheWorld")))
		{
			const FString MapFilename = MapDirectory * Filename.GetCleanFilename();
			UObject::SavePackage(Package, World, 0, *MapFilename, GWarn);
		}
	}

	warnf(NAME_Log, TEXT("Done loading. Now Saving."));
	const UBOOL bStrip = ParseParam(*Params, TEXT("strip"));
	for (INT PackageIndex = 0; PackageIndex < PackageFiles.Num(); ++PackageIndex)
	{
		const FFilename Filename(PackageFiles(PackageIndex));
		UPackage* Package = FindObject<UPackage>(NULL, *Filename.GetBaseFilename());
		if (bStrip)
		{
			for (TObjectIterator<UObject> It; It; ++It)
			{
				if (It->IsIn(Package))
				{
					It->StripData(UE3::PLATFORM_Unknown, TRUE);
				}
			}
		}

		const FString UpperFilename = Filename.ToUpper();
		if (UpperFilename.InStr(TEXT("ENGINEPACKAGES")) != INDEX_NONE ||
			UpperFilename.InStr(TEXT("ENGINE\\CONTENT")) != INDEX_NONE ||
			Package == NULL || Filename.GetExtension() != TEXT("upk"))
		{
			continue;
		}

		warnf(NAME_Log, TEXT("Saving %s"), *Filename);
		const FString PackageFilename = ContentDirectory * Filename.GetCleanFilename();
		UObject::SavePackage(Package, NULL, RF_Standalone, *PackageFilename, NULL);
	}
	return 0;
}

namespace UE3::RetailEditor
{
UClass* StaticClassCutDownContentCommandlet()
{
	return UCutDownContentCommandlet::StaticClass();
}
}
