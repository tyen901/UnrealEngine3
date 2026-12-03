/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "EnginePrivate.h"

BEGIN_COMMANDLET(ExamineOuters,Editor)
END_COMMANDLET
#else
#include "UnrealEd.h"
#endif

INT UExamineOutersCommandlet::Main(const FString& Params)
{
	// Parse command line args.
	TArray<FString> Tokens;
	TArray<FString> Switches;

	const TCHAR* Parms = *Params;
	ParseCommandLine(Parms, Tokens, Switches);

	// Build package file list.
	const TArray<FString> FilesInPath( GPackageFileCache->GetPackageFileList() );
	if( FilesInPath.Num() == 0 )
	{
#if !UE3_RETAIL_TD
		warnf( NAME_Warning, TEXT("No packages found") );
#endif
		return 1;
	}

	const FString DefaultObjectPrefix( DEFAULT_OBJECT_PREFIX );

#if !UE3_RETAIL_TD
	warnf( NAME_Log, TEXT("%s%-7s%-7s%-7s%-7s%-7s%-7s%-7s%-7s%-7s"),
		*FString("Package").RightPad(72),TEXT("Match"), TEXT("Level"), TEXT("Pkg"), TEXT("Class"), TEXT("NULL"), TEXT("DefObj"), TEXT("PSReq"), TEXT("Other"), TEXT("Total") );
#endif

	// Iterate over all files doing stuff.
	for( INT FileIndex = 0 ; FileIndex < FilesInPath.Num() ; ++FileIndex )
	{
		const FFilename& Filename = FilesInPath(FileIndex);

#if UE3_RETAIL_TD
		UObject::LoadPackage( NULL, *Filename, LOAD_None );
#else
		UObject* Package = UObject::LoadPackage( NULL, *Filename, LOAD_None );
		if( Package == NULL )
		{
			warnf( NAME_Error, TEXT("Error loading %s!"), *Filename );
		}
#endif

		// Iterate over all the editinline properties of an object and gather outer stats.
		INT NumMatchedOuters = 0;
		INT NumLevelOuters = 0;
		INT NumPackageOuters = 0;
		INT NumClassOuters = 0;
		INT NumNullOuters = 0;
		INT NumDefaultObjectOuters = 0;
		INT NumPSRequiredModule = 0;
		INT NumOther = 0;
		INT NumTotal = 0;

		for ( TObjectIterator<UObject> It ; It ; ++It )
		{
			UObject* Object = *It;
			UClass* ObjectClass = Object->GetClass();

			for ( TFieldIterator<UProperty> PropIt( ObjectClass ) ; PropIt ; ++PropIt )
			{
				UObjectProperty* Property = Cast<UObjectProperty>( *PropIt );

				// Select out editinline object properties.
				if ( (PropIt->PropertyFlags & (CPF_EditInline | CPF_EditInlineUse)) && Property )
				{
					// Get the property value.
					UObject* EditInlineObject;
					Property->CopySingleValue( &EditInlineObject, ((BYTE*)Object) + Property->Offset );

					// If the property value was non-NULL . . .
					if ( EditInlineObject )
					{
						// Check its outer.
						UObject* EditInlineObjectOuter = EditInlineObject->GetOuter();

						if ( EditInlineObjectOuter == NULL )
						{
							++NumNullOuters;
						}
						else if ( EditInlineObjectOuter == Object )
						{
							++NumMatchedOuters;
						}
						else if ( EditInlineObjectOuter->IsA( ULevel::StaticClass() ) )
						{
							++NumLevelOuters;
						}
						else if ( EditInlineObjectOuter->IsA( UPackage::StaticClass() ) )
						{
							++NumPackageOuters;
						}
						else if ( EditInlineObjectOuter->IsA( UClass::StaticClass() ) )
						{
							++NumClassOuters;
						}
						else if ( FString( *EditInlineObjectOuter->GetName() ).StartsWith( DefaultObjectPrefix ) )
						{
							++NumDefaultObjectOuters;
						}
						else if ( appStricmp( *Property->GetName(), TEXT("RequiredModule") ) == 0 )
						{
							++NumPSRequiredModule;
						}
						else
						{
							++NumOther;
						}
						++NumTotal;
					}
				}
			} // property itor
		} // object itor

#if !UE3_RETAIL_TD
		warnf( NAME_Log, TEXT("%s%-7i%-7i%-7i%-7i%-7i%-7i%-7i%-7i%-7i"),
			*Filename.RightPad( 72 ), NumMatchedOuters, NumLevelOuters, NumPackageOuters, NumClassOuters, NumNullOuters, NumDefaultObjectOuters, NumPSRequiredModule, NumOther, NumTotal );
#endif

		// Clean up.
		UObject::CollectGarbage( RF_Native );
	}

	return 0;
}
IMPLEMENT_CLASS(UExamineOutersCommandlet)

#if UE3_RETAIL_TD
static_assert(sizeof(UExamineOutersCommandlet) == 0x7c);

namespace UE3::RetailEditor
{
UClass* StaticClassExamineOutersCommandlet()
{
    return UExamineOutersCommandlet::StaticClass();
}
}
#endif
