#pragma once

struct FUIInputActionAlias
{
	FName InputAliasName;
	TArrayNoInit<FRawInputKeyEventData> LinkedInputKeys;
};

struct FUIInputAliasValue
{
	BYTE ModifierFlagMask;
	FName InputAliasName;
};

struct FUIInputAliasMap
{
	TMultiMap<FName, FUIInputAliasValue> InputAliasLookupTable;
};

struct FUIInputAliasStateMap
{
	FStringNoInit StateClassName;
	UClass* State;
	TArrayNoInit<FUIInputActionAlias> StateInputAliases;
};

struct FUIInputAliasClassMap
{
	FStringNoInit WidgetClassName;
	UClass* WidgetClass;
	TArrayNoInit<FUIInputAliasStateMap> WidgetStates;
	TMap<UClass*, FUIInputAliasMap> StateLookupTable;
	TMap<UClass*, TArray<FUIInputAliasStateMap*>> StateReverseLookupTable;
};

class UUIInputConfiguration;
