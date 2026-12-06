INT UListCorruptedComponentsCommandlet::Main(const FString& Params)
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
		warnf( NAME_Warning, TEXT("No packages found") );
		return 1;
	}

	const UBOOL bCheckVersion = Switches.ContainsItem(TEXT("CHECKVER"));

	// Iterate over all files doing stuff.
	for( INT FileIndex = 0 ; FileIndex < FilesInPath.Num() ; ++FileIndex )
	{
		const FFilename& Filename = FilesInPath(FileIndex);
		warnf( NAME_Log, TEXT("Loading %s"), *Filename );

		UObject* Package = UObject::LoadPackage( NULL, *Filename, LOAD_None );
		if( Package == NULL )
		{
			warnf( NAME_Error, TEXT("Error loading %s!"), *Filename );
		}
		else if( bCheckVersion && Package->GetLinkerVersion() != GPackageFileVersion )
		{
			warnf( NAME_Log, TEXT("Version mismatch. Package [%s] should be resaved."), *Filename );
		}

		UBOOL bInsertNewLine = FALSE;
		for ( TObjectIterator<UComponent> It; It; ++It )
		{
			if ( It->IsIn(Package) && !It->IsTemplate(RF_ClassDefaultObject) )
			{
				UComponent* Component = *It;
				UComponent* ComponentTemplate = Cast<UComponent>(Component->GetArchetype());
				UObject* Owner = Component->GetOuter();
				UObject* TemplateOwner = ComponentTemplate->GetOuter();
				if ( !ComponentTemplate->HasAnyFlags(RF_ClassDefaultObject) )
				{
					if ( TemplateOwner != Owner->GetArchetype() )
					{
						bInsertNewLine = TRUE;

						FString RealArchetypeName;
						if ( Component->TemplateName != NAME_None )
						{
							UComponent* RealArchetype = Owner->GetArchetype()->FindComponent(Component->TemplateName);
							if ( RealArchetype != NULL )
							{
								RealArchetypeName = RealArchetype->GetFullName();
							}
							else
							{
								RealArchetypeName = FString::Printf(TEXT("NULL: no matching components found in Owner Archetype %s"), *Owner->GetArchetype()->GetFullName());
							}
						}
						else
						{
							RealArchetypeName = TEXT("NULL");
						}

						warnf(TEXT("\tPossible corrupted component: '%s'	Archetype: '%s'	TemplateName: '%s'	ResolvedArchetype: '%s'"),
							*Component->GetFullName(),
							*ComponentTemplate->GetPathName(),
							*Component->TemplateName.ToString(),
							*RealArchetypeName);
					}

				}
			}
		}

		if ( bInsertNewLine )
		{
			warnf(TEXT(""));
		}
		UObject::CollectGarbage( RF_Native );
	}

	return 0;
}

IMPLEMENT_CLASS(UListCorruptedComponentsCommandlet);

/**
* Processes a value found by ListReferencedContent(), possibly recursing for inline objects
*
* @param	Value			the object to be processed
* @param	Property		the property where Value was found (for a dynamic array, this is the Inner property)
* @param	PropertyDesc	string printed as the property Value was assigned to (usually *Property->GetName(), except for dynamic arrays, where it's the array name and index)
* @param	Tab				string with a number of tabs for the current tab level of the output
*/
void UListScriptReferencedContentCommandlet::ProcessObjectValue(UObject* Value, UProperty* Property, const FString& PropertyDesc, const FString& Tab)
{
	if (Value != NULL)
	{
		// if it's an inline object, recurse over its properties
		if ((Property->PropertyFlags & CPF_NeedCtorLink) || (Property->PropertyFlags & CPF_Component))
		{
			ListReferencedContent(Value->GetClass(), (BYTE*)Value, FString(*Value->GetName()), Tab + TEXT("\t"));
		}
		else
		{
			// otherwise, print it as content that's being referenced
			warnf(TEXT("%s\t%s=%s'%s'"), *Tab, *PropertyDesc, *Value->GetClass()->GetName(), *Value->GetPathName());
		}
	}
}

