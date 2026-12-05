#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "../Inc/PackageHelperFunctions.h"
#include "UIStyle.h"
#include "UnPropertyTag.h"

namespace UE3::RetailEditor
{
BEGIN_COMMANDLET(ShowStyles,Editor)
    void DisplayStyleInfo(const UUIStyle& Style);
END_COMMANDLET
IMPLEMENT_CLASS(UShowStylesCommandlet)
static_assert(sizeof(UShowStylesCommandlet) == 0x7c);

BEGIN_COMMANDLET(ShowTaggedProps,Editor)
    TLookupMap<UProperty*> SearchProperties;
    TLookupMap<UProperty*> IgnoreProperties;
    void ShowSavedProperties(UObject* Object) const;
END_COMMANDLET
IMPLEMENT_CLASS(UShowTaggedPropsCommandlet)
static_assert(sizeof(UShowTaggedPropsCommandlet) == 0xc4);

INT UShowStylesCommandlet::Main(const FString& Params)
{
    TArray<FString> Tokens, Switches;
    ParseCommandLine(*Params, Tokens, Switches);
    for (INT TokenIndex = 0; TokenIndex < Tokens.Num(); ++TokenIndex)
    {
        TArray<FFilename> Files;
        NormalizePackageNames(TArray<FString>(), Files, Tokens(TokenIndex), 0);
        for (INT FileIndex = 0; FileIndex < Files.Num(); ++FileIndex)
        {
            const FString Name = FPackageFileCache::PackageFromPath(*Files(FileIndex));
            if (UPackage* Existing = FindObject<UPackage>(NULL, *Name, TRUE))
            {
                ResetLoaders(Existing);
            }
            if (UPackage* Package = LoadPackage(NULL, *Files(FileIndex), LOAD_None))
            {
                for (TObjectIterator<UUIStyle> It; It; ++It)
                {
                    if (It->IsIn(Package))
                    {
                        DisplayStyleInfo(**It);
                    }
                }
            }
        }
    }
    return 0;
}

void UShowStylesCommandlet::DisplayStyleInfo(const UUIStyle& Style)
{
    warnf(TEXT("*************************"));
    warnf(TEXT("%s"), *Style.GetFullName());
    warnf(TEXT("\t Archetype: %s"), *Style.GetArchetype()->GetFullName());
    warnf(TEXT("\t       Tag: %s"), *Style.StyleTag.ToString());
    warnf(TEXT("\tStyleClass: %s"), Style.StyleDataClass ? *Style.StyleDataClass->GetName() : TEXT("NULL"));
    warnf(TEXT("\tStyle Data:"));

    const TMap<UObject*, UUIStyle_Data*>& States = Style.GetStyleStateData();
    INT Width = 0;
    for (TMap<UObject*, UUIStyle_Data*>::TConstIterator It(States); It; ++It)
    {
        Width = Max(Width, It.Key()->GetClass()->GetName().Len());
    }
    for (TMap<UObject*, UUIStyle_Data*>::TConstIterator It(States); It; ++It)
    {
        const UUIStyle_Data* Data = It.Value();
        warnf(TEXT("\t%*s: %s"), Width, *It.Key()->GetClass()->GetName(), *Data->GetFullName());
        if (const UUIStyle_Combo* Combo = Cast<UUIStyle_Combo>(Data))
        {
            const UUIStyle* Text = Combo->TextStyle.SourceStyle;
            const UUIStyle* Image = Combo->ImageStyle.SourceStyle;
            warnf(TEXT("\t\t TextStyle: %s"), Text ? *Text->GetFullName() : TEXT("NULL"));
            warnf(TEXT("\t\tImageStyle: %s"), Image ? *Image->GetFullName() : TEXT("NULL"));
        }
    }
}

INT UShowTaggedPropsCommandlet::Main(const FString& Params)
{
	const TCHAR* CmdLine = appCmdLine();

	TArray<FString> Tokens, Switches;
	ParseCommandLine(CmdLine, Tokens, Switches);

	FString	ClassName, PackageParm, PropertyFilter;

	if ( Tokens.Num() >  0 )
	{
		PackageParm = Tokens(0);
		if ( Tokens.Num() > 1 )
		{
			ClassName = Tokens(1);
			if ( Tokens.Num() > 2 )
			{
				PropertyFilter = Tokens(2);
			}
		}
	}
	else
	{
		PackageParm = TEXT("*.upk");
	}

	BYTE FilterFlags = 0;
	if ( Switches.ContainsItem(TEXT("COOKED")) )
	{
		FilterFlags |= NORMALIZE_IncludeCookedPackages;
	}

	TArray<FString> PackageNames;
	TArray<FFilename> PackageFilenames;
	if ( !NormalizePackageNames(PackageNames, PackageFilenames, PackageParm, FilterFlags) )
	{
		return 0;
	}

	for ( INT FileIndex = 0; FileIndex < PackageFilenames.Num(); FileIndex++ )
	{
		// reset the loaders for the packages we want to load so that we don't find the wrong version of the file
		// (otherwise, attempting to run pkginfo on e.g. Engine.xxx will always return results for Engine.u instead)
		const FString& PackageName = FPackageFileCache::PackageFromPath(*PackageFilenames(FileIndex));
		UPackage* ExistingPackage = FindObject<UPackage>(NULL, *PackageName, TRUE);
		if ( ExistingPackage != NULL )
		{
			ResetLoaders(ExistingPackage);
		}

		warnf(TEXT("Loading '%s'..."), *PackageName);
		UPackage* Pkg = LoadPackage(NULL, *PackageFilenames(FileIndex), LOAD_None);
		if (!Pkg)
		{
			continue;
		}
		UClass* SearchClass = StaticLoadClass(UObject::StaticClass(), NULL, *ClassName, NULL, LOAD_None, NULL);
		if ( SearchClass == NULL && ClassName.Len() > 0 )
		{
			warnf(NAME_Error, TEXT("Failed to load class '%s'"), *ClassName);
			return 1;
		}

		SearchProperties.Empty();
		if ( SearchClass && PropertyFilter.Len() > 0 )
		{
			TArray<FString> PropertyNames;
			PropertyFilter.ParseIntoArray(&PropertyNames, TEXT(","), TRUE);

			for ( INT PropertyIndex = 0; PropertyIndex < PropertyNames.Num(); PropertyIndex++ )
			{
				UProperty* Property = FindField<UProperty>(SearchClass, FName(*PropertyNames(PropertyIndex)));
				if ( Property != NULL )
				{
					SearchProperties.AddItem(Property);
				}
			}
		}

		// this is needed in case we end up serializing a script reference which results in VerifyImport being called
		BeginLoad();
		for ( FObjectIterator It; It; ++It )
		{
			UObject* Obj = *It;
			if ( Obj->IsIn(Pkg) && (!SearchClass || Obj->IsA(SearchClass)) && Obj->GetLinker() )
			{
				ShowSavedProperties(Obj);
			}
		}
		EndLoad();
	}

	return 0;
}

void UShowTaggedPropsCommandlet::ShowSavedProperties( UObject* Object ) const
{
	check(Object);

	warnf(TEXT("Showing property data for %s"), *Object->GetFullName());
	ULinkerLoad& Ar = *Object->GetLinker();
	INT LinkerIndex = Object->GetLinkerIndex();
	checkf(LinkerIndex != INDEX_NONE,TEXT("Invalid linker index for '%s'"), *Object->GetFullName());

	const UBOOL bIsArchetypeObject = Object->IsTemplate();
	if ( bIsArchetypeObject == TRUE )
	{
		Ar.StartSerializingDefaults();
	}

	FName PropertyName(NAME_None);
	FObjectExport& Export = Ar.ExportMap(LinkerIndex);
	Ar.Loader->Seek(Export.SerialOffset);
	Ar.Loader->Precache(Export.SerialOffset,Export.SerialSize);

	if( Object->HasAnyFlags(RF_HasStack) )
	{
		FStateFrame* DummyStateFrame = new FStateFrame(Object);

		Ar << DummyStateFrame->Node << DummyStateFrame->StateNode;
		Ar << DummyStateFrame->ProbeMask;
		Ar << DummyStateFrame->LatentAction;
		Ar << DummyStateFrame->StateStack;
		if( DummyStateFrame->Node )
		{
			Ar.Preload( DummyStateFrame->Node );
			INT Offset = DummyStateFrame->Code ? DummyStateFrame->Code - &DummyStateFrame->Node->Script(0) : INDEX_NONE;
			Ar << Offset;
			if( Offset!=INDEX_NONE )
			{
				if( Offset<0 || Offset>=DummyStateFrame->Node->Script.Num() )
				{
					appErrorf( TEXT("%s: Offset mismatch: %i %i"), *GetFullName(), Offset, DummyStateFrame->Node->Script.Num() );
				}
			}
			DummyStateFrame->Code = Offset!=INDEX_NONE ? &DummyStateFrame->Node->Script(Offset) : NULL;
		}
		else
		{
			DummyStateFrame->Code = NULL;
		}

		delete DummyStateFrame;
	}

	if ( Object->IsA(UComponent::StaticClass()) && !Object->HasAnyFlags(RF_ClassDefaultObject) )
	{
		((UComponent*)Object)->PreSerialize(Ar);
	}

	Object->SerializeNetIndex(Ar);

	INT BufferSize = 256 * 256;
	BYTE* Data = (BYTE*)appMalloc(BufferSize, DEFAULT_ALIGNMENT);

	BYTE* StartingData = Data;

	// Load tagged properties.
	UClass* ObjClass = Object->GetClass();

	// This code assumes that properties are loaded in the same order they are saved in. This removes a n^2 search
	// and makes it an O(n) when properties are saved in the same order as they are loaded (default case). In the
	// case that a property was reordered the code falls back to a slower search.
	UProperty*	Property			= ObjClass->PropertyLink;
	UBOOL		AdvanceProperty		= 0;
	INT			RemainingArrayDim	= Property ? Property->ArrayDim : 0;

	UBOOL bDisplayedObjectName = FALSE;

	// Load all stored properties, potentially skipping unknown ones.
	while( 1 )
	{
		FPropertyTag Tag;
		Ar << Tag;
		if( Tag.Name == NAME_None )
			break;
		PropertyName = Tag.Name;

		// Move to the next property to be serialized
		if( AdvanceProperty && --RemainingArrayDim <= 0 )
		{
			check(Property);
			Property = Property->PropertyLinkNext;
			// Skip over properties that don't need to be serialized.
			while( Property && !Property->ShouldSerializeValue( Ar ) )
			{
				Property = Property->PropertyLinkNext;
			}
			AdvanceProperty		= 0;
			RemainingArrayDim	= Property ? Property->ArrayDim : 0;
		}

		// If this property is not the one we expect (e.g. skipped as it matches the default value), do the brute force search.
		if( Property == NULL || Property->GetFName() != Tag.Name )
		{
			UProperty* CurrentProperty = Property;
			// Search forward...
			for ( ; Property; Property=Property->PropertyLinkNext )
			{
				if( Property->GetFName() == Tag.Name )
				{
					break;
				}
			}
			// ... and then search from the beginning till we reach the current property if it's not found.
			if( Property == NULL )
			{
				for( Property = ObjClass->PropertyLink; Property && Property != CurrentProperty; Property = Property->PropertyLinkNext )
				{
					if( Property->GetFName() == Tag.Name )
					{
						break;
					}
				}

				if( Property == CurrentProperty )
				{
					// Property wasn't found.
					Property = NULL;
				}
			}

			RemainingArrayDim = Property ? Property->ArrayDim : 0;
		}

		const UBOOL bSkipPropertyValue = Property != NULL && IgnoreProperties.HasKey(Property);
		const UBOOL bShowPropertyValue = !bSkipPropertyValue
			&&	(SearchProperties.Num() == 0
			||	(Property != NULL && SearchProperties.HasKey(Property)));

		if ( bShowPropertyValue && !bDisplayedObjectName )
		{
			bDisplayedObjectName = TRUE;
			warnf(TEXT("%s:"), *Object->GetFullName());
		}

		const INT RequiredSize = Max<INT>(Tag.Size, Property ? Property->ElementSize : 0);
		if ( RequiredSize >= BufferSize )
		{
			BufferSize = RequiredSize + 1;
			StartingData = (BYTE*)appRealloc(Data, BufferSize, DEFAULT_ALIGNMENT);
		}

		// zero out the data so that we don't accidentally call a copy ctor with garbage data in the dest address
		Data = StartingData;
		appMemzero(Data, BufferSize);

		// Check to see if we are loading an old InterpCurve Struct.
		UBOOL bNeedCurveFixup = FALSE;
		if( Ar.Ver() < VER_NEW_CURVE_AUTO_TANGENTS && Tag.Type == NAME_StructProperty && Cast<UStructProperty>(Property) )
		{
			FName StructName = ((UStructProperty*)Property)->Struct->GetFName();
			if( StructName == NAME_InterpCurveFloat || StructName == NAME_InterpCurveVector2D ||
				StructName == NAME_InterpCurveVector || StructName == NAME_InterpCurveTwoVectors ||
				StructName == NAME_InterpCurveQuat )
			{
				bNeedCurveFixup = TRUE;
			}
		}

		if( !Property )
		{
			if ( Tag.Name == NAME_InitChild2StartBone )
			{
				UProperty* NewProperty = FindField<UProperty>(ObjClass, TEXT("BranchStartBoneName"));
				if (NewProperty != NULL && NewProperty->IsA(UArrayProperty::StaticClass()) && ((UArrayProperty*)NewProperty)->Inner->IsA(UNameProperty::StaticClass()))
				{
					INT OldNameIndex, OldNameInstance;
					Ar << OldNameIndex << OldNameInstance;
					AdvanceProperty = FALSE;
					continue;
				}
			}
			debugf( NAME_Warning, TEXT("Property %s of %s not found for package:  %s"), *Tag.Name.ToString(), *ObjClass->GetFullName(), *Ar.GetArchiveName() );
		}
		else if( Tag.ArrayIndex>=Property->ArrayDim || Tag.ArrayIndex < 0 )
		{
			debugf( NAME_Warning, TEXT("Array bounds in %s of %s: %i/%i for package:  %s"), *Tag.Name.ToString(), *GetName(), Tag.ArrayIndex, Property->ArrayDim, *Ar.GetArchiveName() );
		}
		else if( Tag.Type==NAME_StrProperty && Cast<UNameProperty>(Property) != NULL )
		{
			FString str;
			Ar << str;
			AdvanceProperty = TRUE;

			if ( bShowPropertyValue )
			{
				FString PropertyNameText = Property->GetName();
				if ( Property->ArrayDim != 1 )
				{
					PropertyNameText += FString::Printf(TEXT("[%i]"), Tag.ArrayIndex);
				}

				warnf(TEXT("\t%s%s"), *PropertyNameText.RightPad(32), *str);
			}
			continue;
		}
		else if ( Tag.Type == NAME_ByteProperty && Property->GetID() == NAME_IntProperty )
		{
			BYTE PreviousValue;

			// de-serialize the previous value
			Ar << PreviousValue;

			FString PropertyNameText = *Property->GetName();
			if ( Property->ArrayDim != 1 )
			{
				PropertyNameText += FString::Printf(TEXT("[%i]"), Tag.ArrayIndex);
			}
			warnf(TEXT("\t%s%i"), *PropertyNameText.RightPad(32), PreviousValue);
			AdvanceProperty = TRUE;
			continue;
		}
		else if( Tag.Type!=Property->GetID() )
		{
			debugf( NAME_Warning, TEXT("Type mismatch in %s of %s - Previous (%s) Current(%s) for package:  %s"), *Tag.Name.ToString(), *ObjClass->GetName(), *Tag.Type.ToString(), *Property->GetID().ToString(), *Ar.GetArchiveName() );
		}
		else if( Tag.Type==NAME_StructProperty && Tag.StructName!=CastChecked<UStructProperty>(Property)->Struct->GetFName() )
		{
			debugf( NAME_Warning, TEXT("Property %s of %s struct type mismatch %s/%s for package:  %s"), *Tag.Name.ToString(), *ObjClass->GetName(), *Tag.StructName.ToString(), *CastChecked<UStructProperty>(Property)->Struct->GetName(), *Ar.GetArchiveName() );
		}
		else if( !Property->ShouldSerializeValue(Ar) )
		{
			if ( bShowPropertyValue )
			{
				debugf( NAME_Warning, TEXT("Property %s of %s is not serializable for package:  %s"), *Tag.Name.ToString(), *ObjClass->GetName(), *Ar.GetArchiveName() );
			}
		}
		else if ( bShowPropertyValue )
		{
			// This property is ok.
			Tag.SerializeTaggedProperty( Ar, Property, Data, 0, NULL );

			// If we're fixing up interp curves, we need to set the curve method property manually.
			if( bNeedCurveFixup )
			{
				UScriptStruct* CurveStruct = Cast<UStructProperty>(Property)->Struct;
				checkSlow(CurveStruct);

				UProperty *CurveMethodProperty = FindField<UByteProperty>(CurveStruct, TEXT("InterpMethod"));

				// Old packages store the interp method value one less than what it should be
				*(BYTE*)((BYTE*)Data + CurveMethodProperty->Offset) = *(BYTE*)((BYTE*)Data + CurveMethodProperty->Offset) + 1;
			}

			FString PropertyValue;

			// if this is an array property, export each element individually so that it's easier to read
			UArrayProperty* ArrayProp = Cast<UArrayProperty>(Property);
			if ( ArrayProp != NULL )
			{
				FScriptArray* Array = (FScriptArray*)Data;
				if ( Array != NULL )
				{
					UProperty* InnerProp = ArrayProp->Inner;
					const INT ElementSize = InnerProp->ElementSize;
					for( INT i=0; i<Array->Num(); i++ )
					{
						const FString PropertyNameText = FString::Printf(TEXT("%s(%i)"), *Property->GetName(), i);
						PropertyValue.Empty();

						BYTE* PropData = (BYTE*)Array->GetData() + i * ElementSize;
						InnerProp->ExportTextItem( PropertyValue, PropData, NULL, NULL, PPF_Localized );
						warnf(TEXT("\t%s%s"), *PropertyNameText.RightPad(32), *PropertyValue);
					}
				}
			}
			else
			{
				Property->ExportTextItem(PropertyValue, Data, NULL, NULL, PPF_Localized);

				FString PropertyNameText = *Property->GetName();
				if ( Property->ArrayDim != 1 )
				{
					PropertyNameText += FString::Printf(TEXT("[%i]"), Tag.ArrayIndex);
				}
				warnf(TEXT("\t%s%s"), *PropertyNameText.RightPad(32), *PropertyValue);
			}

			if ( (Property->PropertyFlags&CPF_NeedCtorLink) != 0 )
			{
				// clean up the memory
				Property->DestroyValue( StartingData );
			}

			AdvanceProperty = TRUE;
			continue;
		}

		// Skip unknown or bad property.
		if ( bShowPropertyValue )
		{
			debugf( NAME_Warning, TEXT("Skipping %i bytes of type %s for package:  %s"), Tag.Size, *Tag.Type.ToString(), *Ar.GetArchiveName() );
			AdvanceProperty = FALSE;
		}
		else
		{
			// if we're not supposed to show the value for this property, just skip it without logging a warning
			AdvanceProperty = TRUE;
		}

		Ar.Loader->Seek(Ar.Loader->Tell() + Tag.Size);
	}

	appFree(StartingData);

	// now the native properties
	TLookupMap<FString> SearchPropertyNames;
	for ( INT PropIdx = 0; PropIdx < SearchProperties.Num(); PropIdx++ )
	{
		SearchPropertyNames.AddItem(*SearchProperties(PropIdx)->GetName());
	}
	TMap<FString,FString> NativePropertyValues;
	if ( Object->GetNativePropertyValues(NativePropertyValues, 0) )
	{
		for ( TMap<FString,FString>::TIterator It(NativePropertyValues); It; ++It )
		{
			const FString& PropertyName = It.Key();
			const FString& PropertyValue = It.Value();

			const UBOOL bShowPropertyValue = SearchPropertyNames.Num() == 0
				|| (PropertyName.Len() > 0 && SearchPropertyNames.HasKey(PropertyName));

			if ( bShowPropertyValue && !bDisplayedObjectName )
			{
				bDisplayedObjectName = TRUE;
				warnf(TEXT("%s:"), *Object->GetFullName());
			}
			if ( bShowPropertyValue )
			{
				warnf(TEXT("\t%s%s"), *PropertyName.RightPad(32), *PropertyValue);
			}
		}
	}

	if ( bDisplayedObjectName )
		warnf(TEXT(""));

	if ( bIsArchetypeObject == TRUE )
	{
		Ar.StopSerializingDefaults();
	}
}


UClass* StaticClassShowStylesCommandlet() { return UShowStylesCommandlet::StaticClass(); }
UClass* StaticClassShowTaggedPropsCommandlet() { return UShowTaggedPropsCommandlet::StaticClass(); }
}
#endif
