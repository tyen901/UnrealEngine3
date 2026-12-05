INT UScaleAudioVolumeCommandlet::Main( const FString& Params )
{
	const TCHAR* Parms = *Params;

	// Retrieve list of all packages in .ini paths.
	TArray<FString> PackageList = GPackageFileCache->GetPackageFileList();
	if( !PackageList.Num() )
		return 0;

	// Read the scale amount from the commandline
	FLOAT VolumeScale = 1.f;
	if ( !Parse(Parms, TEXT("VolumeScale="), VolumeScale) )
	{
		warnf(NAME_Log, TEXT("Failed to parse volume scale"));
		return 0;
	}

	TArray<FString> SoundPackages;
#if HAVE_SCC && !UE3_RETAIL_TD
	FSourceControl::Init();
#endif

	// Iterate over all packages.
	for( INT PackageIndex = 0; PackageIndex < PackageList.Num(); PackageIndex++ )
	{
		const FFilename& Filename = PackageList(PackageIndex);

		if( Filename.GetExtension() == TEXT("U") )
		{
			warnf(NAME_Log, TEXT("Skipping script file %s"), *Filename);
		}
		else
		{
			warnf(NAME_Log, TEXT("Loading %s"), *Filename);

			// Assert if package couldn't be opened so we have no chance of messing up saving later packages.
			UPackage* Package = UObject::LoadPackage( NULL, *Filename, 0 );
			if (Package != NULL)
			{
				// Iterate over all SoundNodeWave objects
				UBOOL bHasSounds = FALSE;
				warnf(NAME_Log, TEXT("Looking for wave nodes..."));
				for (TObjectIterator<USoundNodeWave> NodeIt; NodeIt; ++NodeIt)
				{
					if (NodeIt->IsIn(Package))
					{
						bHasSounds = TRUE;
						// scale the volume
						NodeIt->Volume = NodeIt->Volume * VolumeScale;
					}
				}
				if ( bHasSounds )
				{
					if (GFileManager->IsReadOnly(*Filename))
					{
#if HAVE_SCC && !UE3_RETAIL_TD
						FSourceControl::CheckOut(Package);
#endif

						if (GFileManager->IsReadOnly(*Filename))
						{
							SoundPackages.AddItem(Package->GetFullName());
							continue;
						}
					}

					// resave the package
					SavePackageHelper(Package, Filename);
				}
			}
		}

		UObject::CollectGarbage(RF_Native);
	}

	for (INT Idx = 0; Idx < SoundPackages.Num(); Idx++)
	{
		warnf(TEXT("Failed to save sound package %s"),*SoundPackages(Idx));
	}

#if HAVE_SCC && !UE3_RETAIL_TD
	FSourceControl::Close(); // clean up our allocated SCC
#endif

	return 0;
}
IMPLEMENT_CLASS(UScaleAudioVolumeCommandlet)

