#include "EnginePrivate.h"
#if UE3_RETAIL_TD
#include "UISettingsStores.h"
#include "UnCoreNative.h"

IMPLEMENT_CLASS(UUIDataStore_SessionSettings)
IMPLEMENT_CLASS(UUIDataStore_PlayerSettings)
IMPLEMENT_CLASS(UUISettingsProvider)
IMPLEMENT_CLASS(UPlayerSettingsProvider)
IMPLEMENT_CLASS(USessionSettingsProvider)

static_assert(sizeof(UUIDataStore_SessionSettings) == 0x9c);
static_assert(offsetof(UUIDataStore_SessionSettings, SessionSettingsProviderClassNames) == 0x78);
static_assert(offsetof(UUIDataStore_SessionSettings, SessionSettingsProviderClasses) == 0x84);
static_assert(offsetof(UUIDataStore_SessionSettings, SessionSettings) == 0x90);
static_assert(sizeof(UUIDataStore_PlayerSettings) == 0xa0);
static_assert(offsetof(UUIDataStore_PlayerSettings, PlayerSettingsProviderClassNames) == 0x78);
static_assert(offsetof(UUIDataStore_PlayerSettings, PlayerSettingsProviderClasses) == 0x84);
static_assert(offsetof(UUIDataStore_PlayerSettings, PlayerSettings) == 0x90);
static_assert(offsetof(UUIDataStore_PlayerSettings, PlayerIndex) == 0x9c);
static_assert(sizeof(UUISettingsProvider) == 0x6c);
static_assert(offsetof(UUISettingsProvider, ProviderTag) == 0x64);
static_assert(sizeof(UPlayerSettingsProvider) == 0x6c);
static_assert(sizeof(USessionSettingsProvider) == 0x78);
static_assert(offsetof(USessionSettingsProvider, ProviderClientClass) == 0x6c);
static_assert(offsetof(USessionSettingsProvider, ProviderClientMetaClass) == 0x70);
static_assert(offsetof(USessionSettingsProvider, ProviderClient) == 0x74);

namespace
{
template<typename ProviderType>
void LoadSettingsProviderClasses(const TArray<FString>& ClassNames, TArray<UClass*>& OutClasses)
{
	for (INT Index = 0; Index < ClassNames.Num(); ++Index)
	{
		if (UClass* Class = LoadClass<ProviderType>(NULL, *ClassNames(Index), NULL, LOAD_None, NULL))
		{
			OutClasses.AddUniqueItem(Class);
		}
	}
}

template<typename ProviderType>
void GetSettingsProviderFields(const TArray<UClass*>& Classes,
	const TArray<ProviderType*>& Providers, TArray<FUIDataProviderField>& OutFields)
{
	OutFields.Empty();
	const auto AppendField = [&](ProviderType* Provider)
	{
		FUIDataProviderField Field{Provider->ProviderTag, DATATYPE_Provider, {}};
		Field.FieldProviders.AddItem(Provider);
		OutFields.AddItem(Field);
	};

	if (GIsEditor && !GIsGame)
	{
		for (INT Index = 0; Index < Classes.Num(); ++Index)
		{
			AppendField(static_cast<ProviderType*>(Classes(Index)->GetDefaultObject(FALSE)));
		}
	}
	else
	{
		for (INT Index = 0; Index < Providers.Num(); ++Index)
		{
			AppendField(Providers(Index));
		}
	}
}

void AccumulateDataBoundProperties(UClass* SourceClass, TArray<UProperty*>& OutProperties)
{
	if (SourceClass != NULL)
	{
		for (UProperty* Property = SourceClass->PropertyLink; Property; Property = Property->PropertyLinkNext)
		{
			if (Property->HasAnyPropertyFlags(CPF_DataBinding))
			{
				OutProperties.AddUniqueItem(Property);
			}
		}
	}
}

struct FSettingsPropertyNameOrder
{
	static INT Compare(const UProperty* A, const UProperty* B)
	{
		return appStricmp(*A->GetName(), *B->GetName());
	}
};
}

