#include "RetailEditorFrame.h"
#include "BusyCursor.h"
#include "UnConsoleTools.h"
#include "UnAudioCompress.h"
#include "EngineSoundClasses.h"

namespace
{
class FPackageSaveProgress
{
public:
	explicit FPackageSaveProgress(UBOOL bSilent, const ANSICHAR* Message)
		: bActive(!bSilent)
	{
		if (bActive)
		{
			GWarn->BeginSlowTask(*LocalizeUnrealEd(Message), TRUE);
		}
	}

	~FPackageSaveProgress()
	{
		if (bActive)
		{
			GWarn->EndSlowTask();
		}
	}

private:
	UBOOL bActive;
};

UBOOL SaveContentPackage(const TCHAR* Cmd, FOutputDevice& Ar)
{
	TCHAR Filename[256];
	UPackage* Package = NULL;
	if (!Parse(Cmd, TEXT("FILE="), Filename, ARRAY_COUNT(Filename)) ||
		!ParseObject<UPackage>(Cmd, TEXT("Package="), Package, NULL))
	{
		Ar.Log(NAME_ExecWarning, *LocalizeUnrealEd("MissingFilename"));
		return TRUE;
	}

	const FScopedBusyCursor BusyCursor;
	UBOOL bSilent = FALSE;
	ParseUBOOL(Cmd, TEXT("SILENT="), bSilent);

	TArray<USoundNodeWave*> Waves;
	for (TObjectIterator<USoundNodeWave> It; It; ++It)
	{
		if (It->IsIn(Package))
		{
			Waves.AddItem(*It);
		}
	}
	{
		const FPackageSaveProgress Progress(bSilent, "CookingSound");
		for (INT Index = 0; Index < Waves.Num(); ++Index)
		{
			USoundNodeWave* Wave = Waves(Index);
			GWarn->StatusUpdatef(Index, Waves.Num(),
				LocalizeSecure(LocalizeUnrealEd("CookingSoundf"), Index, Waves.Num(), *Wave->GetName()));
			CookSoundNodeWave(Wave);
		}
	}

	if (!GCallbackQuery->Query(CALLBACK_AllowPackageSave, Package))
	{
		return FALSE;
	}

	const FPackageSaveProgress Progress(bSilent, "SavingPackage");
	if (!bSilent)
	{
		GWarn->StatusUpdatef(1, 1, *LocalizeUnrealEd("SavingPackageE"));
	}
	return UObject::SavePackage(Package, NULL, RF_Standalone, Filename, GWarn);
}

void ExportObject(const TCHAR* Cmd, FOutputDevice& Ar)
{
	FName Package = NAME_None;
	UClass* Type;
	UObject* Object;
	TCHAR Filename[256];
	Parse(Cmd, TEXT("PACKAGE="), Package);
	if (ParseObject<UClass>(Cmd, TEXT("TYPE="), Type, ANY_PACKAGE) &&
		Parse(Cmd, TEXT("FILE="), Filename, ARRAY_COUNT(Filename)) &&
		ParseObject(Cmd, TEXT("NAME="), Type, Object, ANY_PACKAGE))
	{
		for (FObjectIterator It; It; ++It)
		{
			It->ClearFlags(RF_TagImp | RF_TagExp);
		}
		if (UExporter* Exporter = UExporter::FindExporter(Object, *FFilename(Filename).GetExtension()))
		{
			Exporter->ParseParms(Cmd);
			UExporter::ExportToFile(Object, Exporter, Filename, FALSE);
		}
	}
	else
	{
		Ar.Log(NAME_ExecWarning, TEXT("Missing file, name, or type"));
	}
}

void RenameObject(const TCHAR* Cmd)
{
	UObject* OldPackage = NULL;
	UObject* OldGroup = NULL;
	UObject* Object = NULL;
	FString NewPackage, NewGroup, NewName;

	ParseObject<UObject>(Cmd, TEXT("OLDPACKAGE="), OldPackage, NULL);
	ParseObject<UObject>(Cmd, TEXT("OLDGROUP="), OldGroup, OldPackage);
	Cast<UPackage>(OldPackage)->SetDirtyFlag(TRUE);
	ParseObject<UObject>(Cmd, TEXT("OLDNAME="), Object, OldGroup ? OldGroup : OldPackage);
	Parse(Cmd, TEXT("NEWPACKAGE="), NewPackage);
	UPackage* Package = UObject::CreatePackage(NULL, *NewPackage);
	Package->SetDirtyFlag(TRUE);
	if (Parse(Cmd, TEXT("NEWGROUP="), NewGroup) && appStricmp(*NewGroup, TEXT("None")) != 0)
	{
		Package = UObject::CreatePackage(Package, *NewGroup);
	}

	Parse(Cmd, TEXT("NEWNAME="), NewName);
	if (Object)
	{
		Object->Rename(*NewName, Package);
		Object->SetFlags(RF_Public | RF_Standalone);
	}
}
}