/**
* Lists content referenced by the given data
*
* @param	Struct		the type of the Default data
* @param	Default		the data to look for referenced objects in
* @param	HeaderName	string printed before any content references found (only if the data might contain content references)
* @param	Tab			string with a number of tabs for the current tab level of the output
*/
void UListScriptReferencedContentCommandlet::ListReferencedContent(UStruct* Struct, BYTE* Default, const FString& HeaderName, const FString& Tab)
{
	UBOOL bPrintedHeader = FALSE;

	// iterate over all its properties
	for (UProperty* Property = Struct->PropertyLink; Property != NULL; Property = Property->PropertyLinkNext)
	{
		if ( !bPrintedHeader &&
			(Property->IsA(UObjectProperty::StaticClass()) || Property->IsA(UStructProperty::StaticClass()) || Property->IsA(UArrayProperty::StaticClass())) &&
			Property->ContainsObjectReference() )
		{
			// this class may contain content references, so print header with class/struct name
			warnf(TEXT("%s%s"), *Tab, *HeaderName);
			bPrintedHeader = TRUE;
		}
		// skip class properties and object properties of class Object
		UObjectProperty* ObjectProp = Cast<UObjectProperty>(Property);
		if (ObjectProp != NULL && ObjectProp->PropertyClass != UObject::StaticClass() && ObjectProp->PropertyClass != UClass::StaticClass())
		{
			if (ObjectProp->ArrayDim > 1)
			{
				for (INT i = 0; i < ObjectProp->ArrayDim; i++)
				{
					ProcessObjectValue(*(UObject**)(Default + Property->Offset + i * Property->ElementSize), Property, FString::Printf(TEXT("%s[%d]"), *Property->GetName(), i), Tab);
				}
			}
			else
			{
				ProcessObjectValue(*(UObject**)(Default + Property->Offset), Property, FString(*Property->GetName()), Tab);
			}
		}
		else if (Property->IsA(UStructProperty::StaticClass()))
		{
			if (Property->ArrayDim > 1)
			{
				for (INT i = 0; i < Property->ArrayDim; i++)
				{
					ListReferencedContent(((UStructProperty*)Property)->Struct, (Default + Property->Offset + i * Property->ElementSize), FString::Printf(TEXT("%s[%d]"), *Property->GetName(), i), Tab + TEXT("\t"));
				}
			}
			else
			{
				ListReferencedContent(((UStructProperty*)Property)->Struct, (Default + Property->Offset), FString(*Property->GetName()), Tab + TEXT("\t"));
			}
		}
		else if (Property->IsA(UArrayProperty::StaticClass()))
		{
			UArrayProperty* ArrayProp = (UArrayProperty*)Property;
			FScriptArray* Array = (FScriptArray*)(Default + Property->Offset);
			UObjectProperty* ObjectProp = Cast<UObjectProperty>(ArrayProp->Inner);
			if (ObjectProp != NULL && ObjectProp->PropertyClass != UObject::StaticClass() && ObjectProp->PropertyClass != UClass::StaticClass())
			{
				for (INT i = 0; i < Array->Num(); i++)
				{
					ProcessObjectValue(*(UObject**)((BYTE*)Array->GetData() + (i * ArrayProp->Inner->ElementSize)), ObjectProp, FString::Printf(TEXT("%s[%d]"), *ArrayProp->GetName(), i), Tab);
				}
			}
			else if (ArrayProp->Inner->IsA(UStructProperty::StaticClass()))
			{
				UStruct* InnerStruct = ((UStructProperty*)ArrayProp->Inner)->Struct;
				INT PropertiesSize = InnerStruct->GetPropertiesSize();
				for (INT i = 0; i < Array->Num(); i++)
				{
					ListReferencedContent(InnerStruct, (BYTE*)Array->GetData() + (i * ArrayProp->Inner->ElementSize), FString(*Property->GetName()), Tab + TEXT("\t"));
				}
			}
		}
	}
}

/** lists all content referenced in the default properties of script classes */
INT UListScriptReferencedContentCommandlet::Main(const FString& Params)
{
	warnf(TEXT("Loading EditPackages..."));
	// load all the packages in the EditPackages list
	BeginLoad();
	for (INT i = 0; i < GEditor->EditPackages.Num(); i++)
	{
		LoadPackage(NULL, *GEditor->EditPackages(i), 0);
	}
	EndLoad();

	// iterate over all classes
	for (TObjectIterator<UClass> It; It; ++It)
	{
		if (!(It->ClassFlags & CLASS_Intrinsic))
		{
			ListReferencedContent(*It, (BYTE*)It->GetDefaultObject(), FString::Printf(TEXT("%s %s"), *It->GetFullName(), It->HasAnyFlags(RF_Native) ? TEXT("(native)") : TEXT("")));
		}
	}

	return 0;
}
IMPLEMENT_CLASS(UListScriptReferencedContentCommandlet);


