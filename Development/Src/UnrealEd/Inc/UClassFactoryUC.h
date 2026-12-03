/*=============================================================================
	UClassFactoryUC.h: UnrealScript class import.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

class UClassFactoryUC : public UFactory
{
#if UE3_RETAIL_TD
	DECLARE_CLASS_INTRINSIC(UClassFactoryUC,UFactory,0,Editor)
#else
	DECLARE_CLASS_INTRINSIC(UClassFactoryUC,UFactory,0,UnrealEd)
#endif
	UClassFactoryUC();
	UObject* FactoryCreateText( UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags, UObject* Context, const TCHAR* Type, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn );
	/**
	 * Initializes property values for intrinsic classes.  It is called immediately after the class default object
	 * is initialized against its archetype, but before any objects of this class are created.
	 */
	void InitializeIntrinsicPropertyValues();
	static const TCHAR* const ProcessedFileExtension;
	static const TCHAR* const ProcessedFileDirectory;
	static const TCHAR* const ExportPostProcessedParameter;
	static const TCHAR* const SuppressPreprocessorParameter;

private:
	/**
	 * Parses the text specified for a collection of comma-delimited class names, surrounded by parenthesis, using the specified keyword.
	 *
	 * @param	InputText				pointer to the text buffer to parse; will be advanced past the text that was parsed.
	 * @param	GroupName				the group name to parse (i.e. DependsOn, Implements, Inherits, etc.)
	 * @param	out_ParsedClassNames	receives the list of class names that were parsed.
	 *
	 * @return	TRUE if the group name specified was found and entries were added to the list
	 */
	UBOOL ParseDependentClassGroup( const TCHAR*& InputText, const TCHAR* const GroupName, TArray<FName>& out_ParsedClassNames );
};