void UUIDataStore_SessionSettings::InitializeDataStore()
{
	LoadSettingsProviderClasses<USessionSettingsProvider>(SessionSettingsProviderClassNames, SessionSettingsProviderClasses);
	if (GIsGame)
	{
		for (INT Index = 0; Index < SessionSettingsProviderClasses.Num(); ++Index)
		{
			if (USessionSettingsProvider* Provider = ConstructObject<USessionSettingsProvider>(
				SessionSettingsProviderClasses(Index), this))
			{
				SessionSettings.AddItem(Provider);
			}
		}
	}
}

void UUIDataStore_SessionSettings::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	GetSettingsProviderFields<USessionSettingsProvider>(SessionSettingsProviderClasses, SessionSettings, OutFields);
	Super::GetSupportedDataFields(OutFields);
}

void UUIDataStore_PlayerSettings::InitializeDataStore()
{
	LoadSettingsProviderClasses<UPlayerSettingsProvider>(PlayerSettingsProviderClassNames, PlayerSettingsProviderClasses);
}

void UUIDataStore_PlayerSettings::OnRegister(ULocalPlayer* PlayerOwner)
{
	if (GEngine != NULL && PlayerOwner != NULL)
	{
		PlayerIndex = GEngine->GamePlayers.FindItemIndex(PlayerOwner);
		if (GIsGame)
		{
			for (INT Index = 0; Index < PlayerSettingsProviderClasses.Num(); ++Index)
			{
				if (UPlayerSettingsProvider* Provider = ConstructObject<UPlayerSettingsProvider>(
					PlayerSettingsProviderClasses(Index), this))
				{
					PlayerSettings.AddItem(Provider);
					Provider->OnRegister(PlayerOwner);
				}
			}
		}
	}
	Super::OnRegister(PlayerOwner);
}

void UUIDataStore_PlayerSettings::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	GetSettingsProviderFields<UPlayerSettingsProvider>(PlayerSettingsProviderClasses, PlayerSettings, OutFields);
	Super::GetSupportedDataFields(OutFields);
}

ULocalPlayer* UUIDataStore_PlayerSettings::GetPlayerOwner() const
{
	return GEngine != NULL && GEngine->GamePlayers.IsValidIndex(PlayerIndex)
		? GEngine->GamePlayers(PlayerIndex) : NULL;
}

DECLARE_FUNCTION(UUIDataStore_PlayerSettings::execGetPlayerOwner)
{
	P_FINISH;
	*static_cast<ULocalPlayer**>(Result) = GetPlayerOwner();
}

void UPlayerSettingsProvider::OnRegister(ULocalPlayer* Player)
{
	static const FName EventName(TEXT("OnRegister"));
	ProcessEvent(FindFunctionChecked(EventName), &Player);
}

void UPlayerSettingsProvider::OnUnregister()
{
	static const FName EventName(TEXT("OnUnregister"));
	ProcessEvent(FindFunctionChecked(EventName), NULL);
}

UBOOL USessionSettingsProvider::CanUseProviderClientClass(UClass* Candidate) const
{
	return Candidate != NULL && ProviderClientMetaClass != NULL
		&& Candidate->IsChildOf(ProviderClientMetaClass) && Candidate->ImplementsInterface(ProviderClientClass);
}

UBOOL USessionSettingsProvider::IsValidDataSourceClass(UClass* Candidate)
{
	struct FValidationParameters
	{
		UClass* DataSourceClass;
		UBOOL ReturnValue;
	};
	static const FName EventName(TEXT("IsValidDataSourceClass"));
	FValidationParameters Params{Candidate, FALSE};
	ProcessEvent(FindFunctionChecked(EventName), &Params);
	return Params.ReturnValue;
}