IMPLEMENT_CLASS(UTestWordWrapCommandlet);
INT UTestWordWrapCommandlet::Main(const FString& Params)
{
	INT Result = 0;

	// replace any \n strings with the real character code
	FString MyParams = Params.Replace(TEXT("\\n"), TEXT("\n"));
	const TCHAR* Parms = *MyParams;

	INT WrapWidth = 0;
	FString WrapWidthString;
	ParseToken(Parms, WrapWidthString, FALSE);
	WrapWidth = appAtoi(*WrapWidthString);

	FString InputFilename, InputText;
	if (Parse(*Params, TEXT("WRAPFILE="), InputFilename))
	{
		if (!appLoadFileToString(InputText, *InputFilename))
		{
			warnf(NAME_Error, TEXT("Unable to open word-wrap input: %s"), *InputFilename);
			return 1;
		}
		Parms = *InputText;
	}
	else if (*Parms)
		++Parms;
	warnf(TEXT("WrapWidth: %i  WrapText: '%s'"), WrapWidth, Parms);
	UFont* DrawFont = GEngine->GetTinyFont();

	FTextSizingParameters Parameters(0, 0, WrapWidth, 0, DrawFont);
	TArray<FWrappedStringElement> Lines;

	UCanvas::WrapString(Parameters, 0, Parms, Lines, TEXT("\n"));

	warnf(TEXT("Result: %i lines"), Lines.Num());
	for ( INT LineIndex = 0; LineIndex < Lines.Num(); LineIndex++ )
	{
		FWrappedStringElement& Line = Lines(LineIndex);
		warnf(TEXT("Line %i): (X=%.2f,Y=%.2f) '%s'"), LineIndex, Line.LineExtent.X, Line.LineExtent.Y, *Line.Value);
	}

	return Result;
}

INT UListPSysFixedBoundSettingCommandlet::Main( const FString& Params )
{
	// Parse command line.
	TArray<FString> Tokens;
	TArray<FString> Switches;

	const TCHAR* Parms = *Params;
	ParseCommandLine(Parms, Tokens, Switches);

	const UBOOL bLoadAllPackages = Switches.FindItemIndex(TEXT("ALL")) != INDEX_NONE;
	TArray<FString> FilesInPath;
	if ( bLoadAllPackages )
	{
		FilesInPath = GPackageFileCache->GetPackageFileList();
	}
	else
	{
		for ( INT i = 0; i < Tokens.Num(); i++ )
		{
			FString	PackageWildcard = Tokens(i);

			GFileManager->FindFiles( FilesInPath, *PackageWildcard, TRUE, FALSE );
			if( FilesInPath.Num() == 0 )
			{
				// if no files were found, it might be an unqualified path; try prepending the .u output path
				// if one were going to make it so that you could use unqualified paths for package types other
				// than ".u", here is where you would do it
				GFileManager->FindFiles( FilesInPath, *(appScriptOutputDir() * PackageWildcard), 1, 0 );

				if ( FilesInPath.Num() == 0 )
				{
					TArray<FString> Paths;
					if ( GConfig->GetArray( TEXT("Core.System"), TEXT("Paths"), Paths, GEngineIni ) > 0 )
					{
						for ( INT j = 0; j < Paths.Num(); j++ )
						{
							GFileManager->FindFiles( FilesInPath, *(Paths(j) * PackageWildcard), 1, 0 );
						}
					}
				}
				else
				{
					// re-add the path information so that GetPackageLinker finds the correct version of the file.
					FFilename WildcardPath = appScriptOutputDir() * PackageWildcard;
					for ( INT FileIndex = 0; FileIndex < FilesInPath.Num(); FileIndex++ )
					{
						FilesInPath(FileIndex) = WildcardPath.GetPath() * FilesInPath(FileIndex);
					}
				}

				// Try finding package in package file cache.
				if ( FilesInPath.Num() == 0 )
				{
					FString Filename;
					if( GPackageFileCache->FindPackageFile( *PackageWildcard, NULL, Filename ) )
					{
						new(FilesInPath)FString(Filename);
					}
				}
			}
			else
			{
				// re-add the path information so that GetPackageLinker finds the correct version of the file.
				FFilename WildcardPath = PackageWildcard;
				for ( INT FileIndex = 0; FileIndex < FilesInPath.Num(); FileIndex++ )
				{
					FilesInPath(FileIndex) = WildcardPath.GetPath() * FilesInPath(FileIndex);
				}
			}
		}
	}

	if( FilesInPath.Num() == 0 )
	{
		warnf(NAME_Warning,TEXT("No packages found matching '%s'"), Parms);
		return 1;
	}

	INT GCIndex = 0;
	INT TotalMapsChecked = 0;
	for (INT FileIndex = 0; FileIndex < FilesInPath.Num(); FileIndex++)
	{
		const FFilename& Filename = FilesInPath(FileIndex);

		// we don't care about trying to load the various shader caches so just skipz0r them
		if ((Filename.InStr( TEXT("LocalShaderCache") ) != INDEX_NONE) ||
			(Filename.InStr( TEXT("RefShaderCache") ) != INDEX_NONE))
		{
			continue;
		}

		warnf( TEXT("Loading  %s...  (%i / %i)"), *Filename, FileIndex, FilesInPath.Num() );

		UPackage* Package = UObject::LoadPackage( NULL, *Filename, LOAD_NoWarn );
		if ( Package == NULL )
		{
			warnf( NAME_Error, TEXT("Error loading %s!"), *Filename );
			continue;
		}

		// skip packages in the trashcan or PIE packages
		if ( (Package->PackageFlags&(PKG_Trash|PKG_PlayInEditor)) != 0 )
		{
			warnf(TEXT("Skipping %s (%s)"), *Filename, (Package->PackageFlags&PKG_Trash) != 0 ? TEXT("Trashcan Map") : TEXT("PIE Map"));
			UObject::CollectGarbage(RF_Native);
			continue;
		}

		TotalMapsChecked++;

		warnf(TEXT("%s"), *Filename);
		for (TObjectIterator<UParticleSystem> It; It; ++It )
		{
			UBOOL bFirstOne = TRUE;
			UParticleSystem* PSys = *It;
			if (PSys->IsIn(Package) && !PSys->IsTemplate())
			{
				warnf(TEXT("\t%s,%s,%f,%f,%f,%f,%f,%f"), *(PSys->GetFullName()),
					PSys->bUseFixedRelativeBoundingBox ? TEXT("ENABLED") : TEXT("disabled"),
					PSys->FixedRelativeBoundingBox.Max.X,
					PSys->FixedRelativeBoundingBox.Max.Y,
					PSys->FixedRelativeBoundingBox.Max.Z,
					PSys->FixedRelativeBoundingBox.Min.X,
					PSys->FixedRelativeBoundingBox.Min.Y,
					PSys->FixedRelativeBoundingBox.Min.Z);
			}
		}

		// collecting garbage every 10 maps instead of every map makes the commandlet run much faster
		if( (++GCIndex % 10) == 0 )
		{
			UObject::CollectGarbage(RF_Native);
		}
	}

	return 0;
}

