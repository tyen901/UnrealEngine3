/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

#include "CorePrivate.h"

static FString GetCommandletName(UCommandlet* Commandlet)
{
	const INT PrefixLength = appStrlen(TEXT("Default__"));
	FString Name(*Commandlet->GetName() + PrefixLength);
	const INT SuffixIndex = Name.InStr(TEXT("Commandlet"));
	if (SuffixIndex != INDEX_NONE)
	{
		Name = Name.Left(SuffixIndex);
	}
	FString QualifiedName = Commandlet->GetOutermost()->GetName();
	QualifiedName += TEXT(".");
	QualifiedName += Name;
	return QualifiedName;
}

static UClass* FindCommandletClass(const TCHAR* Name)
{
	UClass* Class = FindObject<UClass>(ANY_PACKAGE, Name, FALSE);
	return Class && Class->IsChildOf(UCommandlet::StaticClass()) ? Class : NULL;
}

static UClass* FindCommandletByName(const TCHAR* Name)
{
	UClass* Class = FindCommandletClass(Name);
	const FString FullName = FString(Name) + TEXT("Commandlet");
	if (!Class)
	{
		Class = FindCommandletClass(*FullName);
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		if (!Class)
		{
			warnf(TEXT("Failed to load commandlet %s"), Name);
		}
#endif
	}
	return Class;
}

static void LoadCommandletPackages()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	const TCHAR* EditorEngineSection = TEXT("Editor.EditorEngine");
#else
	const TCHAR* EditorEngineSection = TEXT("UnrealEd.EditorEngine");
#endif
	FConfigSection* Section = GConfig->GetSectionPrivate(EditorEngineSection, FALSE, TRUE, GEngineIni);
	if (Section)
	{
		TArray<FString> PackageNames;
		Section->MultiFind(FName(TEXT("EditPackages")), PackageNames);
		for (INT Index = 0; Index < PackageNames.Num(); ++Index)
		{
			UPackage* Package = UObject::LoadPackage(NULL, *PackageNames(Index), LOAD_NoWarn | LOAD_Quiet);
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
			(void)Package;
#else
			if (!Package)
			{
				warnf(TEXT("Error loading package %s"), *PackageNames(Index));
			}
#endif
		}
	}
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	else
	{
		warnf(TEXT("Error finding the code packages"));
	}
#endif
}

static void ListAllCommandlets()
{
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	warnf(TEXT("%-40s    %s"), TEXT("Commandlet"), TEXT("Description"));
	warnf(TEXT("--------------------------------------------------------------------------------"));
#endif
	for (TObjectIterator<UClass> It; It; ++It)
	{
		UCommandlet* Commandlet = Cast<UCommandlet>(It->GetDefaultObject());
		if (Commandlet && !It->HasAnyClassFlags(CLASS_Abstract))
		{
			const FString Name = GetCommandletName(Commandlet);
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
			(void)Name;
#else
			warnf(TEXT("%-40s - %s"), *Name, *Commandlet->HelpDescription);
#endif
		}
	}
}

static void ShowCommandletHelp(UCommandlet* Commandlet)
{
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	warnf(TEXT("Name:\t\t%s"), *GetCommandletName(Commandlet));
	warnf(TEXT("Description:\t%s"), *Commandlet->HelpDescription);
	warnf(TEXT("Usage:\t\t%s"), *Commandlet->HelpUsage);
	warnf(TEXT("Options:"));
	for (INT Index = 0; Index < Commandlet->HelpParamNames.Num(); ++Index)
	{
		warnf(TEXT("\t%-20s - %s"), *Commandlet->HelpParamNames(Index),
			Commandlet->HelpParamDescriptions.IsValidIndex(Index) ? *Commandlet->HelpParamDescriptions(Index) : TEXT(""));
	}
#endif
	if (Commandlet->HelpWebLink.Len() > 0 &&
		appMsgf(AMT_YesNo, TEXT("This commandlet has help information online. Do you wish to view it?")))
	{
		appLaunchURL(*Commandlet->HelpWebLink);
	}
}

INT UHelpCommandlet::Main(const FString& CmdLine)
{
	TArray<FString> Params;
	TArray<FString> Switches;
	ParseCommandLine(*CmdLine, Params, Switches);
	if (!Params.Num())
	{
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		warnf(TEXT("\r\nUsage:\r\n\r\n%s"), *HelpUsage);
#endif
		return 0;
	}

	LoadCommandletPackages();
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	warnf(TEXT(""));
#endif
	if (Params.Num() == 1)
	{
		if (appStricmp(TEXT("list"), *Params(0)) == 0)
		{
			ListAllCommandlets();
		}
		else if (UClass* Class = FindCommandletByName(*Params(0)))
		{
			ShowCommandletHelp(Class->GetDefaultObject<UCommandlet>());
		}
	}
	else if (UClass* Class = FindCommandletByName(*Params(1)))
	{
		UCommandlet* Commandlet = Class->GetDefaultObject<UCommandlet>();
		if (Commandlet->HelpWebLink.Len() > 0)
		{
			appLaunchURL(*Commandlet->HelpWebLink);
		}
	}
	return 0;
}
IMPLEMENT_CLASS(UHelpCommandlet);
