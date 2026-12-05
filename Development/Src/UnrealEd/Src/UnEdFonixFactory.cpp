/*=============================================================================
	UnEdFonixFactory.cpp: Speech recognition asset creation.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "../Inc/Editor.h"
#else
#include "UnrealEd.h"
#endif
#include "../Inc/UnEdFonixFactory.h"

void UFonixFactory::StaticConstructor()
{
	new (GetClass()->HideCategories) FName(NAME_Object);
}

void UFonixFactory::InitializeIntrinsicPropertyValues()
{
	SupportedClass = USpeechRecognition::StaticClass();
#if UE3_RETAIL_TD
	Description = TEXT("SpeechRecogniser");
#else
	Description = SupportedClass->GetName();
#endif
	bCreateNew = TRUE;
	bEditAfterNew = TRUE;
}

UObject* UFonixFactory::FactoryCreateNew(UClass*, UObject* InParent, FName Name,
	EObjectFlags Flags, UObject*, FFeedbackContext*)
{
	return ConstructObject<USpeechRecognition>(USpeechRecognition::StaticClass(), InParent, Name, Flags);
}

IMPLEMENT_CLASS(UFonixFactory);

#if UE3_RETAIL_TD
static_assert(sizeof(UFonixFactory) == 0x70);

namespace UE3::RetailEditor
{
	UClass* StaticClassFonixFactory() { return UFonixFactory::StaticClass(); }
}
#endif
