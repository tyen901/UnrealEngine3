/*=============================================================================
	ScriptExporters.h: Editor script and text exporters.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

class UTextBufferExporterTXT : public UExporter
{
	DECLARE_BASE_CLASS(UTextBufferExporterTXT,UExporter,0,CASTCLASS_None,Editor)
	DECLARE_SERIALIZER_AND_DTOR(UTextBufferExporterTXT)
	DECLARE_INTRINSIC_CONSTRUCTOR(UTextBufferExporterTXT)
	enum { IsIntrinsic = 0 };

	void InitializeIntrinsicPropertyValues();
	UBOOL ExportText(const FExportObjectInnerContext* Context,UObject* Object,const TCHAR* Type,FOutputDevice& Ar,FFeedbackContext* Warn,DWORD PortFlags) override;
};

class UClassExporterUC : public UExporter
{
	DECLARE_BASE_CLASS(UClassExporterUC,UExporter,0,CASTCLASS_None,Editor)
	DECLARE_SERIALIZER_AND_DTOR(UClassExporterUC)
	DECLARE_INTRINSIC_CONSTRUCTOR(UClassExporterUC)
	enum { IsIntrinsic = 0 };

	void InitializeIntrinsicPropertyValues();
	UBOOL ExportText(const FExportObjectInnerContext* Context,UObject* Object,const TCHAR* Type,FOutputDevice& Ar,FFeedbackContext* Warn,DWORD PortFlags) override;
};
