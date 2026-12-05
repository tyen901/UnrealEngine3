/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "UIStyleData.h"

class UUIStyle : public UUIRoot
{
public:
	const TMap<UObject*,UUIStyle_Data*>& GetStyleStateData() const { return StateDataMap; }

	FGuid StyleID;
	FName StyleTag;
	FStringNoInit StyleName;
	FStringNoInit StyleGroupName;
	UClass* StyleDataClass;

	UUIStyle_Data* GetStyleForState(UObject* StateObject) const;
	UUIStyle_Data* GetStyleForStateByClass(UClass* StateClass) const;
	UUIStyle_Data* eventGetDefaultStyle();
	FString GetDisplayName() const;
	void ResolveExternalReferences(UUISkin* Skin);
	UUIStyle_Data* AddNewStyleData(UObject* StateObject, UUIStyle_Data* Template=NULL);
	UBOOL IsDirty(UObject* StateObject=NULL) const;

	void Serialize(FArchive& Ar) override;
	void PostLoad() override;
	void AddReferencedObjects(TArray<UObject*>& Objects) override;
	UBOOL GetNativePropertyValues(TMap<FString,FString>& Values,DWORD ExportFlags=0) const override;

	DECLARE_FUNCTION(execGetStyleForState)
	{
		P_GET_OBJECT(UObject,StateObject);
		P_FINISH;
		*(UUIStyle_Data**)Result = GetStyleForState(StateObject);
	}
	DECLARE_FUNCTION(execGetStyleForStateByClass)
	{
		P_GET_OBJECT(UClass,StateClass);
		P_FINISH;
		*(UUIStyle_Data**)Result = GetStyleForStateByClass(StateClass);
	}

	DECLARE_CLASS(UUIStyle,UUIRoot,0,Engine)
	NO_DEFAULT_CONSTRUCTOR(UUIStyle)
	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }

private:
	TMap<UObject*,UUIStyle_Data*> StateDataMap;
};

struct FStyleDataReference
{
	UUIStyle* OwnerStyle;
	FGuid SourceStyleID;
	UUIStyle* SourceStyle;
	UObject* SourceState;
	UUIStyle_Data* CustomStyleData;

	UUIStyle_Data* GetStyleData() const;
	UBOOL IsDirty() const;
	UBOOL Matches(const FStyleDataReference& Other) const;
};

class UUIStyle_Combo : public UUIStyle_Data
{
public:
	FStyleDataReference ImageStyle;
	FStyleDataReference TextStyle;

	void Created(UUIState* State) override;
	void ResolveExternalReferences(UUISkin* Skin) override;
	void ValidateStyleData() override;
	UBOOL IsDirty() const override;
	void SetDirtiness(UBOOL bNewDirty) override;
	UBOOL MatchesStyleData(UUIStyle_Data* Other) const override;
	UBOOL ReferencesStyle(const UUIStyle* Style) const override;
	void PostLoad() override;

	DECLARE_CLASS(UUIStyle_Combo,UUIStyle_Data,0,Engine)
	NO_DEFAULT_CONSTRUCTOR(UUIStyle_Combo)
	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }
};
