/*=============================================================================
	ScriptExporters.cpp: Editor script and text exporters.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "Core.h"
#include "ScriptExporters.h"

namespace
{
UBOOL IsTextBufferPadding(TCHAR Character)
{
	return Character == TEXT('\r') || Character == TEXT('\n') || Character == TEXT(' ');
}
}

void UTextBufferExporterTXT::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UTextBuffer::StaticClass();
	PreferredFormatIndex = FormatExtension.AddItem(FString(TEXT("TXT")));
	FormatDescription.AddItem(FString(TEXT("Text file")));
	bText = TRUE;
}

UBOOL UTextBufferExporterTXT::ExportText(const FExportObjectInnerContext* Context,UObject* Object,const TCHAR* Type,FOutputDevice& Ar,FFeedbackContext* Warn,DWORD PortFlags)
{
	const FString& Text = CastChecked<UTextBuffer>(Object)->Text;
	INT Start = 0;
	INT End = Text.Len();
	while (Start < End && IsTextBufferPadding(Text[Start]))
	{
		++Start;
	}
	while (End > Start && IsTextBufferPadding(Text[End - 1]))
	{
		--End;
	}
	Ar.Log(*Text.Mid(Start, End - Start));
	return TRUE;
}

IMPLEMENT_CLASS(UTextBufferExporterTXT);

void UClassExporterUC::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UClass::StaticClass();
	PreferredFormatIndex = FormatExtension.AddItem(FString(TEXT("UC")));
	FormatDescription.AddItem(FString(TEXT("UnrealScript")));
	bText = TRUE;
}

UBOOL UClassExporterUC::ExportText(const FExportObjectInnerContext* Context,UObject* Object,const TCHAR* Type,FOutputDevice& Ar,FFeedbackContext* Warn,DWORD PortFlags)
{
	UClass* Class = CastChecked<UClass>(Object);
	if ((Class->ClassFlags & CLASS_Intrinsic) || !Class->ScriptText)
	{
		return FALSE;
	}

	ExportToOutputDevice(Context,Class->ScriptText,NULL,Ar,TEXT("txt"),TextIndent,PortFlags);
	if (Class->CppText)
	{
		Ar.Log(TEXT("\r\n\r\ncpptext\r\n{\r\n"));
		Ar.Log(*Class->CppText->Text);
		Ar.Log(TEXT("\r\n}\r\n"));
	}

	UClass* SuperClass = Class->GetSuperClass();
	Ar.Log(TEXT("\r\n\r\ndefaultproperties\r\n{\r\n"));
	ExportProperties(Context,Ar,Class,Class->GetDefaults(),TextIndent+3,SuperClass,
		SuperClass ? SuperClass->GetDefaults() : NULL,Class);
	Ar.Log(TEXT("}\r\n"));
	return TRUE;
}

IMPLEMENT_CLASS(UClassExporterUC);

static_assert(sizeof(UTextBufferExporterTXT) == 0x70);
static_assert(sizeof(UClassExporterUC) == 0x70);

namespace UE3::RetailEditor
{
UClass* StaticClassClassExporterUC()
{
	return UClassExporterUC::StaticClass();
}

UClass* StaticClassTextBufferExporterTXT()
{
	return UTextBufferExporterTXT::StaticClass();
}
}
