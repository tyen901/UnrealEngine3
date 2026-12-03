/*=============================================================================
	UClassFactoryUC.cpp: UnrealScript class import.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#else
#include "UnrealEd.h"
#endif
#include "../Inc/UClassFactoryUC.h"
#include "../Inc/UnScrPrecom.h"

/*------------------------------------------------------------------------------
	UClassFactoryUC implementation.
------------------------------------------------------------------------------*/

/**
 * Returns the number of braces in the string specified; when an opening brace is encountered, the count is incremented; when a closing
 * brace is encountered, the count is decremented.
 */
static INT GetLineBraceCount( const TCHAR* Str )
{
	check(Str);

	INT Result = 0;
	while ( *Str )
	{
		if ( *Str == TEXT('{') )
		{
			Result++;
		}
		else if ( *Str == TEXT('}') )
		{
			Result--;
		}

		Str++;
	}

	return Result;
}

// Directory will be stored relative to the appGameDir()
const TCHAR* const UClassFactoryUC::ProcessedFileDirectory = TEXT("PreProcessedFiles/");
const TCHAR* const UClassFactoryUC::ProcessedFileExtension = TEXT(".UC");
const TCHAR* const UClassFactoryUC::ExportPostProcessedParameter = TEXT("intermediate");
const TCHAR* const UClassFactoryUC::SuppressPreprocessorParameter = TEXT("nopreprocess");

/**
 * Initializes property values for intrinsic classes.  It is called immediately after the class default object
 * is initialized against its archetype, but before any objects of this class are created.
 */