IMPLEMENT_CLASS(UListPSysFixedBoundSettingCommandlet);


INT UListEmittersUsingModuleCommandlet::Main( const FString& Params )
{
	// Parse command line.
	TArray<FString> Tokens;
	TArray<FString> Switches;

	const TCHAR* Parms = *Params;
	ParseCommandLine(Parms, Tokens, Switches);

	const UBOOL bLoadAllPackages = Switches.FindItemIndex(TEXT("ALL")) != INDEX_NONE;
	TArray<FString> FilesInPath;
	if ( bLoadAllPackages )
	{
		FilesInPath = GPackageFileCache->GetPackageFileList();
	}
	else
	{
		for ( INT i = 0; i < Tokens.Num(); i++ )
		{
			FString	PackageWildcard = Tokens(i);

			GFileManager->FindFiles( FilesInPath, *PackageWildcard, TRUE, FALSE );
			if( FilesInPath.Num() == 0 )
			{
				// if no files were found, it might be an unqualified path; try prepending the .u output path
				// if one were going to make it so that you could use unqualified paths for package types other
				// than ".u", here is where you would do it
				GFileManager->FindFiles( FilesInPath, *(appScriptOutputDir() * PackageWildcard), 1, 0 );

				if ( FilesInPath.Num() == 0 )
				{
					TArray<FString> Paths;
					if ( GConfig->GetArray( TEXT("Core.System"), TEXT("Paths"), Paths, GEngineIni ) > 0 )
					{
						for ( INT j = 0; j < Paths.Num(); j++ )
						{
							GFileManager->FindFiles( FilesInPath, *(Paths(j) * PackageWildcard), 1, 0 );
						}
					}
				}
				else
				{
					// re-add the path information so that GetPackageLinker finds the correct version of the file.
					FFilename WildcardPath = appScriptOutputDir() * PackageWildcard;
					for ( INT FileIndex = 0; FileIndex < FilesInPath.Num(); FileIndex++ )
					{
						FilesInPath(FileIndex) = WildcardPath.GetPath() * FilesInPath(FileIndex);
					}
				}

				// Try finding package in package file cache.
				if ( FilesInPath.Num() == 0 )
				{
					FString Filename;
					if( GPackageFileCache->FindPackageFile( *PackageWildcard, NULL, Filename ) )
					{
						new(FilesInPath)FString(Filename);
					}
				}
			}
			else
			{
				// re-add the path information so that GetPackageLinker finds the correct version of the file.
				FFilename WildcardPath = PackageWildcard;
				for ( INT FileIndex = 0; FileIndex < FilesInPath.Num(); FileIndex++ )
				{
					FilesInPath(FileIndex) = WildcardPath.GetPath() * FilesInPath(FileIndex);
				}
			}
		}
	}

	if( FilesInPath.Num() == 0 )
	{
		warnf(NAME_Warning,TEXT("No packages found matching '%s'"), Parms);
		return 1;
	}

	FString RequestedModuleName;
	RequestedModuleName.Empty();
	for (INT ModuleNameIndex = 0; ModuleNameIndex < Switches.Num(); ModuleNameIndex++)
	{
		INT ModuleNameOffset = Switches(ModuleNameIndex).InStr(TEXT("M="));
		if (ModuleNameOffset != -1)
		{
			RequestedModuleName = Switches(ModuleNameIndex);
			RequestedModuleName = RequestedModuleName.Right(RequestedModuleName.Len() - 2);
			break;
		}
	}

	if (RequestedModuleName.Len() == 0)
	{
		return -1;
	}

	FString ModuleName(TEXT("ParticleModule"));
	ModuleName += RequestedModuleName;

	warnf( TEXT("Looking for module %s..."), *ModuleName );

	INT GCIndex = 0;
	INT TotalMapsChecked = 0;
	for (INT FileIndex = 0; FileIndex < FilesInPath.Num(); FileIndex++)
	{
		const FFilename& Filename = FilesInPath(FileIndex);

		// we don't care about trying to load the various shader caches so just skipz0r them
		if ((Filename.InStr( TEXT("LocalShaderCache") ) != INDEX_NONE) ||
			(Filename.InStr( TEXT("RefShaderCache") ) != INDEX_NONE))
		{
			continue;
		}

		warnf( TEXT("Loading  %s...  (%i / %i)"), *Filename, FileIndex, FilesInPath.Num() );

		UPackage* Package = UObject::LoadPackage( NULL, *Filename, LOAD_NoWarn );
		if ( Package == NULL )
		{
			warnf( NAME_Error, TEXT("Error loading %s!"), *Filename );
			continue;
		}

		// skip packages in the trashcan or PIE packages
		if ( (Package->PackageFlags&(PKG_Trash|PKG_PlayInEditor)) != 0 )
		{
			warnf(TEXT("Skipping %s (%s)"), *Filename, (Package->PackageFlags&PKG_Trash) != 0 ? TEXT("Trashcan Map") : TEXT("PIE Map"));
			UObject::CollectGarbage(RF_Native);
			continue;
		}

		TotalMapsChecked++;

		warnf(TEXT("%s"), *Filename);
		for (TObjectIterator<UParticleSystem> It; It; ++It )
		{
			UBOOL bFirstOne = TRUE;
			UParticleSystem* PSys = *It;
			if (PSys->IsIn(Package) && !PSys->IsTemplate())
			{
				for (INT EmitterIndex = 0; EmitterIndex < PSys->Emitters.Num(); EmitterIndex++)
				{
					UParticleSpriteEmitter* SpriteEmitter = Cast<UParticleSpriteEmitter>(PSys->Emitters(EmitterIndex));
					if (SpriteEmitter)
					{
						if (SpriteEmitter->LODLevels.Num() > 0)
						{
							UParticleLODLevel* LODLevel = SpriteEmitter->LODLevels(0);
							if (LODLevel)
							{
								for (INT ModuleIndex = 0; ModuleIndex < LODLevel->Modules.Num(); ModuleIndex++)
								{
									UParticleModule* Module = LODLevel->Modules(ModuleIndex);
									if (Module && (Module->GetClass()->GetName() == ModuleName))
									{
										warnf(TEXT("\t%s,%d,"), *(PSys->GetFullName()), EmitterIndex);
									}
								}
							}
						}
					}
				}
			}
		}

		// collecting garbage every 10 maps instead of every map makes the commandlet run much faster
		if( (++GCIndex % 10) == 0 )
		{
			UObject::CollectGarbage(RF_Native);
		}
	}

	return 0;
}

IMPLEMENT_CLASS(UListEmittersUsingModuleCommandlet);
