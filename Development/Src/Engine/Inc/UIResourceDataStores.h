#pragma once

#if UE3_RETAIL_TD
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class FConfigFile;
class FConfigSection;
class UUIConfigSectionProvider;

class UUIConfigProvider : public UUIDataProvider
{
public:
	DECLARE_ABSTRACT_CLASS(UUIConfigProvider, UUIDataProvider, CLASS_Transient, Engine)
};

class UUIConfigFileProvider : public UUIConfigProvider
{
public:
	TArrayNoInit<UUIConfigSectionProvider*> Sections;
	FStringNoInit ConfigFileName;

	void InitializeSections(const FConfigFile& ConfigFile);
	UBOOL GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT ArrayIndex) override;
	void GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields) override;

	DECLARE_CLASS(UUIConfigFileProvider, UUIConfigProvider, CLASS_Transient, Engine)
};

class UUIConfigSectionProvider : public UUIConfigProvider
{
public:
	FStringNoInit SectionName;

	UBOOL GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT ArrayIndex) override;
	void GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields) override;

	DECLARE_CLASS(UUIConfigSectionProvider, UUIConfigProvider, CLASS_Transient, Engine)
	DECLARE_WITHIN(UUIConfigFileProvider)

private:
	const FConfigSection* FindSection() const;
};

class UUIDataStore_Strings : public UUIDataStore
{
public:
	TArrayNoInit<UUIConfigFileProvider*> LocFileProviders;

	void InitializeDataStore() override;
	UBOOL GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue,
		INT ArrayIndex = INDEX_NONE) override;
	void GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields) override;
	UBOOL GetDataStoreValue(const FString& FieldReference, FUIProviderFieldValue& OutValue) override;
	FString GenerateFillerData(const FString& Field) override;
	UBOOL ParseDataStoreReference(const FString& FieldReference, UUIDataProvider*& OutProvider,
		FString& OutFieldName, INT& OutArrayIndex) override;

	DECLARE_CLASS(UUIDataStore_Strings, UUIDataStore, CLASS_Transient, Engine)

private:
	void AddLocalizationFileProvider(const FFilename& Filename);
};

class UUIDataStore_Color : public UUIDataStore
{
public:
	UBOOL GetDataStoreValue(const FString& FieldReference, FUIProviderFieldValue& OutValue) override;
	UBOOL ApplyStringStyle(const FString& Field, FUIStringNodeModifier& Modifier) override;

	DECLARE_CLASS(UUIDataStore_Color, UUIDataStore, CLASS_Transient, Engine)
};

class UUIDataStore_Gamma : public UUIDataStore
{
public:
	UBOOL GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT ArrayIndex) override;
	UBOOL SetFieldValue(const FString& FieldName, const FUIProviderFieldValue& FieldValue, INT ArrayIndex) override;
	void GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields) override;
	void OnCommit() override;

	DECLARE_CLASS(UUIDataStore_Gamma, UUIDataStore, CLASS_Transient, Engine)
	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }
};
#endif
