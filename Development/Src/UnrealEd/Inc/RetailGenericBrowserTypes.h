#pragma once

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class wxMenu;
class UGenericBrowserType;

#pragma pack(push, 4)
struct FGenericBrowserTypeInfo
{
	typedef UBOOL (*FSupportCallback)(UObject*);

	UClass* Class;
	FColor BorderColor;
	QWORD RequiredFlags;
	wxMenu* ContextMenu;
	UGenericBrowserType* BrowserType;
	FSupportCallback IsSupportedCallback;

	FGenericBrowserTypeInfo(UClass* InClass, FColor InColor, UGenericBrowserType* InBrowserType,
		QWORD InFlags = 0, wxMenu* InMenu = NULL, FSupportCallback InCallback = NULL)
		: Class(InClass), BorderColor(InColor), RequiredFlags(InFlags), ContextMenu(InMenu),
		  BrowserType(InBrowserType), IsSupportedCallback(InCallback)
	{
	}

	UBOOL Supports(UObject* Object) const;
};

class UGenericBrowserType : public UObject
{
	DECLARE_ABSTRACT_CLASS(UGenericBrowserType,UObject,0,UnrealEd)
	FStringNoInit Description;
	TArrayNoInit<FGenericBrowserTypeInfo> SupportInfo;
	FColor BorderColor;

	UBOOL Supports(UObject* Object) const;
	FColor GetBorderColor(UObject* Object) const;

	virtual void Init() {}
	virtual UBOOL ShowObjectEditor();
	virtual UBOOL ShowObjectEditor(UObject* Object);
	virtual UBOOL ShowObjectProperties(const TArray<UObject*>& Objects);
	virtual UBOOL ShowObjectProperties(UObject* Object);
	virtual void InvokeCustomCommand(INT, TArray<UObject*>&) {}
	virtual void InvokeCustomCommand(INT Command);
	virtual void DoubleClick(UObject* Object);
	virtual void DoubleClick();
	virtual UBOOL IsSavePackageAllowed(UPackage*, TArray<UObject*>&) { return TRUE; }
	virtual UBOOL IsSavePackageAllowed(UPackage* Package);
	virtual UBOOL NotifyPreDeleteObject(UObject*) { return TRUE; }
	virtual void NotifyPostDeleteObject(UObject*, UBOOL) {}
};

class UGenericBrowserType_Archetype : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_Archetype,UGenericBrowserType,0,UnrealEd)
	void Init() override;
};

class UUISceneManager;

class UGenericBrowserType_UIScene : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_UIScene,UGenericBrowserType,0,UnrealEd)
	void Init() override;
	UBOOL ShowObjectEditor(UObject* Object) override;
	UBOOL IsSavePackageAllowed(UPackage* Package, TArray<UObject*>& Objects) override;
	UBOOL NotifyPreDeleteObject(UObject* Object) override;

protected:
	UUISceneManager* SceneManager;
};

class UGenericBrowserType_Custom : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_Custom,UGenericBrowserType,0,UnrealEd)
	UBOOL ShowObjectEditor() override;
	UBOOL ShowObjectEditor(UObject* Object) override;
	UBOOL ShowObjectProperties(const TArray<UObject*>& Objects) override;
	void InvokeCustomCommand(INT Command) override;
	void DoubleClick() override;

private:
	UGenericBrowserType* FindBrowserType(UObject* Object) const;
};

class UGenericBrowserType_All : public UGenericBrowserType_Custom
{
	DECLARE_CLASS(UGenericBrowserType_All,UGenericBrowserType_Custom,0,UnrealEd)
	void Init() override;
};

#define DECLARE_FILTERED_BROWSER(Name) \
class UGenericBrowserType_##Name : public UGenericBrowserType \
{ \
	DECLARE_CLASS(UGenericBrowserType_##Name,UGenericBrowserType,0,UnrealEd) \
	void Init() override; \
};
DECLARE_FILTERED_BROWSER(CurveEdPresetCurve)
DECLARE_FILTERED_BROWSER(MaterialLackingPhysMat)
DECLARE_FILTERED_BROWSER(Sequence)
DECLARE_FILTERED_BROWSER(TerrainLayer)
DECLARE_FILTERED_BROWSER(TerrainMaterial)
#undef DECLARE_FILTERED_BROWSER

#define DECLARE_PROPERTY_BROWSER(Name) \
class UGenericBrowserType_##Name : public UGenericBrowserType \
{ \
	DECLARE_CLASS(UGenericBrowserType_##Name,UGenericBrowserType,0,UnrealEd) \
	void Init() override; \
	UBOOL ShowObjectEditor(UObject* Object) override; \
};
DECLARE_PROPERTY_BROWSER(MorphWeightSequence)
DECLARE_PROPERTY_BROWSER(PhysicalMaterial)
DECLARE_PROPERTY_BROWSER(Prefab)
#undef DECLARE_PROPERTY_BROWSER

class UGenericBrowserType_SpeedTree : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_SpeedTree,UGenericBrowserType,0,UnrealEd)
	void Init() override;
	UBOOL ShowObjectEditor(UObject* Object) override;
};
#pragma pack(pop)