void UTestCompressionCommandlet::RunTest(const FFilename& PackageName, ECompressionFlags Flags, DWORD& UncompressedSize, DWORD& CompressedSize)
{
	SET_WARN_COLOR(COLOR_WHITE);
	warnf(TEXT(""));
	warnf(TEXT("Running Compression Test..."));

	SET_WARN_COLOR(COLOR_YELLOW);
	warnf(TEXT("Package:"));
	SET_WARN_COLOR(COLOR_GRAY);
	warnf(TEXT("  %s"), *PackageName.GetCleanFilename());

	SET_WARN_COLOR(COLOR_YELLOW);
	warnf(TEXT("Options:"));
	SET_WARN_COLOR(COLOR_GRAY);
	if (Flags & COMPRESS_LZO)
	{
		warnf(TEXT("  LZO"));
	}
	if (Flags & COMPRESS_LZX)
	{
		warnf(TEXT("  LZX"));
	}
	if (Flags & COMPRESS_ZLIB)
	{
		warnf(TEXT("  ZLIB"));
	}
	if (Flags & COMPRESS_BiasMemory)
	{
		warnf(TEXT("  Compressed for memory"));
	}
	if (Flags & COMPRESS_BiasSpeed)
	{
		warnf(TEXT("  Compressed for decompression speed"));
	}
#if _DEBUG
	warnf(TEXT("  Debug build"));
#elif FINAL_RELEASE
	warnf(TEXT("  Final release build"));
#else
	warnf(TEXT("  Release build"));
#endif

#if UE3_RETAIL_TD
	const DWORD RetailSizeBias = 1u << 2;
	const DWORD RetailSpeedBias = 1u << 3;
	const DWORD OutputFlags = (Flags & (COMPRESS_ZLIB | COMPRESS_LZO))
		| ((Flags & COMPRESS_BiasMemory) ? RetailSizeBias : 0)
		| ((Flags & COMPRESS_BiasSpeed) ? RetailSpeedBias : 0);
#else
	const DWORD OutputFlags = Flags;
#endif
	// Generate new filename by swapping out extension.
	FFilename DstPackageFilename = FString::Printf(TEXT("%s%s%s.compressed_%x"),
		*PackageName.GetPath(),
		PATH_SEPARATOR,
		*PackageName.GetBaseFilename(),
		OutputFlags);

	// Create file reader and writers.
	FArchive* Reader = GFileManager->CreateFileReader( *PackageName );
	FArchive* Writer = GFileManager->CreateFileWriter( *DstPackageFilename );
	check( Reader );
	check( Writer );

	// Figure out filesize.
	INT ReaderTotalSize	= Reader->TotalSize();
	// Create buffers for serialization (Src) and comparison (Dst).
	BYTE* SrcBuffer			= (BYTE*) appMalloc( ReaderTotalSize );
	BYTE* DstBuffer			= (BYTE*) appMalloc( ReaderTotalSize );
	BYTE* DstBufferAsync	= (BYTE*) appMalloc( ReaderTotalSize );

	DOUBLE StartRead = appSeconds();
	Reader->Serialize( SrcBuffer, ReaderTotalSize );
	DOUBLE StopRead = appSeconds();

	DOUBLE StartCompress = appSeconds();
	Writer->SerializeCompressed( SrcBuffer, ReaderTotalSize, Flags );
	DOUBLE StopCompress = appSeconds();

	// Delete (and implicitly flush) reader and writers.
	delete Reader;
	delete Writer;

	// Figure out compressed size (and propagate uncompressed for completeness)
	CompressedSize		= GFileManager->FileSize( *DstPackageFilename );
	UncompressedSize	= ReaderTotalSize;

	// Load compressed via FArchive
	Reader = GFileManager->CreateFileReader( *DstPackageFilename );

	Reader->SerializeCompressed( DstBuffer, 0, Flags );
	delete Reader;

	// Load compressed via async IO system.
	FIOSystem* IO = GIOManager->GetIOSystem( IOSYSTEM_GenericAsync );
	check(GIOManager);
	FThreadSafeCounter Counter(1);
	IO->LoadCompressedData( DstPackageFilename, 0, CompressedSize, UncompressedSize, DstBufferAsync, Flags, &Counter, AIOP_Normal );
	// Wait till it completed.
	while( Counter.GetValue() > 0 )
	{
		appSleep(0.05f);
	}

	// Compare results and assert if they are different.
	for( DWORD Count=0; Count<UncompressedSize; Count++ )
	{
		BYTE Src		= SrcBuffer[Count];
		BYTE Dst		= DstBuffer[Count];
		BYTE DstAsync	= DstBufferAsync[Count];
		check( Src == Dst );
		check( Src == DstAsync );
	}

	appFree( SrcBuffer );
	appFree( DstBuffer );
	appFree( DstBufferAsync );


	SET_WARN_COLOR(COLOR_WHITE);
	warnf(TEXT(""));
	warnf(TEXT("Complete!"));

	SET_WARN_COLOR(COLOR_YELLOW);
	warnf(TEXT("Size information:"));
	SET_WARN_COLOR(COLOR_GRAY);
	warnf(TEXT("  Uncompressed Size:     %.3fMB"), (FLOAT)UncompressedSize / (1024.0f * 1024.0f));
	warnf(TEXT("  Compressed Size:       %.3fMB"), (FLOAT)CompressedSize / (1024.0f * 1024.0f));
	warnf(TEXT("  Ratio:                 %.3f%%"), ((FLOAT)CompressedSize / (FLOAT)UncompressedSize) * 100.0f);
	SET_WARN_COLOR(COLOR_YELLOW);
	warnf(TEXT("Time information:"));
	SET_WARN_COLOR(COLOR_GRAY);
	warnf(TEXT("  Read time:             %.3fs"), StopRead - StartRead);
	warnf(TEXT("  Compress time:         %.3fs"), StopCompress - StartCompress);
}