UBOOL USessionSettingsProvider::BindProviderClient(UClass* DataSourceClass)
{
	if (!CanUseProviderClientClass(DataSourceClass))
	{
		return FALSE;
	}
	ProviderClient = DataSourceClass;
	static const FName EventName(TEXT("ProviderClientBound"));
	ProcessEvent(FindFunctionChecked(EventName), &DataSourceClass);
	return TRUE;
}

UBOOL USessionSettingsProvider::UnbindProviderClient()
{
	if (ProviderClient != NULL)
	{
		UClass* PreviousClass = ProviderClient;
		ProviderClient = NULL;
		static const FName EventName(TEXT("ProviderClientUnbound"));
		ProcessEvent(FindFunctionChecked(EventName), &PreviousClass);
	}
	return TRUE;
}

void USessionSettingsProvider::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	TArray<UProperty*> SeenProperties;
	if (GIsGame)
	{
		AccumulateDataBoundProperties(ProviderClient ? ProviderClient : ProviderClientMetaClass, SeenProperties);
	}
	else if (GIsEditor)
	{
		for (TObjectIterator<UClass> Candidate; Candidate; ++Candidate)
		{
			UClass* ClientClass = *Candidate;
			if (CanUseProviderClientClass(ClientClass) && IsValidDataSourceClass(ClientClass))
			{
				AccumulateDataBoundProperties(ClientClass, SeenProperties);
			}
		}
	}

	if (SeenProperties.Num() > 1)
	{
		Sort<UProperty*, FSettingsPropertyNameOrder>(SeenProperties.GetData(), SeenProperties.Num());
	}
	for (INT Index = 0; Index < SeenProperties.Num(); ++Index)
	{
		OutFields.AddItem(FUIDataProviderField{SeenProperties(Index)->GetFName(), DATATYPE_Property, {}});
	}
}

DECLARE_FUNCTION(USessionSettingsProvider::execBindProviderClient)
{
	P_GET_OBJECT(UClass,DataSourceClass);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = BindProviderClient(DataSourceClass);
}

DECLARE_FUNCTION(USessionSettingsProvider::execUnbindProviderClient)
{
	P_FINISH;
	*static_cast<UBOOL*>(Result) = UnbindProviderClient();
}

namespace
{
const Native* FindSessionSettingsProviderNative(const TCHAR* Name)
{
	static const Native Bind = static_cast<Native>(&USessionSettingsProvider::execBindProviderClient);
	static const Native Unbind = static_cast<Native>(&USessionSettingsProvider::execUnbindProviderClient);
	if (appStrcmp(Name, TEXT("intUSessionSettingsProviderexecUnbindProviderClient")) == 0)
		return &Unbind;
	if (appStrcmp(Name, TEXT("intUSessionSettingsProviderexecBindProviderClient")) == 0)
		return &Bind;
	return NULL;
}

const Native* FindPlayerSettingsStoreNative(const TCHAR* Name)
{
	static const Native GetOwner = static_cast<Native>(&UUIDataStore_PlayerSettings::execGetPlayerOwner);
	return appStrcmp(Name, TEXT("intUUIDataStore_PlayerSettingsexecGetPlayerOwner")) == 0 ? &GetOwner : NULL;
}
}

void InitializeRetailSessionSettingsProviderRegistrant(INT& Lookup)
{
	USessionSettingsProvider::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSessionSettingsProviderNative);
}

void InitializeRetailUIDataStore_PlayerSettingsRegistrant(INT& Lookup)
{
	UUIDataStore_PlayerSettings::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindPlayerSettingsStoreNative);
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIDataStore_SessionSettings() { return UUIDataStore_SessionSettings::StaticClass(); }
UClass* StaticClassUISettingsProvider() { return UUISettingsProvider::StaticClass(); }
UClass* StaticClassPlayerSettingsProvider() { return UPlayerSettingsProvider::StaticClass(); }
}
#endif
