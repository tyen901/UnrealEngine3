/*=============================================================================
	Editor.cpp: Unreal editor package.
	Copyright 1997-1999 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if defined(UE3_RETAIL_NATIVE_LOOKUP)

class UClass;

namespace UE3::RetailEditor
{
#define UE3_RETAIL_EDITOR_CLASS(Name) UClass* StaticClass##Name();
#define UE3_RETAIL_EDITOR_PROVIDER(Name)
#include "EditorRetailRegistrants.inl"
#undef UE3_RETAIL_EDITOR_PROVIDER
#undef UE3_RETAIL_EDITOR_CLASS
}

#define UE3_RETAIL_EDITOR_CLASS(Name)
#define UE3_RETAIL_EDITOR_PROVIDER(Name) void InitializeRetail##Name##Registrant(int& Lookup);
#include "EditorRetailRegistrants.inl"
#undef UE3_RETAIL_EDITOR_PROVIDER
#undef UE3_RETAIL_EDITOR_CLASS

void AutoInitializeRegistrantsEditor(int& Lookup)
{
#define UE3_RETAIL_EDITOR_CLASS(Name) UE3::RetailEditor::StaticClass##Name();
#define UE3_RETAIL_EDITOR_PROVIDER(Name) InitializeRetail##Name##Registrant(Lookup);
#include "EditorRetailRegistrants.inl"
#undef UE3_RETAIL_EDITOR_PROVIDER
#undef UE3_RETAIL_EDITOR_CLASS
}

#else

#include "EditorPrivate.h"

/*-----------------------------------------------------------------------------
	Globals.
-----------------------------------------------------------------------------*/

// Global variables.
FGlobalTopicTable			GTopics;
FEditorModeTools			GEditorModeTools;
FEditorLevelViewportClient* GCurrentLevelEditingViewportClient = NULL;

#define STATIC_LINKING_MOJO 1

// Register things.
#define NAMES_ONLY
#define AUTOGENERATE_NAME(name)
#define AUTOGENERATE_FUNCTION(cls,idx,name) IMPLEMENT_FUNCTION(cls,idx,name)
#include "EditorClasses.h"
#undef AUTOGENERATE_FUNCTION
#undef AUTOGENERATE_NAME
#undef NAMES_ONLY

// Register natives.
#define NATIVES_ONLY
#define NAMES_ONLY
#define AUTOGENERATE_NAME(name)
#define AUTOGENERATE_FUNCTION(cls,idx,name)
#include "EditorClasses.h"
#undef AUTOGENERATE_FUNCTION
#undef AUTOGENERATE_NAME
#undef NATIVES_ONLY
#undef NAMES_ONLY

/*-----------------------------------------------------------------------------
	The end.
-----------------------------------------------------------------------------*/

#endif