void UClassFactoryUC::InitializeIntrinsicPropertyValues()
{
	new(Formats)FString(TEXT("uc;Unreal class definitions"));
	SupportedClass = UClass::StaticClass();
	bCreateNew = FALSE;
	bText = TRUE;
}
UClassFactoryUC::UClassFactoryUC()
{
}
UObject* UClassFactoryUC::FactoryCreateText
(
	UClass*				Class,
	UObject*			InParent,
	FName				Name,
	EObjectFlags		Flags,
	UObject*			Context,
	const TCHAR*		Type,
	const TCHAR*&		Buffer,
	const TCHAR*		BufferEnd,
	FFeedbackContext*	Warn
)
{
	// preprocessor not quite ready yet - define syntax will be changing
	FString ProcessedBuffer;
	FString sourceFileName = Name.ToString();
	sourceFileName = sourceFileName + TEXT(".") + Type;

	// this must be declared outside the try block, since it's the ContextObject for the output device.
	// If it's declared inside the try block, when an exception is thrown it will go out of scope when we
	// jump to the catch block
	FMacroProcessingFilter Filter(*InParent->GetName(), sourceFileName, Warn);
	try
	{
		Filter.ProcessGlobalInclude();
		// if there are no macro invite characters in the file, no need to run it through the preprocessor
		if ( appStrchr(Buffer, FMacroProcessingFilter::CALL_MACRO_CHAR) != NULL &&
			!ParseParam(appCmdLine(), SuppressPreprocessorParameter) )
		{
			// uncomment these two lines to have the input buffer stripped of comments during the preprocessing phase
	//		FCommentStrippingFilter CommentStripper(sourceFileName);
	//		FSequencedTextFilter Filter(CommentStripper, Macro, sourceFileName);
			Filter.Process(Buffer, BufferEnd, ProcessedBuffer);

			// check if we want to export the post-processed text
			if ( ParseParam(appCmdLine(), ExportPostProcessedParameter) )
			{
				FString iFileName = Name.ToString();
				FString iDirName = appGameDir() * ProcessedFileDirectory;
				GFileManager->MakeDirectory(*iDirName); // create the base directory if it doesn't already exist
				iDirName += InParent->GetName(); // append the name of the package
				GFileManager->MakeDirectory(*iDirName);
				iFileName += ProcessedFileExtension;
				iFileName = iDirName + TEXT("/") + iFileName;
				appSaveStringToFile(ProcessedBuffer, *iFileName);
			}

			const TCHAR* Ptr = *ProcessedBuffer; // have to make a copy of the pointer at the beginning of the FString
			Buffer = Ptr;
			BufferEnd = Buffer + ProcessedBuffer.Len();
		}

		const TCHAR* InBuffer=Buffer;
		FString StrLine, ClassName, BaseClassName;

		// Validate format.
		if( Class != UClass::StaticClass() )
		{
			Warn->Logf( TEXT("Can only import classes"), Type );
			return NULL;
		}
		if( appStricmp(Type,TEXT("UC"))!=0 )
		{
			Warn->Logf( TEXT("Can't import classes from files of type '%s'"), Type );
			return NULL;
		}

		// Import the script text.
		TArray<FName> DependentOn;
		// never ship with class-redirectors enabled
#if !SHIPPING_PC_GAME
		TArray<FName> RedirectorNames;
#endif
		FStringOutputDevice ScriptText, DefaultPropText, CppText;
		INT CurrentLine = 0;

		// The layer of multi-line comment we are in.
		INT CommentDim = 0;

		// is the parsed class name an interface?
		UBOOL bIsInterface = FALSE;
		// whether we've parsed the super class of the class we're parsing
		UBOOL bGotExtends = FALSE;

		while( ParseLine(&Buffer,StrLine,1) )
		{
			CurrentLine++;
			const TCHAR* Str = *StrLine, *Temp;
			UBOOL bProcess = CommentDim <= 0;	// for skipping nested multi-line comments
			INT BraceCount=0;

			if( bProcess && ParseCommand(&Str,TEXT("cpptext")) )
			{
				if (CppText.Len() > 0)
				{
					appThrowf(TEXT("Multiple cpptext definitions"));
				}

				ScriptText.Logf( TEXT("// (cpptext)\r\n// (cpptext)\r\n")  );
				ParseLine(&Buffer,StrLine,1);
				Str = *StrLine;

				CurrentLine++;

				//@fixme - line count messed up by this call (what if there are two empty lines before the opening brace?)
				ParseNext( &Str );
				if( *Str!='{' )
				{
					appThrowf( LocalizeSecure(LocalizeUnrealEd("Error_MissingLBraceAfterCpptext"), *ClassName) );
				}
				else
				{
					BraceCount += GetLineBraceCount(Str);
				}

				// Get cpptext.
				while( ParseLine(&Buffer,StrLine,1) )
				{
					CurrentLine++;
					ScriptText.Logf( TEXT("// (cpptext)\r\n")  );
					Str = *StrLine;
					BraceCount += GetLineBraceCount(Str);
					if ( BraceCount == 0 )
					{
						break;
					}

					CppText.Logf( TEXT("%s\r\n"), *StrLine );
				}
			}
			else if( bProcess && ParseCommand(&Str,TEXT("defaultproperties")) )
			{
				// Get default properties text.
				while( ParseLine(&Buffer,StrLine,1) )
				{
					CurrentLine++;
					BraceCount += GetLineBraceCount(*StrLine);

					if ( StrLine.InStr(TEXT("{")) != INDEX_NONE )
					{
						DefaultPropText.Logf(TEXT("linenumber=%i\r\n"), CurrentLine);
						break;
					}
				}

				while( ParseLine(&Buffer,StrLine,1) )
				{
					CurrentLine++;
					bProcess = CommentDim <= 0;
					INT Pos, EndPos, StrBegin, StrEnd;
					Pos = EndPos = StrBegin = StrEnd = INDEX_NONE;

					UBOOL bEscaped = FALSE;
					for ( INT CharPos = 0; CharPos < StrLine.Len(); CharPos++ )
					{
						if ( bEscaped )
						{
							bEscaped = FALSE;
						}
						else if ( StrLine[CharPos] == TEXT('\\') )
						{
							bEscaped = TRUE;
						}
						else if ( StrLine[CharPos] == TEXT('\"') )
						{
							if ( StrBegin == INDEX_NONE )
							{
								StrBegin = CharPos;
							}
							else
							{
								StrEnd = CharPos;
								break;
							}
						}
					}

					// Stub out the comments, ignoring anything inside literal strings.
					Pos = StrLine.InStr(TEXT("//"));
					if ( Pos>=0 )
					{
						if (StrBegin == INDEX_NONE || Pos < StrBegin || Pos > StrEnd)
							StrLine = StrLine.Left( Pos );

						if (StrLine == TEXT(""))
						{
							DefaultPropText.Log(TEXT("\r\n"));
							continue;
						}
					}

					// look for a /* ... */ block, ignoring anything inside literal strings
					Pos = StrLine.InStr(TEXT("/*"));
					EndPos = StrLine.InStr(TEXT("*/"));
					if ( Pos >=0 )
					{
						if (StrBegin == INDEX_NONE || Pos < StrBegin || Pos > StrEnd)
						{
							if (EndPos != INDEX_NONE && (EndPos < StrBegin || EndPos > StrEnd))
							{
								StrLine = StrLine.Left(Pos) + StrLine.Mid(EndPos + 2);
								EndPos = INDEX_NONE;
							}
							else 
							{
								// either no closing token or the closing token is inside a literal string (which means it doesn't matter)
								StrLine = StrLine.Left( Pos );
								CommentDim++;
							}
						}

						bProcess = CommentDim <= 1;
					}

					if( EndPos>=0 )
					{
						// if the closing token is not inside a string
						if (StrBegin == INDEX_NONE || EndPos < StrBegin || EndPos > StrEnd)
						{
							StrLine = StrLine.Mid( EndPos+2 );
							CommentDim--;
						}

						bProcess = CommentDim <= 0;
					}

					Str = *StrLine;
					ParseNext( &Str );

					BraceCount += GetLineBraceCount(Str);
					if( *Str=='}' && bProcess && BraceCount == 0 )
					{
						break;
					}

					if ( !bProcess || StrLine == TEXT(""))
					{
						DefaultPropText.Log(TEXT("\r\n"));
						continue;
					}
					DefaultPropText.Logf( TEXT("%s\r\n"), *StrLine );
				}
			}
			else
			{
				// the script preprocessor will emit #linenumber tokens when necessary, so check for those
				if ( ParseCommand(&Str,TEXT("#linenumber")) )
				{
					FString LineNumberText;

					// found one, parse the number and reset our CurrentLine (used for logging defaultproperties warnings)
					ParseToken(Str, LineNumberText, FALSE);
					CurrentLine = appAtoi(*LineNumberText);
				}

				// Get script text.
				ScriptText.Logf( TEXT("%s\r\n"), *StrLine );

				INT Pos = INDEX_NONE, EndPos = INDEX_NONE, StrBegin = INDEX_NONE, StrEnd = INDEX_NONE;
				
				UBOOL bEscaped = FALSE;
				for ( INT CharPos = 0; CharPos < StrLine.Len(); CharPos++ )
				{
					if ( bEscaped )
					{
						bEscaped = FALSE;
					}
					else if ( StrLine[CharPos] == TEXT('\\') )
					{
						bEscaped = TRUE;
					}
					else if ( StrLine[CharPos] == TEXT('\"') )
					{
						if ( StrBegin == INDEX_NONE )
						{
							StrBegin = CharPos;
						}
						else
						{
							StrEnd = CharPos;
							break;
						}
					}
				}

				// Stub out the comments, ignoring anything inside literal strings.
				Pos = StrLine.InStr(TEXT("//"));
				if( Pos>=0 )
				{
					if (StrBegin == INDEX_NONE || Pos < StrBegin || Pos > StrEnd)
						StrLine = StrLine.Left( Pos );

					if (StrLine == TEXT(""))
						continue;
				}

				// look for a / * ... * / block, ignoring anything inside literal strings
				Pos = StrLine.InStr(TEXT("/*"));
				EndPos = StrLine.InStr(TEXT("*/"));
				if ( Pos >=0 )
				{
					if (StrBegin == INDEX_NONE || Pos < StrBegin || Pos > StrEnd)
					{
						if (EndPos != INDEX_NONE && (EndPos < StrBegin || EndPos > StrEnd))
						{
							StrLine = StrLine.Left(Pos) + StrLine.Mid(EndPos + 2);
							EndPos = INDEX_NONE;
						}
						else 
						{
							StrLine = StrLine.Left( Pos );
							CommentDim++;
						}
					}
					bProcess = CommentDim <= 1;
				}
				if( EndPos>=0 )
				{
					if (StrBegin == INDEX_NONE || EndPos < StrBegin || EndPos > StrEnd)
					{
						StrLine = StrLine.Mid( EndPos+2 );
						CommentDim--;
					}

					bProcess = CommentDim <= 0;
				}

				if (!bProcess || StrLine == TEXT(""))
					continue;

				Str = *StrLine;

				// Get class or interface name
				if( ClassName == TEXT("") )
				{
					if( (Temp=appStrfind(Str, TEXT("class"))) != 0 )
					{
						Temp += appStrlen(TEXT("class")) + 1; // plus at least one delimitor
						ParseToken(Temp, ClassName, 0);
					}
					else if( (Temp=appStrfind(Str, TEXT("interface"))) != 0 )
					{
						bIsInterface = TRUE;

						Temp += appStrlen(TEXT("interface")) + 1; // plus at least one delimiter
						ParseToken(Temp, ClassName, 0); // space delimited

						// strip off the trailing ';' characters
						while( ClassName.Right(1) == TEXT(";") )
						{
							ClassName = ClassName.LeftChop(1);
						}
					}
				}

				if (!bGotExtends)
				{
					if ( BaseClassName == TEXT("") && ClassName != TEXT("Object") &&
						 ClassName != TEXT("Interface") && (Temp = appStrfind(Str, TEXT("extends"))) != 0 )
					{
						bGotExtends = TRUE;
						Temp += 7;
						ParseToken(Temp, BaseClassName, 0);
						while (BaseClassName.Right(1) == TEXT(";"))
						{
							BaseClassName = BaseClassName.LeftChop(1);
						}
					}
					else if (appStrfind(Str, TEXT(";")) != 0)
					{
						// this class didn't specify 'extends'
						bGotExtends = TRUE;
					}
				}

				// check for classes which this class depends on and add them to the DependentOn List
				if ( appStrfind(Str, TEXT("DependsOn")) != NULL )
				{
					const TCHAR* PreviousBuffer = Buffer - StrLine.Len() - 2;	// add 2 for the CRLF
					// PreviousBuffer will only be greater than Buffer if the class names were spanned across more than one line
					if ( ParseDependentClassGroup( PreviousBuffer, TEXT("DependsOn"), DependentOn ) && PreviousBuffer > Buffer )
					{
						// now copy the text that was parsed into an string so that we can add it to the ScriptText buffer
						INT CharactersProcessed = PreviousBuffer - Buffer;
						FString ProcessedCharacters(CharactersProcessed, Buffer);
						ScriptText.Log(*ProcessedCharacters);

						Buffer = PreviousBuffer;
					}
				}
				// only non-interface classes can have 'implements' keyword
				else if ( !bIsInterface && appStrfind(Str, TEXT("Implements")) != NULL )
				{
					const TCHAR* PreviousBuffer = Buffer - StrLine.Len() - 2;	// add 2 for the CRLF
					// PreviousBuffer will only be greater than Buffer if the class names were spanned across more than one line
					if ( ParseDependentClassGroup(PreviousBuffer, TEXT("Implements"), DependentOn) && PreviousBuffer > Buffer )
					{
						// now move the text that was parsed into a temporary buffer so that we can feed it to the script text output archive
						// now copy the text that was parsed into an string so that we can add it to the ScriptText buffer
						INT CharactersProcessed = PreviousBuffer - Buffer;
						FString ProcessedCharacters(CharactersProcessed, Buffer);
						ScriptText.Log(*ProcessedCharacters);

						Buffer = PreviousBuffer;
					}
				}
// never ship with class-redirectors enabled
#if !SHIPPING_PC_GAME
				else if ( appStrfind(Str,TEXT("ClassRedirect")) != NULL )
				{
					const TCHAR* PreviousBuffer = Buffer - StrLine.Len() - 2;	// add 2 for the CRLF

					// PreviousBuffer will only be greater than Buffer if the class names were spanned across more than one line
					if ( ParseDependentClassGroup( PreviousBuffer, TEXT("ClassRedirect"), RedirectorNames ) && PreviousBuffer > Buffer )
					{
						// now copy the text that was parsed into an string so that we can add it to the ScriptText buffer
						INT CharactersProcessed = PreviousBuffer - Buffer;
						FString ProcessedCharacters(CharactersProcessed, Buffer);
						ScriptText.Log(*ProcessedCharacters);

						Buffer = PreviousBuffer;
					}
				}
#endif
			}
		}

		// a base interface implicitly inherits from class 'Interface', unless it is the 'Interface' class itself
		if( bIsInterface == TRUE && (BaseClassName.Len() == 0 || BaseClassName == TEXT("Object")) )
		{
			if ( ClassName != TEXT("Interface") )
			{
				BaseClassName = TEXT("Interface");
			}
			else
			{
				BaseClassName = TEXT("Object");
			}
		}

		debugfSlow(TEXT("Class: %s extends %s"),*ClassName,*BaseClassName);

		// Handle failure.
		if( ClassName==TEXT("") || (BaseClassName==TEXT("") && ClassName!=TEXT("Object")) )
		{
			Warn->Logf ( NAME_Error, 
					TEXT("Bad class definition '%s'/'%s'/%i/%i"), *ClassName, *BaseClassName, BufferEnd-InBuffer, appStrlen(InBuffer) );
			return NULL;
		}
		else if ( ClassName==BaseClassName )
		{
			Warn->Logf ( NAME_Error, TEXT("Class is extending itself '%s'"), *ClassName );
			return NULL;
		}
		else if( ClassName!=Name.ToString() )
		{
			Warn->Logf ( NAME_Error, TEXT("Script vs. class name mismatch (%s/%s)"), *Name.ToString(), *ClassName );
		}

// never ship with class-redirectors enabled
#if !SHIPPING_PC_GAME
		TLookupMap<UObjectRedirector*> ClassRedirectors, CDORedirectors;
		for ( INT RedirectIdx = 0; RedirectIdx < RedirectorNames.Num(); RedirectIdx++ )
		{
			FName PreviousClassName = RedirectorNames(RedirectIdx);
			if ( PreviousClassName != NAME_None )
			{
				if ( PreviousClassName == *ClassName )
				{
					Warn->Logf(TEXT("Failed to create auto-redirect for renamed class '%s': specified name is the same as the current name"), *ClassName);
				}

				FName PreviousClassDefaultObjectName = *FString::Printf(TEXT("Default__%s"), *PreviousClassName.ToString());

				UObject* ExistingClass = FindObject<UObject>( ANY_PACKAGE, *PreviousClassName.ToString() );
				UObject* ExistingCDO = FindObject<UObject>( ANY_PACKAGE, *PreviousClassDefaultObjectName.ToString() );

				UObjectRedirector* ClassRedirector = Cast<UObjectRedirector>(ExistingClass);
				UObjectRedirector* CDORedirector = Cast<UObjectRedirector>(ExistingCDO);
				if ( ClassRedirector == NULL )
				{
					if ( ExistingClass != NULL )
					{
						Warn->Logf(TEXT("Failed to create auto-redirect for renamed class '%s': existing object found using old name: %s"),
							*ClassName, *ExistingClass->GetFullName());
						break;
					}

					ClassRedirector = ConstructObject<UObjectRedirector>(UObjectRedirector::StaticClass(), InParent, PreviousClassName, RF_Standalone|RF_Public);
				}

				if ( CDORedirector == NULL )
				{
					if ( ExistingCDO != NULL )
					{
						Warn->Logf(TEXT("Failed to create auto-redirect for class default object of renamed class '%s': existing object found using old name: %s"),
							*ClassName, *ExistingCDO->GetFullName());
						break;
					}

					CDORedirector = ConstructObject<UObjectRedirector>(UObjectRedirector::StaticClass(), InParent, PreviousClassDefaultObjectName, RF_Standalone|RF_Public);
				}

				if ( ClassRedirector != NULL )
				{
					ClassRedirectors.AddItem(ClassRedirector);
				}
				else
				{
					Warn->Logf(TEXT("Failed to create auto-redirect for renamed class '%s': unknown error  :( "), *ClassName);
				}

				if ( CDORedirector != NULL )
				{
					CDORedirectors.AddItem(CDORedirector);
				}
				else
				{
					Warn->Logf(TEXT("Failed to create auto-redirect for class default object of renamed class '%s': unknown error  :( "), *ClassName);
				}
			}
			else
			{
				Warn->Logf(TEXT("Failed to create auto-redirect for renamed class '%s': Invalid value specified for previous class name!"), *ClassName);
			}
		}
#endif

		// In case the file system and the class disagree on the case of the
		// class name replace the fname with the one from the scrip class file
		// This is needed because not all source control systems respect the
		// original filename's case
		FName ClassNameReplace(*ClassName,FNAME_Replace);
		if (ClassNameReplace != Name)
		{
			Warn->Logf ( NAME_Error, TEXT("Script vs. class name mismatch (%s/%s)"), *Name.ToString(), *ClassNameReplace.ToString() );
		}

		UClass* ResultClass = FindObject<UClass>( InParent, *ClassName );

		// if we aren't generating headers, then we shouldn't set misaligned object, since it won't get cleared
#if SHIPPING_PC_GAME
		const UBOOL bSkipNativeHeaderGeneration = TRUE;
#else
		UBOOL bSkipNativeHeaderGeneration = FALSE;
		GConfig->GetBool(TEXT("UnrealEd.EditorEngine"), TEXT("SkipNativeHeaderGeneration"), bSkipNativeHeaderGeneration, GEngineIni);
#endif

		const static UBOOL bVerboseOutput = ParseParam(appCmdLine(), TEXT("VERBOSE"));
		if( ResultClass && ResultClass->HasAnyFlags(RF_Native) )
		{
			if (!bSkipNativeHeaderGeneration)
			{
				// Gracefully update an existing hardcoded class.
				if ( bVerboseOutput )
				{
					debugf( NAME_Log, TEXT("Updated native class '%s'"), *ResultClass->GetFullName() );
				}

				// assume that the property layout for this native class is going to be modified, and
				// set the RF_MisalignedObject flag to prevent classes of this type from being created
				// - when the header is generated for this class, we'll unset the flag once we verify
				// that the property layout hasn't been changed

				if ( !ResultClass->HasAnyClassFlags(CLASS_NoExport) )
				{
					if ( !bIsInterface && ResultClass != UObject::StaticClass() && !ResultClass->HasAnyFlags(RF_MisalignedObject) )
					{
						ResultClass->SetFlags(RF_MisalignedObject);

						// propagate to all children currently in memory, ignoring the object class
						for ( TObjectIterator<UClass> It; It; ++It )
						{
							if ( It->GetSuperClass() == ResultClass && !It->HasAnyClassFlags(CLASS_NoExport))
							{
								It->SetFlags(RF_MisalignedObject);
							}
						}
					}
				}
			}

			UClass* SuperClass = ResultClass->GetSuperClass();
			if ( SuperClass && SuperClass->GetName() != BaseClassName )
			{
				// the code that handles the DependsOn list in the script compiler doesn't work correctly if we manually add the Object class to a class's DependsOn list
				// if Object is also the class's parent.  The only way this can happen (since specifying a parent class in a DependsOn statement is a compiler error) is
				// in this block of code, so just handle that here rather than trying to make the script compiler handle this gracefully
				if ( BaseClassName != TEXT("Object") )
				{
					// we're changing the parent of a native class, which may result in the
					// child class being parsed before the new parent class, so add the new
					// parent class to this class's DependsOn() array to guarantee that it
					// will be parsed before this class
					DependentOn.AddUniqueItem(*BaseClassName);
				}

				// if the new parent class is an existing native class, attempt to change the parent for this class to the new class 
				UClass* NewSuperClass = FindObject<UClass>(ANY_PACKAGE, *BaseClassName);
				if ( NewSuperClass != NULL )
				{
					ResultClass->ChangeParentClass(NewSuperClass);
				}
			}
		}
		else
		{
			// detect if the same class name is used in multiple packages
			if (ResultClass == NULL)
			{
				UClass* ConflictingClass = FindObject<UClass>(ANY_PACKAGE, *ClassName, TRUE);
				if (ConflictingClass != NULL)
				{
					Warn->Logf(NAME_Warning, TEXT("Duplicate class name: %s also exists in package %s"), *ClassName, *ConflictingClass->GetOutermost()->GetName());
				}
			}

			// Create new class.
			ResultClass = new( InParent, *ClassName, Flags )UClass( NULL );

			// add CLASS_Interface flag if the class is an interface
			// NOTE: at this pre-parsing/importing stage, we cannot know if our super class is an interface or not,
			// we leave the validation to the script compiler
			if( bIsInterface == TRUE )
			{
				ResultClass->ClassFlags |= CLASS_Interface;
			}

			// Find or forward-declare base class.
			ResultClass->SetSuperStruct(FindObject<UClass>( InParent, *BaseClassName ));
			if (ResultClass->GetSuperStruct() == NULL)
			{
				//@todo ronp - do we really want to do this?  seems like it would allow you to extend from a base in a dependent package.
				ResultClass->SetSuperStruct(FindObject<UClass>( ANY_PACKAGE, *BaseClassName ));
			}

			if (ResultClass->GetSuperStruct() == NULL)
			{
				// don't know its parent class yet
				ResultClass->SetSuperStruct(new(InParent, *BaseClassName) UClass(NULL));
			}
			else if (!bIsInterface)
			{
				// if the parent is misaligned, then so are we
				ResultClass->SetFlags(ResultClass->GetSuperStruct()->GetFlags() & RF_MisalignedObject);
			}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
			if (ResultClass->GetSuperStruct() != NULL)
			{
				ResultClass->ClassCastFlags |= ResultClass->GetSuperClass()->ClassCastFlags;
			}
#endif

			if ( bVerboseOutput )
			{
				debugf( NAME_Log, TEXT("Imported: %s"), *ResultClass->GetFullName() );
			}
		}

		// Set class info.
		ResultClass->ScriptText      = new( ResultClass, TEXT("ScriptText"),   RF_NotForClient|RF_NotForServer )UTextBuffer( *ScriptText );
		ResultClass->DefaultPropText = DefaultPropText;
		ResultClass->DependentOn	 = DependentOn;

		if ( bVerboseOutput )
		{
			for ( INT DependsIndex = 0; DependsIndex < DependentOn.Num(); DependsIndex++ )
			{
				debugf(TEXT("\tAdding %s as a dependency"), *DependentOn(DependsIndex).ToString());
			}
		}
		if( CppText.Len() )
		{
			ResultClass->CppText     = new( ResultClass, TEXT("CppText"),      RF_NotForClient|RF_NotForServer )UTextBuffer( *CppText );
		}

// never ship with class-redirectors enabled
#if !SHIPPING_PC_GAME
		for ( INT RedirectorIdx = 0; RedirectorIdx < ClassRedirectors.Num(); RedirectorIdx++ )
		{
			UObjectRedirector* Redirector = ClassRedirectors(RedirectorIdx);
			debugfSlow(TEXT("Assigning target on class redirector %s for %s"), *Redirector->GetPathName(), *ResultClass->GetName());
			Redirector->DestinationObject = ResultClass;
		}

		for ( INT RedirectorIdx = 0; RedirectorIdx < CDORedirectors.Num(); RedirectorIdx++ )
		{
			UObjectRedirector* Redirector = CDORedirectors(RedirectorIdx);
			if ( ResultClass->ClassDefaultObject == NULL )
			{
				ResultClass->ClassDefaultObject = Redirector;
			}
			else
			{
				Redirector->DestinationObject = ResultClass->ClassDefaultObject;
			}
		}
#endif
		return ResultClass;
	}
	catch( TCHAR* ErrorMsg )
	{
		// Catch and log any warnings
		Warn->Log( NAME_Error, ErrorMsg );
		return NULL;
	}
}