UBOOL UEditorEngine::Exec_Obj(const TCHAR* Cmd, FOutputDevice& Ar)
{
	if (ParseCommand(&Cmd, TEXT("EXPORT")))
	{
		ExportObject(Cmd, Ar);
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("SavePackage")))
	{
		return SaveContentPackage(Cmd, Ar);
	}
	if (ParseCommand(&Cmd, TEXT("Rename")))
	{
		RenameObject(Cmd);
		return TRUE;
	}
	return FALSE;
}

UBOOL UEditorEngine::SafeExec(const TCHAR* InCmd, FOutputDevice& Ar)
{
	const TCHAR* Cmd = InCmd;
	if (ParseCommand(&Cmd, TEXT("MACRO")) ||
		ParseCommand(&Cmd, TEXT("EXEC")) ||
		!ParseCommand(&Cmd, TEXT("NEW")))
	{
		return FALSE;
	}

	EObjectFlags Flags = RF_Public | RF_Standalone;
	if (!ParseCommand(&Cmd, TEXT("STANDALONE")))
	{
		if (ParseCommand(&Cmd, TEXT("PUBLIC")))
		{
			Flags = RF_Public;
		}
		else if (ParseCommand(&Cmd, TEXT("PRIVATE")))
		{
			Flags = 0;
		}
	}

	const FString ClassName = ParseToken(Cmd, FALSE);
	UClass* Class = FindObject<UClass>(ANY_PACKAGE, *ClassName);
	if (!Class)
	{
		Ar.Logf(NAME_ExecWarning, TEXT("Unrecognized or missing factor class %s"), *ClassName);
		return TRUE;
	}

	FString PackageName = ParentContext ? ParentContext->GetName() : TEXT("");
	FString GroupName, FileName, ObjectName;
	UClass* ContextClass = NULL;
	UObject* Context = NULL;
	Parse(Cmd, TEXT("Package="), PackageName);
	Parse(Cmd, TEXT("Group="), GroupName);
	Parse(Cmd, TEXT("File="), FileName);
	ParseObject<UClass>(Cmd, TEXT("ContextClass="), ContextClass, NULL);
	ParseObject(Cmd, TEXT("Context="), ContextClass, Context, NULL);

	if (!Parse(Cmd, TEXT("Name="), ObjectName) && FileName.Len())
	{
		ObjectName = FileName;
		for (;;)
		{
			INT Separator = ObjectName.InStr(PATH_SEPARATOR);
			if (Separator == INDEX_NONE)
			{
				Separator = ObjectName.InStr(TEXT("/"));
			}
			if (Separator == INDEX_NONE)
			{
				break;
			}
			ObjectName = ObjectName.Mid(Separator + 1);
		}
		const INT Extension = ObjectName.InStr(TEXT("."));
		if (Extension != INDEX_NONE)
		{
			ObjectName = ObjectName.Left(Extension);
		}
	}

	UFactory* Factory = Class->IsChildOf(UFactory::StaticClass()) ? ConstructObject<UFactory>(Class) : NULL;
	UClass* SupportedClass = Factory ? Factory->GetSupportedClass() : Class;
	UObject* NewObject = NULL;
	if (SupportedClass)
	{
		if (GroupName.Len())
		{
			PackageName += TEXT(".");
			PackageName += GroupName;
		}
		NewObject = UFactory::StaticImportObject(
			SupportedClass, CreatePackage(NULL, *PackageName), *ObjectName, Flags,
			*FileName, Context, Factory, Cmd, GWarn);
	}
	if (!NewObject)
	{
		Ar.Logf(NAME_ExecWarning, TEXT("Failed factoring: %s"), InCmd);
	}
	return TRUE;
}

UBOOL UEditorEngine::Map_Rotgrid(const TCHAR* Cmd, FOutputDevice& Ar)
{
	FinishAllSnaps();
	if (GetFROTATOR(Cmd, Constraints.RotGridSize, 1))
	{
		RedrawLevelEditingViewports(TRUE);
	}
	GCallbackEvent->Send(CALLBACK_UpdateUI);
	return TRUE;
}

UBOOL UEditorEngine::Exec_Class(const TCHAR* Cmd, FOutputDevice& Ar)
{
	if (!ParseCommand(&Cmd, TEXT("SPEW")))
	{
		return FALSE;
	}

	const FScopedBusyCursor BusyCursor;
	GWarn->BeginSlowTask(*LocalizeUnrealEd("ExportingScripts"), FALSE);
	UObject* Package = NULL;
	ParseObject(Cmd, TEXT("PACKAGE="), Package, ANY_PACKAGE);
	for (TObjectIterator<UClass> It; It; ++It)
	{
		if (!It->ScriptText || (Package && It->GetOutermost() != Package))
		{
			continue;
		}
		const FString Directory = appGameDir() + TEXT("ExportedScript\\") + It->GetOuter()->GetName() + TEXT("\\Classes\\");
		GFileManager->MakeDirectory(*Directory, TRUE);
		const FString Filename = Directory + It->GetName() + TEXT(".uc");
		UExporter::ExportToFile(*It, NULL, *Filename, FALSE);
	}
	GWarn->EndSlowTask();
	return TRUE;
}
