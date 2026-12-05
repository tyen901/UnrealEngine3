INT USetPackageFlagsCommandlet::Main(const FString& Params)
{
	TArray<FString> Tokens, Switches;

	ParseCommandLine(*Params, Tokens, Switches);

	if (Tokens.Num() < 2)
	{
		warnf(TEXT("Syntax: setpackageflags <package/wildcard> <flag1=value> <flag2=value>..."));
		warnf(TEXT("Supported flags: ServerSideOnly, ClientOptional, AllowDownload"));
		return 1;
	}

	// find all the files matching the specified filename/wildcard
	TArray<FString> FilesInPath;
	GFileManager->FindFiles(FilesInPath, *Tokens(0), 1, 0);
	if (FilesInPath.Num() == 0)
	{
		warnf(NAME_Error, TEXT("No packages found matching %s!"), *Tokens(0));
		return 2;
	}
	// get the directory part of the filename
	INT ChopPoint = Max(Tokens(0).InStr(TEXT("/"), 1) + 1, Tokens(0).InStr(TEXT("\\"), 1) + 1);
	if (ChopPoint < 0)
	{
		ChopPoint = Tokens(0).InStr( TEXT("*"), 1 );
	}
	FString PathPrefix = (ChopPoint < 0) ? TEXT("") : Tokens(0).Left(ChopPoint);

	// parse package flags
	DWORD PackageFlagsToAdd = 0, PackageFlagsToRemove = 0;
	for (INT i = 1; i < Tokens.Num(); i++)
	{
		DWORD NewFlag = 0;
		UBOOL bValue;
		if (ParseUBOOL(*Tokens(i), TEXT("ServerSideOnly="), bValue))
		{
			NewFlag = PKG_ServerSideOnly;
		}
		else if (ParseUBOOL(*Tokens(i), TEXT("ClientOptional="), bValue))
		{
			NewFlag = PKG_ClientOptional;
		}
		else if (ParseUBOOL(*Tokens(i), TEXT("AllowDownload="), bValue))
		{
			NewFlag = PKG_AllowDownload;
		}
		else
		{
			warnf(NAME_Warning, TEXT("Unknown package flag '%s' specified"), *Tokens(i));
		}
		if (NewFlag != 0)
		{
			if (bValue)
			{
				PackageFlagsToAdd |= NewFlag;
			}
			else
			{
				PackageFlagsToRemove |= NewFlag;
			}
		}
	}
	// process files
	for (INT i = 0; i < FilesInPath.Num(); i++)
	{
		const FString& PackageName = FilesInPath(i);
		const FString PackagePath = PathPrefix + PackageName;
		FString FileName;
		if( !GPackageFileCache->FindPackageFile( *PackagePath, NULL, FileName ) )
		{
			warnf(NAME_Error, TEXT("Couldn't find package '%s'"), *PackageName);
			continue;
		}

		// skip if read-only
		if (GFileManager->IsReadOnly(*FileName))
		{
			warnf(TEXT("Skipping %s (read-only)"), *FileName);
		}
		else
		{
			// load the package
			warnf(TEXT("Loading %s..."), *PackageName); 
			UPackage* Package = LoadPackage(NULL, *PackageName, LOAD_None);
			if (Package == NULL)
			{
				warnf(NAME_Error, TEXT("Failed to load package '%s'"), *PackageName);
			}
			else
			{
				// set flags
				Package->PackageFlags |= PackageFlagsToAdd;
				Package->PackageFlags &= ~PackageFlagsToRemove;
				// save the package
				warnf(TEXT("Saving %s..."), *PackageName);
				SavePackage(Package, NULL, RF_Standalone, *FileName, GWarn);
			}
			// GC the package
			warnf(TEXT("Cleaning up..."));
			CollectGarbage(RF_Native);
		}
	}
	return 0;
}
