/*=============================================================================
	AssetCreationFactories.cpp: Editor curve and decal factories.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"
#include "EngineDecalClasses.h"

class UCurveEdPresetCurveFactoryNew : public UFactory
{
	DECLARE_BASE_CLASS(UCurveEdPresetCurveFactoryNew,UFactory,CLASS_CollapseCategories,CASTCLASS_None,Editor)
	DECLARE_SERIALIZER_AND_DTOR(UCurveEdPresetCurveFactoryNew)
	DECLARE_INTRINSIC_CONSTRUCTOR(UCurveEdPresetCurveFactoryNew)
	enum { IsIntrinsic = 0 };

	void StaticConstructor();
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateNew(UClass* Class,UObject* InParent,FName Name,EObjectFlags Flags,UObject* Context,FFeedbackContext* Warn) override;
};

class UDecalMaterialFactoryNew : public UFactory
{
	DECLARE_BASE_CLASS(UDecalMaterialFactoryNew,UFactory,CLASS_CollapseCategories,CASTCLASS_None,Editor)
	DECLARE_SERIALIZER_AND_DTOR(UDecalMaterialFactoryNew)
	DECLARE_INTRINSIC_CONSTRUCTOR(UDecalMaterialFactoryNew)
	enum { IsIntrinsic = 0 };

	void StaticConstructor();
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateNew(UClass* Class,UObject* InParent,FName Name,EObjectFlags Flags,UObject* Context,FFeedbackContext* Warn) override;
};

void UCurveEdPresetCurveFactoryNew::StaticConstructor()
{
	GetClass()->HideCategories.AddItem(NAME_Object);
}

void UCurveEdPresetCurveFactoryNew::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UCurveEdPresetCurve::StaticClass();
	bCreateNew = TRUE;
	bEditAfterNew = TRUE;
	Description = TEXT("CurveEdPresetCurve");
}

UObject* UCurveEdPresetCurveFactoryNew::FactoryCreateNew(UClass* Class,UObject* InParent,FName Name,EObjectFlags Flags,UObject* Context,FFeedbackContext* Warn)
{
	return StaticConstructObject(Class,InParent,Name,Flags);
}

IMPLEMENT_CLASS(UCurveEdPresetCurveFactoryNew);

void UDecalMaterialFactoryNew::StaticConstructor()
{
	GetClass()->HideCategories.AddItem(NAME_Object);
}

void UDecalMaterialFactoryNew::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UDecalMaterial::StaticClass();
	bCreateNew = TRUE;
	bEditAfterNew = TRUE;
	Description = TEXT("Decal Material");
}

UObject* UDecalMaterialFactoryNew::FactoryCreateNew(UClass* Class,UObject* InParent,FName Name,EObjectFlags Flags,UObject* Context,FFeedbackContext* Warn)
{
	return StaticConstructObject(Class,InParent,Name,Flags);
}

IMPLEMENT_CLASS(UDecalMaterialFactoryNew);

static_assert(sizeof(UCurveEdPresetCurve) == 0x54);
static_assert(sizeof(UCurveEdPresetCurveFactoryNew) == 0x70);
static_assert(sizeof(UDecalMaterial) == 0x2bc);
static_assert(sizeof(UDecalMaterialFactoryNew) == 0x70);

namespace UE3::RetailEditor
{
UClass* StaticClassCurveEdPresetCurveFactoryNew()
{
	return UCurveEdPresetCurveFactoryNew::StaticClass();
}

UClass* StaticClassDecalMaterialFactoryNew()
{
	return UDecalMaterialFactoryNew::StaticClass();
}
}
