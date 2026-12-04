#include "EnginePrivate.h"
#if UE3_RETAIL_TD
#include "FConfigCacheIni.h"
#include "UIResourceDataStores.h"
#include "UIString.h"

FLOAT GetDisplayGamma();
void SetDisplayGamma(FLOAT Gamma);
void SaveDisplayGamma();

IMPLEMENT_CLASS(UUIConfigProvider)
IMPLEMENT_CLASS(UUIConfigFileProvider)
IMPLEMENT_CLASS(UUIConfigSectionProvider)
IMPLEMENT_CLASS(UUIDataStore_Strings)
IMPLEMENT_CLASS(UUIDataStore_Color)
IMPLEMENT_CLASS(UUIDataStore_Fonts)
IMPLEMENT_CLASS(UUIDataStore_Gamma)

static_assert(sizeof(UUIConfigProvider) == 0x58);
static_assert(sizeof(UUIConfigFileProvider) == 0x70);
static_assert(offsetof(UUIConfigFileProvider, Sections) == 0x58);
static_assert(offsetof(UUIConfigFileProvider, ConfigFileName) == 0x64);
static_assert(sizeof(UUIConfigSectionProvider) == 0x64);
static_assert(offsetof(UUIConfigSectionProvider, SectionName) == 0x58);
static_assert(sizeof(UUIDataStore_Strings) == 0x84);
static_assert(offsetof(UUIDataStore_Strings, LocFileProviders) == 0x78);
static_assert(sizeof(UUIDataStore_Color) == 0x78);
static_assert(sizeof(UUIDataStore_Fonts) == 0x78);
static_assert(sizeof(UUIDataStore_Gamma) == 0x78);

namespace
{
void AddProviderField(TArray<FUIDataProviderField>& OutFields, const FString& Tag, UUIDataProvider* Provider)
{
	FUIDataProviderField Field{FName(*Tag), DATATYPE_Provider, {}};
	Field.FieldProviders.AddItem(Provider);
	OutFields.AddItem(Field);
}
}

void UUIConfigFileProvider::InitializeSections(const FConfigFile& ConfigFile)
{
	Sections.Empty();
	for (FConfigFile::TConstIterator Section(ConfigFile); Section; ++Section)
	{
		if (UUIConfigSectionProvider* Provider = ConstructObject<UUIConfigSectionProvider>(
			UUIConfigSectionProvider::StaticClass(), this, FName(*Section.Key())))
		{
			Provider->SectionName = Section.Key();
			Sections.AddItem(Provider);
		}
	}
}

UBOOL UUIConfigFileProvider::GetFieldValue(const FString&, FUIProviderFieldValue&, INT)
{
	// A file exposes section providers, not scalar fields of its own.
	return FALSE;
}

void UUIConfigFileProvider::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	OutFields.Empty();
	for (INT Index = 0; Index < Sections.Num(); ++Index)
	{
		UUIConfigSectionProvider* Section = Sections(Index);
		AddProviderField(OutFields, Section->SectionName, Section);
	}
	Super::GetSupportedDataFields(OutFields);
}

const FConfigSection* UUIConfigSectionProvider::FindSection() const
{
	const UUIConfigFileProvider* File = GetOuterUUIConfigFileProvider();
	if (!SectionName.Len() || !File->ConfigFileName.Len())
	{
		return NULL;
	}

	const FConfigFile* ConfigFile = GConfig->FindConfigFile(*File->ConfigFileName);
	return ConfigFile ? ConfigFile->Find(SectionName) : NULL;
}

UBOOL UUIConfigSectionProvider::GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT)
{
	const FConfigSection* Section = FindSection();
	if (!Section)
	{
		return FALSE;
	}

	const FName FieldTag(*FieldName);
	if (const FString* Value = Section->Find(FieldTag))
	{
		FieldValue.PropertyTag = FieldTag;
		FieldValue.StringValue = *Value;
		return TRUE;
	}
	return FALSE;
}

