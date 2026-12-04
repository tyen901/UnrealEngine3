/*
* Copyright 2008-2009 Autodesk, Inc.  All Rights Reserved.
*
* Permission to use, copy, modify, and distribute this software in object
* code form for any purpose and without fee is hereby granted, provided
* that the above copyright notice appears in all copies and that both
* that copyright notice and the limited warranty and restricted rights
* notice below appear in all supporting documentation.
*
* AUTODESK PROVIDES THIS PROGRAM "AS IS" AND WITH ALL FAULTS.
* AUTODESK SPECIFICALLY DISCLAIMS ANY AND ALL WARRANTIES, WHETHER EXPRESS
* OR IMPLIED, INCLUDING WITHOUT LIMITATION THE IMPLIED WARRANTY
* OF MERCHANTABILITY OR FITNESS FOR A PARTICULAR USE OR NON-INFRINGEMENT
* OF THIRD PARTY RIGHTS.  AUTODESK DOES NOT WARRANT THAT THE OPERATION
* OF THE PROGRAM WILL BE UNINTERRUPTED OR ERROR FREE.
*
* In no event shall Autodesk, Inc. be liable for any direct, indirect,
* incidental, special, exemplary, or consequential damages (including,
* but not limited to, procurement of substitute goods or services;
* loss of use, data, or profits; or business interruption) however caused
* and on any theory of liability, whether in contract, strict liability,
* or tort (including negligence or otherwise) arising in any way out
* of such code.
*
* This software is provided to the U.S. Government with the same rights
* and restrictions as described herein.
*/

#include "UnrealEd.h"
#include "Factories.h"
#include "BusyCursor.h"

#if WITH_FBX

#include "UnFbxStaticImport.h"

#endif


IMPLEMENT_CLASS(UFbxImportUI);

UFbxFactory::UFbxFactory()
{
	bEditorImport = true;
	bText = false;
	
	ImportUI = ConstructObject<UFbxImportUI>( UFbxImportUI::StaticClass(), this, NAME_None, RF_Public | RF_ClassDefaultObject); //RF_NeedLoad);
	ImportUI->LoadConfig();
}

void UFbxFactory::StaticConstructor()
{
	new(GetClass(),TEXT("Import Options"),RF_Public)	UObjectProperty(CPP_PROPERTY(ImportUI),TEXT(""),CPF_Edit | CPF_EditInline | CPF_Config | CPF_NoClear, UFbxImportUI::StaticClass());
	new(GetClass()->HideCategories) FName(NAME_Object);
}

/**
* Initializes property values for intrinsic classes.  It is called immediately after the class default object
* is initialized against its archetype, but before any objects of this class are created.
*/
void UFbxFactory::InitializeIntrinsicPropertyValues()
{
	SupportedClass = NULL;

	new(Formats)FString(TEXT("fbx;FBX meshes and skeletal meshes"));

	bCreateNew	= FALSE;
	bText		= FALSE;

	bEditorImport = TRUE;
}

UClass* UFbxFactory::ResolveSupportedClass()
{
	UClass* ImportClass = NULL;

	if (ImportUI->MeshTypeToImport )
	{
		ImportClass = USkeletalMesh::StaticClass();
	}
	else
	{
		ImportClass = UStaticMesh::StaticClass();
	}

	return ImportClass;
}


UObject* UFbxFactory::FactoryCreateBinary
(
 UClass*			Class,
 UObject*			InParent,
 FName				Name,
 EObjectFlags		Flags,
 UObject*			Context,
 const TCHAR*		Type,
 const BYTE*&		Buffer,
 const BYTE*		BufferEnd,
 FFeedbackContext*	Warn
 )
{
	ImportUI->SaveConfig();
	
	UObject* NewObject = NULL;

#if WITH_FBX

	if (ImportUI->MeshTypeToImport == 0)
	{
		Warn->BeginSlowTask(TEXT("Importing FBX mesh"), TRUE);
		NewObject = UnFbx::ImportStaticScene(*UFactory::CurrentFilename, InParent, Name, Flags, *ImportUI, *Warn);
		Warn->EndSlowTask();
		return NewObject;
	}

	NewObject = ImportSkeletalFromCurrentFile(InParent, Name, Flags, Warn);

#endif	// WITH_FBX

	return NewObject;
}


IMPLEMENT_CLASS(UFbxFactory);

