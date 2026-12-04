#pragma once

#if UE3_RETAIL_TD
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UPlayerSettingsProvider;
class USessionSettingsProvider;

class UUIDataStore_SessionSettings : public UUIDataStore_Settings
{
public:
	TArrayNoInit<FString> SessionSettingsProviderClassNames;
	TArrayNoInit<UClass*> SessionSettingsProviderClasses;
	TArrayNoInit<USessionSettingsProvider*> SessionSettings;

	void InitializeDataStore() override;
	void GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields) override;

	DECLARE_CLASS(UUIDataStore_SessionSettings, UUIDataStore_Settings, CLASS_Transient | CLASS_Config, Engine)
	static const TCHAR* StaticConfigName() { return TEXT("Game"); }
};

class UUIDataStore_PlayerSettings : public UUIDataStore_Settings
{
public:
	TArrayNoInit<FString> PlayerSettingsProviderClassNames;
	TArrayNoInit<UClass*> PlayerSettingsProviderClasses;
	TArrayNoInit<UPlayerSettingsProvider*> PlayerSettings;
	INT PlayerIndex;

	void InitializeDataStore() override;
	void OnRegister(ULocalPlayer* PlayerOwner) override;
	void GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields) override;
	ULocalPlayer* GetPlayerOwner() const;
	DECLARE_FUNCTION(execGetPlayerOwner);

	DECLARE_CLASS(UUIDataStore_PlayerSettings, UUIDataStore_Settings, CLASS_Transient | CLASS_Config, Engine)
	static const TCHAR* StaticConfigName() { return TEXT("Game"); }
};

class UUISettingsProvider : public UUIPropertyDataProvider
{
public:
	FName ProviderTag;

	DECLARE_ABSTRACT_CLASS(UUISettingsProvider, UUIPropertyDataProvider, CLASS_Transient, Engine)
};

class UPlayerSettingsProvider : public UUISettingsProvider
{
public:
	virtual void OnRegister(ULocalPlayer* Player);
	virtual void OnUnregister();

	DECLARE_ABSTRACT_CLASS(UPlayerSettingsProvider, UUISettingsProvider, CLASS_Transient, Engine)
	DECLARE_WITHIN(UUIDataStore_PlayerSettings)
};

class USessionSettingsProvider : public UUISettingsProvider
{
public:
	UClass* ProviderClientClass;
	UClass* ProviderClientMetaClass;
	UClass* ProviderClient;

	void GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields) override;
	UBOOL BindProviderClient(UClass* DataSourceClass);
	UBOOL UnbindProviderClient();
	DECLARE_FUNCTION(execBindProviderClient);
	DECLARE_FUNCTION(execUnbindProviderClient);

	DECLARE_ABSTRACT_CLASS(USessionSettingsProvider, UUISettingsProvider, CLASS_Transient, Engine)
	DECLARE_WITHIN(UUIDataStore_SessionSettings)

private:
	UBOOL CanUseProviderClientClass(UClass* Candidate) const;
	UBOOL IsValidDataSourceClass(UClass* Candidate);
};
#endif