void UUIConfigSectionProvider::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	OutFields.Empty();
	if (const FConfigSection* Section = FindSection())
	{
		TLookupMap<FName> Keys;
		Section->GetKeys(Keys);
		for (INT Index = 0; Index < Keys.Num(); ++Index)
		{
			const FName Key = Keys(Index);
			const BYTE Type = Section->Num(Key) < 2 ? DATATYPE_Property : DATATYPE_Collection;
			OutFields.AddItem(FUIDataProviderField{Key, Type, {}});
		}
	}
	Super::GetSupportedDataFields(OutFields);
}

void UUIDataStore_Strings::AddLocalizationFileProvider(const FFilename& Filename)
{
	if (const FConfigFile* ConfigFile = GConfig->Find(*Filename, FALSE))
	{
		UUIConfigFileProvider* Provider = ConstructObject<UUIConfigFileProvider>(
			UUIConfigFileProvider::StaticClass(), this, FName(*Filename.GetBaseFilename()));
		Provider->ConfigFileName = Filename;
		Provider->InitializeSections(*ConfigFile);
		LocFileProviders.AddUniqueItem(Provider);
	}
}

void UUIDataStore_Strings::InitializeDataStore()
{
	// The packaged game resolves strings through Localize, not the editor's enumerable provider tree.
	if (!GSys || !GIsStarted || !GConfig || GIsGame)
	{
		return;
	}

	const TCHAR* Language = UObject::GetLanguage();
	if (GUseSeekFreeLoading)
	{
		TArray<FFilename> ConfigFilenames;
		GConfig->GetConfigFilenames(ConfigFilenames);
		for (INT Pass = 0; Pass != 2; ++Pass)
		{
			UBOOL bFoundLanguageFiles = FALSE;
			for (INT Index = 0; Index < ConfigFilenames.Num(); ++Index)
			{
				const FFilename& Filename = ConfigFilenames(Index);
				if (appStricmp(*Filename.GetExtension(), Language) == 0)
				{
					AddLocalizationFileProvider(Filename);
					bFoundLanguageFiles = TRUE;
				}
			}
			if (bFoundLanguageFiles)
			{
				break;
			}
			Language = TEXT("INT");
		}
		return;
	}

	for (INT Index = 0; Index < GSys->LocalizationPaths.Num(); ++Index)
	{
		const FString Directory = GSys->LocalizationPaths(Index) + PATH_SEPARATOR + Language;
		const FString Pattern = Directory + PATH_SEPARATOR TEXT("*.") + Language;
		TArray<FString> Files;
		GFileManager->FindFiles(Files, *Pattern, TRUE, FALSE);
		for (INT FileIndex = 0; FileIndex < Files.Num(); ++FileIndex)
		{
			AddLocalizationFileProvider(FFilename(Directory + PATH_SEPARATOR + Files(FileIndex)));
		}
	}
}

UBOOL UUIDataStore_Strings::GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT)
{
	TArray<FString> Parts;
	FieldName.ParseIntoArray(&Parts, TEXT("."), TRUE);
	if (Parts.Num() < 3)
	{
		return FALSE;
	}

	FieldValue.PropertyType = DATATYPE_Property;
	FieldValue.StringValue = Localize(*Parts(1), *Parts(2), *Parts(0), NULL, FALSE);
	return FieldValue.StringValue.Left(2) != TEXT("<?");
}

void UUIDataStore_Strings::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	OutFields.Empty();
	for (INT Index = 0; Index < LocFileProviders.Num(); ++Index)
	{
		UUIConfigFileProvider* File = LocFileProviders(Index);
		AddProviderField(OutFields, FFilename(File->ConfigFileName).GetBaseFilename(), File);
	}
	Super::GetSupportedDataFields(OutFields);
}

UBOOL UUIDataStore_Strings::GetDataStoreValue(const FString& FieldReference, FUIProviderFieldValue& OutValue)
{
	return GetFieldValue(FieldReference, OutValue, INDEX_NONE);
}