INT UTestCompressionCommandlet::Main(const FString& Params)
{
	// Parse command line args.
	TArray<FString> Tokens;
	TArray<FString> Switches;
	ParseCommandLine( *Params, Tokens, Switches);

	// a list of all the different tests to run (as defined by the flags)
	TArray<DWORD> CompressionTests;
	UBOOL bAllTests = ParseParam(*Params, TEXT("alltests"));

	if (bAllTests || ParseParam(*Params, TEXT("zlibtest")))
	{
		CompressionTests.AddItem(COMPRESS_ZLIB);
	}
#if UE3_RETAIL_TD
	if (bAllTests || ParseParam(*Params, TEXT("normaltest")))
	{
		CompressionTests.AddItem(COMPRESS_LZO);
	}
	if (bAllTests || ParseParam(*Params, TEXT("speedtest")))
	{
		CompressionTests.AddItem(COMPRESS_LZO | COMPRESS_BiasSpeed);
	}
	if (bAllTests || ParseParam(*Params, TEXT("sizetest")))
	{
		CompressionTests.AddItem(COMPRESS_LZO | COMPRESS_BiasMemory);
	}
#else
	if (bAllTests || ParseParam(*Params, TEXT("lzxtest")))
	{
		CompressionTests.AddItem(COMPRESS_LZX);
	}
	if (bAllTests || ParseParam(*Params, TEXT("lzotest")))
	{
		CompressionTests.AddItem(COMPRESS_LZO);
	}
	if (bAllTests || ParseParam(*Params, TEXT("lzospeedtest")))
	{
		CompressionTests.AddItem(COMPRESS_LZO | COMPRESS_BiasSpeed);
	}
	if (bAllTests || ParseParam(*Params, TEXT("lzosizetest")))
	{
		CompressionTests.AddItem(COMPRESS_LZO | COMPRESS_BiasMemory);
	}
#endif

	// list of all files to compress
	TArray<FString> FilesToCompress;

	if (ParseParam(*Params, TEXT("allpackages")))
	{
		FilesToCompress = GPackageFileCache->GetPackageFileList();
	}
	else
	{
		// iterate over all passed in tokens looking for packages
		for (INT TokenIndex=0; TokenIndex<Tokens.Num(); TokenIndex++ )
		{
			FFilename PackageFilename;
			// See whether filename was found in cache.
			if (GPackageFileCache->FindPackageFile(*Tokens(TokenIndex), NULL, PackageFilename))
			{
				FilesToCompress.AddItem(*PackageFilename);
			}
		}
	}

	// keep overall stats
	QWORD TotalUncompressedSize = 0;
	QWORD TotalCompressedSize = 0;

	// Iterate over all files doing stuff.
	for (INT FileIndex = 0; FileIndex < FilesToCompress.Num(); FileIndex++)
	{
		for (INT TestIndex = 0; TestIndex < CompressionTests.Num(); TestIndex++)
		{
			DWORD UncompressedSize = 0;
			DWORD CompressedSize = 0;

			// run compression test
			RunTest(FilesToCompress(FileIndex), (ECompressionFlags)CompressionTests(TestIndex), UncompressedSize, CompressedSize);

			// update stats
			TotalUncompressedSize += UncompressedSize;
			TotalCompressedSize += CompressedSize;
		}
	}

	SET_WARN_COLOR(COLOR_YELLOW);
	warnf(TEXT(""));
	warnf(TEXT(""));
	warnf(TEXT("OVERALL STATS"));
	CLEAR_WARN_COLOR();
	warnf(TEXT("  Total Uncompressed:    %.3fMB"), (FLOAT)TotalUncompressedSize / (1024.0f * 1024.0f));
	warnf(TEXT("  Total Compressed:      %.3fMB"), (FLOAT)TotalCompressedSize / (1024.0f * 1024.0f));
	warnf(TEXT("  Total Ratio:           %.3f%%"), ((FLOAT)TotalCompressedSize / (FLOAT)TotalUncompressedSize) * 100.0f);

	return 0;
}
IMPLEMENT_CLASS(UTestCompressionCommandlet);

