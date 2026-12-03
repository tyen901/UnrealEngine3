/**
 * USequence::ScriptLogf - diverts logging information to the dedicated logfile.
 */
VARARG_BODY(void, USequence::ScriptLogf, const TCHAR*, VARARG_NONE)
{
	if (LogFile != NULL)
	{
		FOutputDeviceFile *OutFile = (FOutputDeviceFile*)LogFile;
		INT		BufferSize	= 1024;
		TCHAR*	Buffer		= NULL;
		INT		Result		= -1;

		while(Result == -1)
		{
			appSystemFree(Buffer);
			Buffer = (TCHAR*) appSystemMalloc( BufferSize * sizeof(TCHAR) );
			GET_VARARGS_RESULT( Buffer, BufferSize, BufferSize-1, Fmt, Fmt, Result );
			BufferSize *= 2;
		};
		Buffer[Result] = 0;
		OutFile->Serialize( *FString::Printf(TEXT("[%2.3f] %s"),GWorld ? GWorld->GetWorldInfo()->TimeSeconds : 0.f,Buffer), NAME_Log );
		OutFile->Flush();
		appSystemFree( Buffer );
	}
}

VARARG_BODY(void, USequence::ScriptWarnf, const TCHAR*, VARARG_NONE)
{
	INT		BufferSize	= 1024;
	TCHAR*	Buffer		= NULL;
	INT		Result		= -1;

	while(Result == -1)
	{
		appSystemFree(Buffer);
		Buffer = (TCHAR*) appSystemMalloc( BufferSize * sizeof(TCHAR) );
		GET_VARARGS_RESULT( Buffer, BufferSize, BufferSize-1, Fmt, Fmt, Result );
		BufferSize *= 2;
	};
	Buffer[Result] = 0;
	// dump it to the main log as a warning
	debugf(NAME_Warning,Buffer);
	if (LogFile != NULL)
	{
		FOutputDeviceFile *OutFile = (FOutputDeviceFile*)LogFile;
		// dump it to the kismet log as well
		OutFile->Serialize(*FString::Printf(TEXT("[%2.3f] %s"),GWorld ? GWorld->GetWorldInfo()->TimeSeconds : 0.f,Buffer), NAME_Warning);
		OutFile->Flush();
	}
	// if enabled, send to the screen
	if (GEngine->bOnScreenKismetWarnings)
	{
		for (FLocalPlayerIterator It(GEngine); It; ++It)
		{
			if (It->Actor != NULL)
			{
				It->Actor->eventClientMessage(FString::Printf(TEXT("Kismet Warning: %s"), Buffer));
				break;
			}
		}
	}
	appSystemFree( Buffer );
}