FString UUIDataStore_Strings::GenerateFillerData(const FString&)
{
	return TEXT("The quick brown fox jumped over the lazy black dog.");
}

UBOOL UUIDataStore_Strings::ParseDataStoreReference(const FString& FieldReference, UUIDataProvider*& OutProvider,
	FString& OutFieldName, INT&)
{
	OutProvider = this;
	OutFieldName = FieldReference;
	return TRUE;
}

UBOOL UUIDataStore_Color::GetDataStoreValue(const FString&, FUIProviderFieldValue&)
{
	// String parsing falls through to ApplyStringStyle instead of producing a value.
	return FALSE;
}

UBOOL UUIDataStore_Color::ApplyStringStyle(const FString& Field, FUIStringNodeModifier& Modifier)
{
	FLinearColor& Color = Modifier.CurrentStyle.TextColor;
	FLOAT Component = 0.f;
	if (Parse(*Field, TEXT("R="), Component))
	{
		Color.R = Component;
	}
	if (Parse(*Field, TEXT("G="), Component))
	{
		Color.G = Component;
	}
	if (Parse(*Field, TEXT("B="), Component))
	{
		Color.B = Component;
	}
	if (Parse(*Field, TEXT("A="), Component))
	{
		Color.A = Component;
	}
	return TRUE;
}

UBOOL UUIDataStore_Fonts::GetDataStoreValue(const FString&, FUIProviderFieldValue&)
{
	return FALSE;
}

UBOOL UUIDataStore_Fonts::ApplyStringStyle(const FString& Field, FUIStringNodeModifier& Modifier)
{
	if (!Field.Len())
	{
		return FALSE;
	}
	if (Field == TEXT("/"))
	{
		Modifier.PopFont();
	}
	else
	{
		Modifier.PushFont(LoadObject<UFont>(NULL, *Field, NULL, LOAD_None, NULL));
	}
	return TRUE;
}

void UUIDataStore_Fonts::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	OutFields.Empty();
	for (TObjectIterator<UFont> Font; Font; ++Font)
	{
		OutFields.AddItem(FUIDataProviderField{FName(*Font->GetPathName()), DATATYPE_Property, {}});
	}
	Super::GetSupportedDataFields(OutFields);
}

UBOOL UUIDataStore_Gamma::GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT)
{
	if (FName(*FieldName) != FName(TEXT("Gamma")))
	{
		return FALSE;
	}

	FieldValue.PropertyType = DATATYPE_Property;
	FieldValue.StringValue = FString::Printf(TEXT("%f"), GetDisplayGamma());
	return TRUE;
}

UBOOL UUIDataStore_Gamma::SetFieldValue(const FString& FieldName, const FUIProviderFieldValue& FieldValue, INT)
{
	if (FName(*FieldName) != FName(TEXT("Gamma")))
	{
		return FALSE;
	}

	SetDisplayGamma(appAtof(*FieldValue.StringValue));
	return TRUE;
}

void UUIDataStore_Gamma::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	OutFields.Empty();
	OutFields.AddItem(FUIDataProviderField{FName(TEXT("Gamma")), DATATYPE_Property, {}});
}

void UUIDataStore_Gamma::OnCommit()
{
	SaveDisplayGamma();
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIConfigProvider() { return UUIConfigProvider::StaticClass(); }
UClass* StaticClassUIConfigFileProvider() { return UUIConfigFileProvider::StaticClass(); }
UClass* StaticClassUIConfigSectionProvider() { return UUIConfigSectionProvider::StaticClass(); }
UClass* StaticClassUIDataStore_Strings() { return UUIDataStore_Strings::StaticClass(); }
UClass* StaticClassUIDataStore_Color() { return UUIDataStore_Color::StaticClass(); }
UClass* StaticClassUIDataStore_Fonts() { return UUIDataStore_Fonts::StaticClass(); }
UClass* StaticClassUIDataStore_Gamma() { return UUIDataStore_Gamma::StaticClass(); }
}
#endif
