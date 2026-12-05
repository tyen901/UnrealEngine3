/*=============================================================================
	UnEdSequenceFactory.cpp: Editor sequence text import.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "../Inc/Editor.h"
#include "../Inc/Factories.h"
#include "EngineSequenceClassesProfile.h"

#if UE3_RETAIL_TD
FName MakeUniqueSubsequenceName(UObject* Outer, USequence* SubSeq);

void USequenceFactory::InitializeIntrinsicPropertyValues()
{
	SupportedClass = USequence::StaticClass();
	Formats.AddItem(TEXT("t3d;Unreal Sequence"));
	bCreateNew = FALSE;
	bText = TRUE;
	bEditorImport = TRUE;
}

USequenceFactory::USequenceFactory()
{
	bEditorImport = TRUE;
}

UObject* USequenceFactory::FactoryCreateText(UClass*, UObject* InParent, FName, EObjectFlags Flags,
	UObject*, const TCHAR* Type, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn)
{
	struct FSequenceTextObject
	{
		USequenceObject* Object;
		FString Properties;
		FString Children;
	};

	USequence* ParentSequence = Cast<USequence>(InParent);
	USequence* Result = NULL;
	const UBOOL bPaste = appStricmp(Type, TEXT("paste")) == 0;
	TArray<FSequenceTextObject> Objects;

	// Construct siblings before resolving their property references.
	ParseNext(&Buffer);
	FString Line;
	while ((!BufferEnd || Buffer < BufferEnd) && ParseLine(&Buffer, Line))
	{
		const TCHAR* Cursor = *Line;
		UClass* ObjectClass = NULL;
		if (!GetBEGIN(&Cursor, TEXT("OBJECT")) ||
			!ParseObject<UClass>(Cursor, TEXT("CLASS="), ObjectClass, ANY_PACKAGE))
		{
			continue;
		}
		check(ObjectClass->IsChildOf(USequenceObject::StaticClass()));

		FName ObjectName(NAME_None);
		Parse(Cursor, TEXT("NAME="), ObjectName);
		if (ObjectName != NAME_None)
		{
			if (USequenceObject* Found = FindObject<USequenceObject>(InParent, *ObjectName.ToString()))
			{
				check(Found->GetOuter() == InParent);
				if (USequence* ExistingSequence = Cast<USequence>(Found))
				{
					const FString NewName = MakeUniqueSubsequenceName(InParent, ExistingSequence).ToString();
					ExistingSequence->Rename(*NewName, InParent);
					ExistingSequence->ObjName = NewName;
				}
				else
				{
					Found->Rename();
				}
			}
		}

		FSequenceTextObject& TextObject = *new(Objects) FSequenceTextObject;
		TextObject.Object = ConstructObject<USequenceObject>(ObjectClass, InParent, ObjectName, Flags);
		USequence* ChildSequence = Cast<USequence>(TextObject.Object);
		if (ChildSequence)
		{
			Result = ChildSequence;
		}
		INT Depth = 1;
		while ((!BufferEnd || Buffer < BufferEnd) && ParseLine(&Buffer, Line))
		{
			const TCHAR* Property = *Line;
			if (appStrstr(Property, TEXT(" SequenceObjects(")))
			{
				continue;
			}
			const UBOOL bBegin = GetBEGIN(&Property, TEXT("OBJECT"));
			const UBOOL bEnd = !bBegin && GetEND(&Property, TEXT("OBJECT"));
			if (bBegin)
			{
				++Depth;
			}
			if (bEnd && Depth == 1)
			{
				break;
			}
			FString& Destination = ChildSequence && Depth > 1 ? TextObject.Children : TextObject.Properties;
			Destination += Line;
			Destination += TEXT("\r\n");
			if (bEnd)
			{
				--Depth;
			}
		}

		if (ParentSequence)
		{
			ParentSequence->AddSequenceObject(TextObject.Object, FALSE);
		}
	}

	USelection* Selection = bPaste ? GEditor->GetSelectedObjects() : NULL;
	if (Selection)
	{
		Selection->SelectNone(USequenceObject::StaticClass());
	}

	for (INT Index = 0; Index < Objects.Num(); ++Index)
	{
		FSequenceTextObject& TextObject = Objects(Index);
		USequenceObject* Object = TextObject.Object;
		if (USequence* ChildSequence = Cast<USequence>(Object))
		{
			const TCHAR* ChildBuffer = *TextObject.Children;
			FactoryCreateText(NULL, ChildSequence, NAME_None, Flags, NULL, TEXT(""),
				ChildBuffer, ChildBuffer + TextObject.Children.Len(), GWarn);
		}

		Object->PreEditChange(NULL);
		UInterpData* InterpData = Cast<UInterpData>(Object);
		FImportObjectParams Params;
		Params.DestData = reinterpret_cast<BYTE*>(Object);
		Params.SourceText = *TextObject.Properties;
		Params.ObjectStruct = Object->GetClass();
		Params.SubobjectRoot = Object;
		Params.SubobjectOuter = InterpData ? Object : InParent;
		Params.Warn = Warn;
		Params.bShouldCallEditChange = FALSE;
		ImportObjectProperties(Params);
		if (InterpData)
		{
			InterpData->CurveEdSetup = NULL;
		}
	}

	// Link repair sees the complete level of imported objects.
	for (INT Index = 0; Index < Objects.Num(); ++Index)
	{
		USequenceObject* Object = Objects(Index).Object;
		if (USequenceOp* Operation = Cast<USequenceOp>(Object))
		{
			Operation->CleanupConnections();
		}
		if (Selection)
		{
			Selection->Select(Object);
		}
		Object->PostEditChange();
	}
	return Result;
}

IMPLEMENT_CLASS(USequenceFactory);

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USequenceFactory) == 0x70);
#endif

namespace UE3::RetailEditor
{
	UClass* StaticClassSequenceFactory() { return USequenceFactory::StaticClass(); }
}
#endif