INT UPIEToNormalCommandlet::Main( const FString & Params )
{
	// parse the command line
	TArray<FString> Tokens;
	TArray<FString> Switches;
	const TCHAR * Parms = *Params;
	ParseCommandLine( Parms, Tokens, Switches );

	// validate the input
	FString MapPath;
	FString OutputPath;
	if (Tokens.Num() > 0)
	{
		GPackageFileCache->FindPackageFile(*Tokens(0), NULL, MapPath);
	}
	else
	{
		warnf(TEXT("No map specified:\n\tPIEToNormal InputPIEMap [OptionalOutputPath]\n\tNote: If no output specified, the input will be saved over."));
		return 1;
	}

	// get where we want to write to
	if (Tokens.Num() > 1)
	{
		OutputPath = Tokens(1);
	}
	else
	{
		OutputPath = MapPath;
	}

	UPackage* Package = UObject::LoadPackage(NULL, *MapPath, 0);
	if (!Package)
	{
		warnf(TEXT("File %s not found"), *MapPath);
		return 1;
	}

	// make sure there's a world in it (ie a map)
	UWorld* World = FindObject<UWorld>(Package, TEXT("TheWorld"));
	if (World == NULL || (Package->PackageFlags & PKG_PlayInEditor) == 0)
	{
		warnf(TEXT("Package %s was not a map saved via Play In Editor"), *MapPath);
		return 1;
	}

	// first, strip PIE flag
	Package->PackageFlags &= ~PKG_PlayInEditor;

	// next, undo the PIE changes to streaming levels
	AWorldInfo* WorldInfo = GWorld->GetWorldInfo();
	for (INT LevelIndex=0; LevelIndex<WorldInfo->StreamingLevels.Num(); LevelIndex++)
	{
		ULevelStreaming* StreamingLevel = WorldInfo->StreamingLevels(LevelIndex);
		// is it a used streaming level?
		if (StreamingLevel && StreamingLevel->PackageName != NAME_None)
		{
			// cache the package name
			FString StreamingPackageName = StreamingLevel->PackageName.ToString();

#if !UE3_RETAIL_TD
			check(StreamingPackageName.StartsWith(PLAYWORLD_PACKAGE_PREFIX));
#endif

			// strip off the PIE prefix
			StreamingLevel->PackageName = FName(*StreamingPackageName.Right(StreamingPackageName.Len() - appStrlen(PLAYWORLD_PACKAGE_PREFIX)));
		}
	}


	// delete the play from here teleporter
	for (TObjectIterator<ATeleporter> It; It; ++It)
	{
		// is it the special teleporter?
		if (It->Tag == TEXT("PlayWorldStart"))
		{
			// if so, remove it from nav list and destroy it
			World->PersistentLevel->RemoveFromNavList(*It);
			World->DestroyActor(*It);
			break;
		}
	}

	// save the result
	if (!SavePackageHelper(Package, OutputPath))
	{
		warnf(TEXT("Failed to save to output pacakge %s"), *OutputPath);
	}


	return 0;
}
IMPLEMENT_CLASS(UPIEToNormalCommandlet);

INT UListLoopingEmittersCommandlet::Main(const FString& Params)
{
	// Load all game script files.
	TArray<FString> PackageNames;
	appGetScriptPackageNames(PackageNames, SPT_NonNative, FALSE);
	extern void LoadPackageList(const TArray<FString>& PackageNames);
	LoadPackageList( PackageNames );

	// Find referenced looping emitters.
	for( TObjectIterator<UParticleSystem> It; It; ++It )
	{
		UParticleSystem* ParticleSystem = *It;

		UBOOL bIsInfinitelyLooping = FALSE;
		for( INT EmitterIndex=0; EmitterIndex<ParticleSystem->Emitters.Num(); EmitterIndex++ )
		{
			UParticleEmitter* ParticleEmitter = ParticleSystem->Emitters(EmitterIndex);
			if( ParticleEmitter )
			{
				for( INT LODIndex=0; LODIndex < ParticleEmitter->LODLevels.Num(); LODIndex++ )
				{
					UParticleLODLevel* ParticleLODLevel = ParticleEmitter->LODLevels(LODIndex);
					if( ParticleLODLevel && ParticleLODLevel->RequiredModule && ParticleLODLevel->RequiredModule->EmitterLoops == 0 )
					{
						bIsInfinitelyLooping = TRUE;
					}
				}
			}
		}

		if( bIsInfinitelyLooping )
		{
			warnf(NAME_Warning,TEXT("%s"),*ParticleSystem->GetFullName());
		}
	}

	return 0;
}

IMPLEMENT_CLASS(UListLoopingEmittersCommandlet);
