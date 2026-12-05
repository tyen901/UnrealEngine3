#pragma once

#include "UIObject.h"

#if UE3_RETAIL_TD
#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIPrefabInstance : public UUIObject
{
public:
	UUIPrefab* SourcePrefab;
	INT PrefabInstanceVersion;
	TMap<UObject*, UObject*> ArchetypeToInstanceMap;
	INT PI_PackageVersion;
	INT PI_LicenseePackageVersion;
	INT PI_DataOffset;
	TArrayNoInit<BYTE> PI_Bytes;
	TArrayNoInit<UObject*> PI_CompleteObjects;
	TArrayNoInit<UObject*> PI_ReferencedObjects;
	TArrayNoInit<FString> PI_SavedNames;
	TMap<UObject*, INT> PI_ObjectMap;

	void Serialize(FArchive& Ar) override;
	void AddReferencedObjects(TArray<UObject*>& Objects) override;
	void NotifyRemovedChild(UUIScreenObject* WidgetOwner, UUIObject* OldChild,
		const TArray<UUIObject*>* ExclusionSet) override;
	void SavePrefabDifferences();
	void UpdatePrefabInstance();
	void DetachFromSourcePrefab();
	DECLARE_FUNCTION(execDetachFromSourcePrefab);

	DECLARE_CLASS(UUIPrefabInstance, UUIObject, 0, Engine)
};
#endif