/**
 * Parses the text specified for a collection of comma-delimited class names, surrounded by parenthesis, using the specified keyword.
 *
 * @param	InputText					pointer to the text buffer to parse; will be advanced past the text that was parsed.
 * @param	GroupName				the group name to parse (i.e. DependsOn, Implements, Inherits, etc.)
 * @param	out_ParsedClassNames	receives the list of class names that were parsed.
 *
 * @return	TRUE if the group name specified was found and entries were added to the list
 */
UBOOL UClassFactoryUC::ParseDependentClassGroup( const TCHAR*& InputText, const TCHAR* const GroupName, TArray<FName>& out_ParsedClassNames )
{
	UBOOL bSuccess = FALSE;
	const TCHAR* Temp = InputText;

	// EndOfClassDeclaration is used to prevent matches in areas not part of the class declaration (i.e. the rest of the .uc file after the class declaration)
	const TCHAR* EndOfClassDeclaration = appStrfind(Temp, TEXT(";"));
	while ( (Temp=appStrfind(Temp, GroupName))!=0 && (EndOfClassDeclaration == NULL || Temp < EndOfClassDeclaration) )
	{
		// advance past the DependsOn/Implements keyword
		Temp += appStrlen(GroupName);

		// advance to the opening parenthesis
		ParseNext(&Temp);
		if ( *Temp++ != TEXT('(') )
		{
			appThrowf(TEXT("Missing opening '(' in %s list"), GroupName);
		}

		// advance to the next word in the list
		ParseNext(&Temp);
		if ( *Temp == 0 )
		{
			appThrowf(TEXT("End of file encountered while attempting to parse opening '(' in %s list"), GroupName);
		}
		else if ( *Temp == TEXT(')') )
		{
			appThrowf(TEXT("Unexpected ')' - missing class name in %s list"), GroupName);
		}

		// this is used to detect when multiple class names have been specified using something other than a comma as the delimiter
		UBOOL bParsingWord = FALSE;
		FString NextWord;
		do 
		{
			// if the next character isn't a valid character for a DependsOn/Implements class name, advance to the next valid character
			if ( appIsWhitespace(*Temp) || appIsLinebreak(*Temp) || (*Temp == TEXT('\r') && appIsLinebreak(*(Temp+1))) )
			{
				ParseNext(&Temp);

				// if this character is the closing paren., stop here
				if ( *Temp == 0 || *Temp == TEXT(')') )
				{
					break;
				}

				// otherwise, the next character must be a comma
				if ( bParsingWord && *Temp != TEXT(',') )
				{
					appThrowf(TEXT("Missing ',' or closing ')' in %s list"), GroupName);
				}
			}
			
			// if we've hit a comma, add the current word to the list
			if ( *Temp == TEXT(',') )
			{
				if ( NextWord.Len() == 0 )
				{
					appThrowf(TEXT("Unexpected ',' - missing class name in %s list"), GroupName);
				}

				out_ParsedClassNames.AddUniqueItem(*NextWord);
				NextWord = TEXT("");

				bSuccess = TRUE;
				bParsingWord = FALSE;
			}
			else
			{
				bParsingWord = TRUE;
				NextWord += *Temp;
			}

			Temp++;
		} while( *Temp != 0 && *Temp != TEXT(')') );

		if ( *Temp == 0 )
		{
			appThrowf(TEXT("End of file encountered while attempting to parse closing ')' in %s list"), GroupName);
		}

		ParseNext(&Temp);
		if ( *Temp++ != TEXT(')') )
		{
			appThrowf(TEXT("Missing closing ')' in %s expression"), GroupName);
		}
		else if ( NextWord.Len() == 0 )
		{
			appThrowf(TEXT("Unexpected ')' - missing class name in %s list"), GroupName);
		}

		bSuccess = TRUE;
		out_ParsedClassNames.AddUniqueItem(*NextWord);
		InputText = Temp;
	}

	return bSuccess;
}

IMPLEMENT_CLASS(UClassFactoryUC);

#if UE3_RETAIL_TD
static_assert(sizeof(UClassFactoryUC) == 0x70);

namespace UE3::RetailEditor
{
UClass* StaticClassClassFactoryUC()
{
	return UClassFactoryUC::StaticClass();
}
}
#endif
