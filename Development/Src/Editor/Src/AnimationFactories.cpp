/*=============================================================================
	AnimationFactories.cpp: Editor animation asset factories.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "AnimationFactories.h"

void UAnimSetFactoryNew::StaticConstructor()
{
	GetClass()->HideCategories.AddItem(NAME_Object);
}

void UAnimSetFactoryNew::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UAnimSet::StaticClass();
	bCreateNew = TRUE;
	bEditAfterNew = TRUE;
	Description = TEXT("AnimSet");
}

UObject* UAnimSetFactoryNew::FactoryCreateNew(UClass* Class,UObject* InParent,FName Name,EObjectFlags Flags,UObject* Context,FFeedbackContext* Warn)
{
	return StaticConstructObject(Class,InParent,Name,Flags);
}

IMPLEMENT_CLASS(UAnimSetFactoryNew);

void UAnimTreeFactoryNew::StaticConstructor()
{
	GetClass()->HideCategories.AddItem(NAME_Object);
}

void UAnimTreeFactoryNew::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UAnimTree::StaticClass();
	bCreateNew = TRUE;
	bEditAfterNew = TRUE;
	Description = TEXT("AnimTree");
}

UObject* UAnimTreeFactoryNew::FactoryCreateNew(UClass* Class,UObject* InParent,FName Name,EObjectFlags Flags,UObject* Context,FFeedbackContext* Warn)
{
	return StaticConstructObject(Class,InParent,Name,Flags);
}

IMPLEMENT_CLASS(UAnimTreeFactoryNew);

static_assert(sizeof(UAnimSetFactoryNew) == 0x70);
static_assert(sizeof(UAnimTreeFactoryNew) == 0x70);

namespace UE3::RetailEditor
{
UClass* StaticClassAnimSetFactoryNew()
{
	return UAnimSetFactoryNew::StaticClass();
}

UClass* StaticClassAnimTreeFactoryNew()
{
	return UAnimTreeFactoryNew::StaticClass();
}
}
