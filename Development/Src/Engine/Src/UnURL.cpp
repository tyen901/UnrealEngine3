/*=============================================================================
	UnURL.cpp: Various file-management functions.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

namespace
{
template<typename Archive, typename Url>
void ArchiveURLFields(Archive& Ar, Url& U)
{
    Ar << U.Protocol;
    Ar << U.Host;
    Ar << U.Map;
    Ar << U.Portal;
    Ar << U.Op;
    Ar << U.Port;
    Ar << U.Valid;
}
}

#if !defined(UE3_RETAIL_RECONSTRUCTION)

#include "EnginePrivate.h"

#if UE3_GENERIC_EDITOR
/*-----------------------------------------------------------------------------
	FURL Statics.
-----------------------------------------------------------------------------*/

// Variables.
FString FURL::DefaultProtocol;
FString FURL::DefaultName;
FString FURL::DefaultMap;
FString FURL::DefaultLocalMap;
FString FURL::DefaultLocalOptions;
FString FURL::DefaultTransitionMap;
FString FURL::DefaultHost;
FString FURL::DefaultPortal;
FString FURL::DefaultMapExt;
FString FURL::DefaultSaveExt;
FString FURL::AdditionalMapExt;
INT		FURL::DefaultPort=0;
INT		FURL::DefaultPeerPort=0;
UBOOL	FURL::bDefaultsInitialized=FALSE;

// Static init.
void FURL::StaticInit()
{
	if (!GIsUCCMake)
	{
		DefaultProtocol				= GConfig->GetStr( TEXT("URL"), TEXT("Protocol"),	GEngineIni );
		DefaultName					= GConfig->GetStr( TEXT("URL"), TEXT("Name"),		GEngineIni );
		// strip off any file extensions from map names
		DefaultMap					= FFilename(GConfig->GetStr( TEXT("URL"), TEXT("Map"),		GEngineIni )).GetBaseFilename();
		DefaultLocalMap				= FFilename(GConfig->GetStr( TEXT("URL"), TEXT("LocalMap"),	GEngineIni )).GetBaseFilename();
		DefaultLocalOptions			= FFilename(GConfig->GetStr( TEXT("URL"), TEXT("LocalOptions"),	GEngineIni ));
		DefaultTransitionMap		= FFilename(GConfig->GetStr( TEXT("URL"), TEXT("TransitionMap"), GEngineIni )).GetBaseFilename();
		DefaultHost					= GConfig->GetStr( TEXT("URL"), TEXT("Host"),		GEngineIni );
		DefaultPortal				= GConfig->GetStr( TEXT("URL"), TEXT("Portal"),		GEngineIni );
		DefaultMapExt				= GConfig->GetStr( TEXT("URL"), TEXT("MapExt"),		GEngineIni );
		DefaultSaveExt				= GConfig->GetStr( TEXT("URL"), TEXT("SaveExt"),	GEngineIni );
		AdditionalMapExt			= GConfig->GetStr( TEXT("URL"), TEXT("AdditionalMapExt"),	GEngineIni );

		FString Port;
		// Allow the command line to override the default port
		if (Parse(appCmdLine(),TEXT("Port="),Port) == FALSE)
		{
			Port = GConfig->GetStr( TEXT("URL"), TEXT("Port"), GEngineIni );
		}
		DefaultPort					= appAtoi( *Port );
		// Allow the command line to override the default peer port
		FString PeerPort;
		if (Parse(appCmdLine(),TEXT("PeerPort="),PeerPort) == FALSE)
		{
			PeerPort = GConfig->GetStr( TEXT("URL"), TEXT("PeerPort"), GEngineIni );
		}
		DefaultPeerPort				= appAtoi( *PeerPort );
		bDefaultsInitialized		= TRUE;
	}
}
void FURL::StaticExit()
{
	DefaultProtocol				= TEXT("");
	DefaultName					= TEXT("");
	DefaultMap					= TEXT("");
	DefaultLocalMap				= TEXT("");
	DefaultLocalOptions			= TEXT("");
	DefaultTransitionMap		= TEXT("");
	DefaultHost					= TEXT("");
	DefaultPortal				= TEXT("");
	DefaultMapExt				= TEXT("");
	DefaultSaveExt				= TEXT("");
	bDefaultsInitialized		= FALSE;
}


FArchive& operator<<( FArchive& Ar, FURL& U )
{
	ArchiveURLFields(Ar, U);
	return Ar;
}

/*-----------------------------------------------------------------------------
	Internal.
-----------------------------------------------------------------------------*/

static UBOOL ValidNetChar( const TCHAR* c )
{
	// NOTE: We purposely allow for SPACE characters inside URL strings, since we need to support player aliases
	//   on the URL that potentially have spaces in them.

	// @todo: Support true URL character encode/decode (e.g. %20 for spaces), so that we can be compliant with
	//   URL protocol specifications

	// NOTE: EQUALS characters (=) are not checked here because they're valid within fragments, but incoming
	//   option data should always be filtered of equals signs

	if( appStrchr( c, ':' ) || appStrchr( c, '/' ) ||		// : and / are for protocol and user/password info
		appStrchr( c, '?' ) || appStrchr( c, '#' ) )		// ? and # delimit fragments
	{
		return FALSE;
	}

	return TRUE;
}

/*-----------------------------------------------------------------------------
	Constructors.
-----------------------------------------------------------------------------*/

//
// Constuct a purely default, local URL from an optional filename.
//
FURL::FURL( const TCHAR* LocalFilename )
:	Protocol	( DefaultProtocol )
,	Host		( DefaultHost )
,	Port		( DefaultPort )
,	Op			()
,	Portal		( DefaultPortal )
,	Valid		( 1 )
{
	// strip off any extension from map name
	if (LocalFilename)
	{
		Map = FFilename(LocalFilename).GetBaseFilename();
	}
	else
	{
		Map = DefaultMap;
	}
}

//
// Helper function.
//
static inline TCHAR* HelperStrchr( TCHAR* Src, TCHAR A, TCHAR B )
{
	TCHAR* AA = appStrchr( Src, A );
	TCHAR* BB = appStrchr( Src, B );
	return (AA && (!BB || AA<BB)) ? AA : BB;
}


/**
 * Static: Removes any special URL characters from the specified string
 *
 * @param Str String to be filtered
 */
void FURL::FilterURLString( FString& Str )
{
	FString NewString;
	for( INT CurCharIndex = 0; CurCharIndex < Str.Len(); ++CurCharIndex )
	{
		const TCHAR CurChar = Str[ CurCharIndex ];

		if( CurChar != ':' && CurChar != '?' && CurChar != '/' && CurChar != '#' && CurChar != '=' )
		{
			NewString.AppendChar( Str[ CurCharIndex ] );
		}
	}

	Str = NewString;
}




//
// Construct a URL from text and an optional relative base.
//
FURL::FURL( FURL* Base, const TCHAR* TextURL, ETravelType Type )
:	Protocol	( DefaultProtocol )
,	Host		( DefaultHost )
,	Port		( DefaultPort )
,	Map			( DefaultMap )
,	Op			()
,	Portal		( DefaultPortal )
,	Valid		( 1 )
{
	check(TextURL);

	if( !bDefaultsInitialized )
	{
		FURL::StaticInit();
		Protocol = DefaultProtocol;
		Host = DefaultHost;
		Port = DefaultPort;
		Map = DefaultMap;
		Portal = DefaultPortal;
	}

	// Make a copy.
	const INT URLLength = appStrlen(TextURL);
	TCHAR* TempURL = (TCHAR*)appAlloca((URLLength+1)*sizeof(TCHAR));
	TCHAR* URL = TempURL;

	appStrcpy( TempURL, URLLength + 1, TextURL );

	// Copy Base.
	if( Type==TRAVEL_Relative )
	{
		check(Base);
		Protocol = Base->Protocol;
		Host     = Base->Host;
		Map      = Base->Map;
		Portal   = Base->Portal;
		Port     = Base->Port;
	}
	if( Type==TRAVEL_Relative || Type==TRAVEL_Partial )
	{
		check(Base);
		for( INT i=0; i<Base->Op.Num(); i++ )
		{
			if
			(	appStricmp(*Base->Op(i),TEXT("PUSH"))!=0
			&&	appStricmp(*Base->Op(i),TEXT("POP" ))!=0
			&&	appStricmp(*Base->Op(i),TEXT("PEER"))!=0
			&&	appStricmp(*Base->Op(i),TEXT("LOAD"))!=0
			&&	appStricmp(*Base->Op(i),TEXT("QUIET"))!=0 )
				new(Op)FString(Base->Op(i));
		}
	}

	// Skip leading blanks.
	while( *URL == ' ' )
		URL++;

	// Options.
	TCHAR* s = HelperStrchr(URL,'?','#');
	if( s )
	{
		TCHAR OptionChar=*s, NextOptionChar=0;
		*s++ = 0;
		do
		{
			TCHAR* t = HelperStrchr(s,'?','#');
			if( t )
			{
				NextOptionChar = *t;
				*t++ = 0;
			}
			if( !ValidNetChar( s ) )
			{
				*this = FURL();
				Valid = 0;
				return;
			}
			if( OptionChar=='?' )
				AddOption( s );
			else
				Portal = s;
			s = t;
			OptionChar = NextOptionChar;
		} while( s );
	}

	// Handle pure filenames.
	UBOOL FarHost=0;
	UBOOL FarMap=0;
	if( appStrlen(URL)>2 && URL[1]==':' )
	{
		// Pure filename.
		Protocol = DefaultProtocol;
		Host = DefaultHost;
		Map = URL;
		Portal = DefaultPortal;
		URL = NULL;
		FarHost = 1;
		FarMap = 1;
		Host = TEXT("");
	}
	else
	{
		// Parse protocol.
		if
		(	(appStrchr(URL,':')!=NULL)
		&&	(appStrchr(URL,':')>URL+1)
		&&	(appStrchr(URL,'.')==NULL || appStrchr(URL,':')<appStrchr(URL,'.')) )
		{
			TCHAR* ss = URL;
			URL      = appStrchr(URL,':');
			*URL++   = 0;
			Protocol = ss;
		}

		// Parse optional leading slashes.
		if( *URL=='/' )
		{
			URL++;
			if( *URL++ != '/' )
			{
				*this = FURL();
				Valid = 0;
				return;
			}
			FarHost = 1;
			Host = TEXT("");
		}

		// Parse optional host name and port.
		const TCHAR* Dot = appStrchr(URL,'.');
		if
		(	(Dot)
		&&	(Dot-URL>0)
		&&	(appStrnicmp( Dot+1,*DefaultMapExt,  DefaultMapExt .Len() )!=0 || appIsAlnum(Dot[DefaultMapExt .Len()+1]) )
		&&	(appStrnicmp( Dot+1,*AdditionalMapExt, AdditionalMapExt.Len() )!=0 || appIsAlnum(Dot[AdditionalMapExt.Len()+1]) )
		&&	(appStrnicmp( Dot+1,*DefaultSaveExt, DefaultSaveExt.Len() )!=0 || appIsAlnum(Dot[DefaultSaveExt.Len()+1]) )
		&&	(appStrnicmp( Dot+1,TEXT("demo"), 4 ) != 0 || appIsAlnum(Dot[5])) )
		{
			TCHAR* ss = URL;
			URL     = appStrchr(URL,'/');
			if( URL )
				*URL++ = 0;
			TCHAR* t = appStrchr(ss,':');
			if( t )
			{
				// Port.
				*t++ = 0;
				Port = appAtoi( t );
			}
			Host = ss;
			if( appStricmp(*Protocol,*DefaultProtocol)==0 )
				Map = DefaultMap;
			else
				Map = TEXT("");
			FarHost = 1;
		}
	}

	// Copy existing options which aren't in current URL
	if( Type==TRAVEL_Absolute && Base && IsInternal())
	{
		for( INT i=0; i<Base->Op.Num(); i++ )
		{
			if
			(	appStrnicmp(*Base->Op(i),TEXT("Name="),5)==0
			||	appStrnicmp(*Base->Op(i),TEXT("Team=" ),5)==0
			||	appStrnicmp(*Base->Op(i),TEXT("Class="),6)==0
			||	appStrnicmp(*Base->Op(i),TEXT("Skin="),5)==0
			||	appStrnicmp(*Base->Op(i),TEXT("Face="),5)==0
			||	appStrnicmp(*Base->Op(i),TEXT("Voice="),6 )==0
			||	appStrnicmp(*Base->Op(i),TEXT("OverrideClass="),14)==0 )
			{
				const FString& BaseOption = Base->Op(i);
				FString OptionName;

				INT Pos = BaseOption.InStr(TEXT("="));
				if ( Pos != INDEX_NONE )
				{
					OptionName = BaseOption.Left(Pos);
				}
				else
				{
					OptionName = BaseOption;
				}

				if ( !appStrcmp(GetOption(*OptionName, TEXT("")), TEXT("")) )
				{
					debugf(NAME_DevNet, TEXT("URL: Adding default option %s"), *BaseOption );
					Op.AddItem(BaseOption);
				}
			}
		}
	}

	// Parse optional map and teleporter.
	if( URL && *URL )
	{
		if(IsInternal())
		{
			// Portal.
			FarMap = 1;
			TCHAR* t = appStrchr(URL,'/');
			if( t )
			{
				// Trailing slash.
				*t++ = 0;
				TCHAR* u = appStrchr(t,'/');
				if( u )
				{
					*u++ = 0;
					if( *u != 0 )
					{
						*this = FURL();
						Valid = 0;
						return;
					}
				}

				// Portal name.
				Portal = t;
			}
		}

		// Map.
		Map = URL;
	}

	// Validate everything.
	if
	(	!ValidNetChar(*Protocol  )
	||	!ValidNetChar(*Host      )
	//||	!ValidNetChar(*Map       )
	||	!ValidNetChar(*Portal    )
	||	(!FarHost && !FarMap && !Op.Num()) )
	{
		*this = FURL();
		Valid = 0;
		return;
	}

	// Success.
}

/*-----------------------------------------------------------------------------
	Conversion to text.
-----------------------------------------------------------------------------*/

//
// Convert this URL to text.
//
FString FURL::String( UBOOL FullyQualified ) const
{
	FString Result;

	// Emit protocol.
	if( Protocol!=DefaultProtocol || FullyQualified )
	{
		Result += Protocol;
		Result += TEXT(":");
		if( Host!=DefaultHost )
			Result += TEXT("//");
	}

	// Emit host.
	if( Host!=DefaultHost || Port!=DefaultPort )
	{
		Result += Host;
		if( Port!=DefaultPort )
		{
			Result += TEXT(":");
			Result += FString::Printf( TEXT("%i"), Port );
		}
		Result += TEXT("/");
	}

	// Emit map.
	if( Map.Len() > 0 )
		Result += Map;

	// Emit options.
	for( INT i=0; i<Op.Num(); i++ )
	{
		Result += TEXT("?");
		Result += Op(i);
	}

	// Emit portal.
	if( Portal.Len() > 0 )
	{
		Result += TEXT("#");
		Result += Portal;
	}

	return Result;
}

/*-----------------------------------------------------------------------------
	Informational.
-----------------------------------------------------------------------------*/

//
// Return whether this URL corrsponds to an internal object, i.e. an Unreal
// level which this app can try to connect to locally or on the net. If this
// is fals, the URL refers to an object that a remote application like Internet
// Explorer can execute.
//
UBOOL FURL::IsInternal() const
{
	return Protocol==DefaultProtocol;
}

//
// Return whether this URL corresponds to an internal object on this local
// process. In this case, no Internet use is necessary.
//
UBOOL FURL::IsLocalInternal() const
{
	return IsInternal() && Host.Len()==0;
}

//
// Add a unique option to the URL, replacing any existing one.
//
void FURL::AddOption( const TCHAR* Str )
{
	INT Match = appStrchr(Str, '=') ? (appStrchr(Str, '=') - Str) : appStrlen(Str);
	INT i;
	for (i = 0; i < Op.Num(); i++)
	{
		if (appStrnicmp(*Op(i), Str, Match) == 0 && ((*Op(i))[Match] == '=' || (*Op(i))[Match] == '\0'))
		{
			break;
		}
	}
	if (i == Op.Num())
	{
		new(Op) FString(Str);
	}
	else
	{
		Op(i) = Str;
	}
}


//
// Remove an option from the URL
//
void FURL::RemoveOption( const TCHAR* Key, const TCHAR* Section, const TCHAR* Filename )
{
	if ( !Key )
		return;

	if ( !Filename )
		Filename = GGameIni;

	for ( INT i = Op.Num() - 1; i >= 0; i-- )
	{
		if ( Op(i).Left(appStrlen(Key)) == Key )
		{
			FConfigSection* Sec = GConfig->GetSectionPrivate( Section ? Section : TEXT("DefaultPlayer"), 0, 0, Filename );
			if ( Sec )
			{
				if (Sec->Remove( Key ) > 0)
					GConfig->Flush( 0, Filename );
			}

			Op.Remove(i);
		}
	}
}

//
// Load URL from config.
//
void FURL::LoadURLConfig( const TCHAR* Section, const TCHAR* Filename )
{
	TArray<FString> Options;
	GConfig->GetSection( Section, Options, Filename );
	for( INT i=0;i<Options.Num();i++ )
		AddOption( *Options(i) );
}

//
// Save URL to config.
//
void FURL::SaveURLConfig( const TCHAR* Section, const TCHAR* Item, const TCHAR* Filename ) const
{
	for( INT i=0; i<Op.Num(); i++ )
	{
		TCHAR Temp[1024];
		appStrcpy( Temp, *Op(i) );
		TCHAR* Value = appStrchr(Temp,'=');
		if( Value )
		{
			*Value++ = 0;
			if( appStricmp(Temp,Item)==0 )
				GConfig->SetString( Section, Temp, Value, Filename );
		}
	}
}

//
// See if the URL contains an option string.
//
UBOOL FURL::HasOption( const TCHAR* Test ) const
{
	return GetOption( Test, NULL ) != NULL;
}

const TCHAR* FURL::GetOption( const TCHAR* Match, const TCHAR* Default ) const
{
	const INT Len = appStrlen(Match);

	if( Len > 0 )
	{
		for( INT i = 0; i < Op.Num(); i++ )
		{
			const TCHAR* s = *Op(i);
			if( appStrnicmp( s, Match, Len ) == 0 )
			{
				if (s[Len-1] == '=' || s[Len] == '=' || s[Len] == '\0')
				{
					return s + Len;
				}
			}
		}
	}

	return Default;
}

/*-----------------------------------------------------------------------------
	Comparing.
-----------------------------------------------------------------------------*/

//
// Compare two URL's to see if they refer to the same exact thing.
//
UBOOL FURL::operator==( const FURL& Other ) const
{
	if
	(	Protocol	!= Other.Protocol
	||	Host		!= Other.Host
	||	Map			!= Other.Map
	||	Port		!= Other.Port
	||  Op.Num()    != Other.Op.Num() )
		return 0;

	for( INT i=0; i<Op.Num(); i++ )
		if( Op(i) != Other.Op(i) )
			return 0;

	return 1;
}

#else
FString FURL::DefaultProtocol;
FString FURL::DefaultName;
FString FURL::DefaultMap;
FString FURL::DefaultLocalMap;
FString FURL::DefaultLocalOptions;
FString FURL::DefaultTransitionMap;
FString FURL::DefaultHost;
FString FURL::DefaultPortal;
FString FURL::DefaultMapExt;
FString FURL::DefaultSaveExt;
FString FURL::AdditionalMapExt;
INT FURL::DefaultPort = 0;
INT FURL::DefaultPeerPort = 0;
UBOOL FURL::bDefaultsInitialized = FALSE;

void FURL::StaticInit()
{
    const TCHAR* const Section = TEXT("URL");
    DefaultProtocol = GConfig->GetStr(Section, TEXT("Protocol"), GEngineIni);
    DefaultName = GConfig->GetStr(Section, TEXT("Name"), GEngineIni);
    DefaultMap = FFilename(GConfig->GetStr(Section, TEXT("Map"), GEngineIni)).GetBaseFilename();
    DefaultLocalMap = FFilename(GConfig->GetStr(Section, TEXT("LocalMap"), GEngineIni)).GetBaseFilename();
    DefaultTransitionMap = FFilename(GConfig->GetStr(Section, TEXT("TransitionMap"), GEngineIni)).GetBaseFilename();
    DefaultHost = GConfig->GetStr(Section, TEXT("Host"), GEngineIni);
    DefaultPortal = GConfig->GetStr(Section, TEXT("Portal"), GEngineIni);
    DefaultMapExt = GConfig->GetStr(Section, TEXT("MapExt"), GEngineIni);
    DefaultSaveExt = GConfig->GetStr(Section, TEXT("SaveExt"), GEngineIni);

    FString Port;
    if (!Parse(appCmdLine(), TEXT("Port="), Port))
    {
        Port = GConfig->GetStr(Section, TEXT("Port"), GEngineIni);
    }
    DefaultPort = appAtoi(*Port);
    bDefaultsInitialized = TRUE;
}

void FURL::StaticExit()
{
    DefaultProtocol.Empty();
    DefaultName.Empty();
    DefaultMap.Empty();
    DefaultLocalMap.Empty();
    DefaultTransitionMap.Empty();
    DefaultHost.Empty();
    DefaultPortal.Empty();
    DefaultMapExt.Empty();
    DefaultSaveExt.Empty();
    bDefaultsInitialized = FALSE;
}

namespace
{
TCHAR* FindURLFragment(TCHAR* Text)
{
    TCHAR* Option = appStrchr(Text, '?');
    TCHAR* Portal = appStrchr(Text, '#');
    return Option && (!Portal || Option < Portal) ? Option : Portal;
}

UBOOL ValidURLFragment(const TCHAR* Text)
{
    return !appStrchr(Text, ':') && !appStrchr(Text, '/') && !appStrchr(Text, '?') && !appStrchr(Text, '#');
}

UBOOL HasURLExtension(const TCHAR* Suffix, const TCHAR* Extension, INT Length)
{
    return appStrnicmp(Suffix, Extension, Length) == 0 && !appIsAlnum(Suffix[Length]);
}

UBOOL IsTransientURLOption(const TCHAR* Option)
{
    const TCHAR* const Transient[] = { TEXT("PUSH"), TEXT("POP"), TEXT("PEER"), TEXT("LOAD"), TEXT("QUIET") };
    for (const TCHAR* Key : Transient)
    {
        if (appStricmp(Option, Key) == 0)
        {
            return TRUE;
        }
    }
    return FALSE;
}

UBOOL IsPlayerURLOption(const TCHAR* Option)
{
    const TCHAR* const Player[] = {
        TEXT("Name="), TEXT("Team="), TEXT("Class="), TEXT("Skin="), TEXT("Face="), TEXT("Voice="), TEXT("OverrideClass=")
    };
    for (const TCHAR* Key : Player)
    {
        if (appStrnicmp(Option, Key, appStrlen(Key)) == 0)
        {
            return TRUE;
        }
    }
    return FALSE;
}
}

FURL::FURL(const TCHAR* LocalFilename)
    : Protocol(DefaultProtocol), Host(DefaultHost), Port(DefaultPort),
      Map(LocalFilename ? FFilename(LocalFilename).GetBaseFilename() : DefaultMap),
      Portal(DefaultPortal), Valid(TRUE)
{
}

FURL::FURL(FURL* Base, const TCHAR* TextURL, ETravelType Type)
    : FURL()
{
    if (!bDefaultsInitialized)
    {
        StaticInit();
        *this = FURL();
    }

    const auto Invalidate = [this]()
    {
        *this = FURL();
        Valid = FALSE;
    };

    check(TextURL);
    check(Type == TRAVEL_Absolute || Base);
    if (Type == TRAVEL_Relative)
    {
        Protocol = Base->Protocol;
        Host = Base->Host;
        Port = Base->Port;
        Map = Base->Map;
        Portal = Base->Portal;
    }
    if (Type == TRAVEL_Relative || Type == TRAVEL_Partial)
    {
        for (INT Index = 0; Index < Base->Op.Num(); ++Index)
        {
            const FString& Option = Base->Op(Index);
            if (!IsTransientURLOption(*Option))
            {
                Op.AddItem(Option);
            }
        }
    }

    const INT Length = appStrlen(TextURL) + 1;
    TCHAR* URL = static_cast<TCHAR*>(appAlloca(Length * sizeof(TCHAR)));
    appStrcpy(URL, Length, TextURL);
    while (*URL == ' ')
    {
        ++URL;
    }

    for (TCHAR* Fragment = FindURLFragment(URL); Fragment;)
    {
        const TCHAR Delimiter = *Fragment;
        *Fragment++ = 0;
        TCHAR* Next = FindURLFragment(Fragment);
        const TCHAR NextDelimiter = Next ? *Next : 0;
        if (Next)
        {
            *Next = 0;
        }
        if (!ValidURLFragment(Fragment))
        {
            Invalidate();
            return;
        }
        if (Delimiter == '?')
        {
            AddOption(Fragment);
        }
        else
        {
            Portal = Fragment;
        }
        if (Next)
        {
            *Next = NextDelimiter;
        }
        Fragment = Next;
    }

    UBOOL bFoundHost = FALSE;
    UBOOL bFoundMap = FALSE;
    if (appStrlen(URL) > 2 && URL[1] == ':')
    {
        Protocol = DefaultProtocol;
        Host.Empty();
        Map = URL;
        Portal = DefaultPortal;
        URL = NULL;
        bFoundHost = bFoundMap = TRUE;
    }
    else
    {
        TCHAR* Colon = appStrchr(URL, ':');
        const TCHAR* Dot = appStrchr(URL, '.');
        if (Colon && Colon > URL + 1 && (!Dot || Colon < Dot))
        {
            *Colon = 0;
            Protocol = URL;
            URL = Colon + 1;
        }
        if (*URL == '/')
        {
            if (URL[1] != '/')
            {
                Invalidate();
                return;
            }
            URL += 2;
            Host.Empty();
            bFoundHost = TRUE;
        }

        Dot = appStrchr(URL, '.');
        if (Dot && Dot > URL &&
            !HasURLExtension(Dot + 1, *DefaultMapExt, DefaultMapExt.Len()) &&
            !HasURLExtension(Dot + 1, *DefaultSaveExt, DefaultSaveExt.Len()) &&
            !HasURLExtension(Dot + 1, TEXT("demo"), 4))
        {
            TCHAR* Authority = URL;
            URL = appStrchr(Authority, '/');
            if (URL)
            {
                *URL++ = 0;
            }
            if (TCHAR* PortDelimiter = appStrchr(Authority, ':'))
            {
                *PortDelimiter++ = 0;
                Port = appAtoi(PortDelimiter);
            }
            Host = Authority;
            Map = IsInternal() ? DefaultMap : FString();
            bFoundHost = TRUE;
        }
    }

    if (Type == TRAVEL_Absolute && Base && IsInternal())
    {
        for (INT Index = 0; Index < Base->Op.Num(); ++Index)
        {
            const FString& Option = Base->Op(Index);
            if (IsPlayerURLOption(*Option))
            {
                const FString Key = Option.Left(Option.InStr(TEXT("=")));
                if (!*GetOption(*Key, TEXT("")))
                {
                    Op.AddItem(Option);
                }
            }
        }
    }

    if (URL && *URL)
    {
        if (IsInternal())
        {
            bFoundMap = TRUE;
            if (TCHAR* Separator = appStrchr(URL, '/'))
            {
                *Separator++ = 0;
                if (TCHAR* Ending = appStrchr(Separator, '/'))
                {
                    if (Ending[1])
                    {
                        Invalidate();
                        return;
                    }
                    *Ending = 0;
                }
                Portal = Separator;
            }
        }
        Map = URL;
    }

    if (!ValidURLFragment(*Protocol) || !ValidURLFragment(*Host) || !ValidURLFragment(*Portal) ||
        (!bFoundHost && !bFoundMap && !Op.Num()))
    {
        Invalidate();
    }
}

void FURL::FilterURLString(FString& Str)
{
    FString Filtered;
    for (INT Index = 0; Index < Str.Len(); ++Index)
    {
        const TCHAR C = Str[Index];
        if (C != ':' && C != '?' && C != '/' && C != '#' && C != '=')
        {
            Filtered.AppendChar(C);
        }
    }
    Str = Filtered;
}

UBOOL FURL::IsInternal() const
{
    return appStricmp(*Protocol, *DefaultProtocol) == 0;
}

UBOOL FURL::IsLocalInternal() const
{
    return IsInternal() && Host.IsEmpty();
}

FString FURL::String(UBOOL FullyQualified) const
{
    FString Result;
    const UBOOL bHasHost = appStricmp(*Host, *DefaultHost) != 0;
    if (FullyQualified || !IsInternal())
    {
        Result += Protocol;
        Result += TEXT(":");
        if (bHasHost)
        {
            Result += TEXT("//");
        }
    }
    if (bHasHost || Port != DefaultPort)
    {
        Result += Host;
        if (Port != DefaultPort)
        {
            Result += FString::Printf(TEXT(":%i"), Port);
        }
        Result += TEXT("/");
    }
    Result += Map;
    for (INT Index = 0; Index < Op.Num(); ++Index)
    {
        Result += TEXT("?");
        Result += Op(Index);
    }
    if (!Portal.IsEmpty())
    {
        Result += TEXT("#");
        Result += Portal;
    }
    return Result;
}

UBOOL FURL::operator==(const FURL& Other) const
{
    if (Protocol != Other.Protocol || Host != Other.Host || Port != Other.Port ||
        Map != Other.Map || Op.Num() != Other.Op.Num())
    {
        return FALSE;
    }
    for (INT Index = 0; Index < Op.Num(); ++Index)
    {
        if (Op(Index) != Other.Op(Index))
        {
            return FALSE;
        }
    }
    return TRUE;
}

void FURL::AddOption(const TCHAR* Option)
{
    const TCHAR* Equals = appStrchr(Option, '=');
    const INT MatchLength = Equals ? static_cast<INT>(Equals - Option) + 1 : appStrlen(Option) + 1;
    for (INT Index = 0; Index < Op.Num(); ++Index)
    {
        if (appStrnicmp(*Op(Index), Option, MatchLength) == 0)
        {
            Op(Index) = Option;
            return;
        }
    }
    Op.AddItem(FString(Option));
}

UBOOL FURL::HasOption(const TCHAR* Test) const
{
    return GetOption(Test, NULL) != NULL;
}

const TCHAR* FURL::GetOption(const TCHAR* Match, const TCHAR* Default) const
{
    const INT Length = appStrlen(Match);
    for (INT Index = 0; Index < Op.Num(); ++Index)
    {
        const TCHAR* Option = *Op(Index);
        if (appStrnicmp(Option, Match, Length) == 0)
        {
            return Option + Length;
        }
    }
    return Default;
}

void FURL::LoadURLConfig(const TCHAR* Section, const TCHAR* Filename)
{
    TArray<FString> Options;
    GConfig->GetSection(Section, Options, Filename);
    for (INT Index = 0; Index < Options.Num(); ++Index)
    {
        AddOption(*Options(Index));
    }
}

void FURL::SaveURLConfig(const TCHAR* Section, const TCHAR* Item, const TCHAR* Filename) const
{
    for (INT Index = 0; Index < Op.Num(); ++Index)
    {
        const FString& Option = Op(Index);
        const INT Equals = Option.InStr(TEXT("="));
        if (Equals != INDEX_NONE)
        {
            const FString Key = Option.Left(Equals);
            if (appStricmp(*Key, Item) == 0)
            {
                GConfig->SetString(Section, *Key, *Option + Equals + 1, Filename);
            }
        }
    }
}

void FURL::RemoveOption(const TCHAR* Key, const TCHAR* Section, const TCHAR* Filename)
{
    if (!Key)
    {
        return;
    }
    if (!Filename)
    {
        Filename = GGameIni;
    }
    const INT Length = appStrlen(Key);
    for (INT Index = Op.Num() - 1; Index >= 0; --Index)
    {
        if (Op(Index).Left(Length) == Key)
        {
            FConfigSection* Config = GConfig->GetSectionPrivate(
                Section ? Section : TEXT("DefaultPlayer"), FALSE, FALSE, Filename);
            if (Config && Config->Remove(Key))
            {
                GConfig->Flush(FALSE, Filename);
            }
            Op.Remove(Index);
        }
    }
}

FArchive& operator<<(FArchive& Ar, FURL& U)
{
    ArchiveURLFields(Ar, U);
    return Ar;
}

#endif

#else

#include "UnURL.h"

#include "UnConfig.h"
#include "UnArcMemory.h"

#include <algorithm>
#include <cassert>
#include <cwchar>
#include <limits>

namespace UE3::Engine
{
namespace
{
std::wstring_view NullTerminated(std::wstring_view Text)
{
    return Text.substr(0, Text.find(L'\0'));
}

bool HasPrefix(std::wstring_view Text, std::wstring_view Prefix)
{
    if (Prefix.empty())
        return true;
    if (Text.size() < Prefix.size())
        return false;
#ifdef _WIN32
    return ::_wcsnicmp(Text.data(), Prefix.data(), Prefix.size()) == 0;
#else
    return ::wcsncasecmp(Text.data(), Prefix.data(), Prefix.size()) == 0;
#endif
}

bool EqualInsensitive(std::wstring_view A, std::wstring_view B)
{
    return A.size() == B.size() && HasPrefix(A, B);
}

std::wstring_view BaseFilename(std::wstring_view Path)
{
    if (const auto Sep = Path.find_last_of(L"/\\"); Sep != Path.npos)
        Path.remove_prefix(Sep + 1);
    return Path.substr(0, Path.rfind(L'.'));
}

std::int32_t Decimal(std::wstring_view Text)
{
    const std::wstring Value(Text);
#ifdef _WIN32
    return ::_wtoi(Value.c_str());
#else
    return static_cast<std::int32_t>(std::clamp(std::wcstol(Value.c_str(), nullptr, 10),
        static_cast<long>(std::numeric_limits<std::int32_t>::min()),
        static_cast<long>(std::numeric_limits<std::int32_t>::max())));
#endif
}

std::wstring WideString(std::u16string_view Text)
{
    return {Text.begin(), Text.end()};
}

std::wstring ConfigValue(const Core::FConfigFile& Config, std::u16string_view Key)
{
    if (const auto* Value = Config.FindString(u"URL", Key))
        return WideString(*Value);
    return {};
}

bool ValidNetText(std::wstring_view Text)
{
    return Text.find_first_of(L":/?#") == Text.npos;
}

bool IsUnrealAlphanumeric(wchar_t C)
{
    return (C >= L'0' && C <= L'9') || (C >= L'A' && C <= L'Z') || (C >= L'a' && C <= L'z') ||
        (C >= L'\u00c0' && C <= L'\u00ff') || C == static_cast<wchar_t>(0x8c) ||
        C == static_cast<wchar_t>(0x9c) || C == static_cast<wchar_t>(0x9f);
}

bool HasFileExtension(std::wstring_view Tail, std::wstring_view Extension)
{
    return HasPrefix(Tail, Extension) &&
        (Tail.size() == Extension.size() || !IsUnrealAlphanumeric(Tail[Extension.size()]));
}

bool IsTransientTravelOption(std::wstring_view Option)
{
    constexpr std::wstring_view Transient[] = {L"PUSH", L"POP", L"PEER", L"LOAD", L"QUIET"};
    return std::ranges::any_of(Transient, [Option](auto Key) { return EqualInsensitive(Option, Key); });
}

bool IsAbsolutePlayerOption(std::wstring_view Option)
{
    constexpr std::wstring_view Player[] = {L"Name=", L"Team=", L"Class=", L"Skin=", L"Face=", L"Voice=", L"OverrideClass="};
    return std::ranges::any_of(Player, [Option](auto Key) { return HasPrefix(Option, Key); });
}

template<class Options>
auto FindOption(Options& List, std::wstring_view Match)
{
    return std::ranges::find_if(List, [Match](std::wstring_view Option) { return HasPrefix(Option, Match); });
}
}

UrlDefaults UrlDefaults::FromEngineConfig(const Core::FConfigFile& Config, std::optional<std::wstring_view> PortOverride)
{
    UrlDefaults Defaults;
    Defaults.Protocol = ConfigValue(Config, u"Protocol");
    Defaults.Name = ConfigValue(Config, u"Name");
    Defaults.Map = BaseFilename(ConfigValue(Config, u"Map"));
    Defaults.LocalMap = BaseFilename(ConfigValue(Config, u"LocalMap"));
    Defaults.TransitionMap = BaseFilename(ConfigValue(Config, u"TransitionMap"));
    Defaults.Host = ConfigValue(Config, u"Host");
    Defaults.Portal = ConfigValue(Config, u"Portal");
    Defaults.MapExt = ConfigValue(Config, u"MapExt");
    Defaults.SaveExt = ConfigValue(Config, u"SaveExt");
    Defaults.Port = PortOverride ? Decimal(*PortOverride) : Decimal(ConfigValue(Config, u"Port"));
    return Defaults;
}

FURL::FURL(const UrlDefaults& Defaults, std::optional<std::wstring_view> Filename)
    : Protocol(Defaults.Protocol), Host(Defaults.Host), Port(Defaults.Port),
      Map(Filename ? BaseFilename(NullTerminated(*Filename)) : std::wstring_view(Defaults.Map)), Portal(Defaults.Portal)
{
}

FURL::FURL(const UrlDefaults& Defaults, const FURL* Base, std::wstring_view Address, ETravelType Travel)
    : FURL(Defaults)
{
    const auto Invalidate = [&]
    {
        *this = FURL(Defaults);
        Valid = false;
    };

    Address = NullTerminated(Address);
    assert(Travel == ETravelType::Absolute || Base != nullptr);
    if (Travel == ETravelType::Relative)
    {
        Protocol = Base->Protocol;
        Host = Base->Host;
        Port = Base->Port;
        Map = Base->Map;
        Portal = Base->Portal;
    }
    if (Travel != ETravelType::Absolute)
        for (const auto& Option : Base->Op)
            if (!IsTransientTravelOption(Option))
                Op.push_back(Option);

    while (Address.starts_with(L' '))
        Address.remove_prefix(1);

    const auto FragmentStart = Address.find_first_of(L"?#");
    for (auto Start = FragmentStart; Start != Address.npos;)
    {
        const auto End = Address.find_first_of(L"?#", Start + 1);
        const auto Fragment = Address.substr(Start + 1,
            End == Address.npos ? Address.npos : End - Start - 1);
        if (!ValidNetText(Fragment))
        {
            Invalidate();
            return;
        }
        if (Address[Start] == L'?')
            AddOption(Fragment);
        else
            Portal = Fragment;
        Start = End;
    }
    Address = Address.substr(0, FragmentStart);

    bool FoundHost = false;
    bool FoundMap = false;
    if (Address.size() > 2 && Address[1] == L':')
    {
        Protocol = Defaults.Protocol;
        Host.clear();
        Map = Address;
        Portal = Defaults.Portal;
        Address = {};
        FoundHost = FoundMap = true;
    }
    else
    {
        const auto Colon = Address.find(L':');
        if (Colon != Address.npos && Colon > 1 && Colon < Address.find(L'.'))
        {
            Protocol = Address.substr(0, Colon);
            Address.remove_prefix(Colon + 1);
        }

        if (Address.starts_with(L'/'))
        {
            if (!Address.starts_with(L"//"))
            {
                Invalidate();
                return;
            }
            Address.remove_prefix(2);
            Host.clear();
            FoundHost = true;
        }

        const auto Dot = Address.find(L'.');
        if (Dot != Address.npos && Dot != 0)
        {
            const auto Tail = Address.substr(Dot + 1);
            if (!HasFileExtension(Tail, Defaults.MapExt) && !HasFileExtension(Tail, Defaults.SaveExt) &&
                !HasFileExtension(Tail, L"demo"))
            {
                const auto Slash = Address.find(L'/');
                const auto Authority = Address.substr(0, Slash);
                Address = Slash != Address.npos ? Address.substr(Slash + 1) : std::wstring_view{};
                const auto PortDelimiter = Authority.find(L':');
                Host = Authority.substr(0, PortDelimiter);
                if (PortDelimiter != Authority.npos)
                    Port = Decimal(Authority.substr(PortDelimiter + 1));
                Map = IsInternal(Defaults) ? Defaults.Map : std::wstring{};
                FoundHost = true;
            }
        }
    }

    if (Travel == ETravelType::Absolute && Base && IsInternal(Defaults))
        for (const auto& Option : Base->Op)
            if (IsAbsolutePlayerOption(Option))
            {
                const auto Key = std::wstring_view(Option).substr(0, Option.find(L'='));
                if (GetOption(Key).empty())
                    Op.push_back(Option);
            }

    if (!Address.empty())
    {
        if (IsInternal(Defaults))
        {
            FoundMap = true;
            if (const auto Slash = Address.find(L'/'); Slash != Address.npos)
            {
                auto PortalText = Address.substr(Slash + 1);
                Address = Address.substr(0, Slash);
                if (const auto End = PortalText.find(L'/'); End != PortalText.npos)
                {
                    if (End + 1 != PortalText.size())
                    {
                        Invalidate();
                        return;
                    }
                    PortalText = PortalText.substr(0, End);
                }
                Portal = PortalText;
            }
        }
        Map = Address;
    }

    if (!ValidNetText(Protocol) || !ValidNetText(Host) || !ValidNetText(Portal) ||
        (!FoundHost && !FoundMap && Op.empty()))
        Invalidate();
}

bool FURL::IsInternal(const UrlDefaults& Defaults) const
{
    return EqualInsensitive(Protocol, Defaults.Protocol);
}

bool FURL::IsLocalInternal(const UrlDefaults& Defaults) const
{
    return IsInternal(Defaults) && Host.empty();
}

std::wstring FURL::String(const UrlDefaults& Defaults, bool FullyQualified) const
{
    std::wstring Result;
    const bool HasHost = !EqualInsensitive(Host, Defaults.Host);
    if (FullyQualified || !IsInternal(Defaults))
    {
        Result = Protocol;
        Result += L':';
        if (HasHost)
            Result += L"//";
    }
    if (HasHost || Port != Defaults.Port)
    {
        Result += Host;
        if (Port != Defaults.Port)
        {
            Result += L':';
            Result += std::to_wstring(Port);
        }
        Result += L'/';
    }
    Result += Map;
    for (const auto& Option : Op)
    {
        Result += L'?';
        Result += Option;
    }
    if (!Portal.empty())
    {
        Result += L'#';
        Result += Portal;
    }
    return Result;
}

namespace
{
class FPortableURLArchive
{
public:
    explicit FPortableURLArchive(Core::FMemoryReader& Ar) : Ar(Ar) {}

    void operator<<(std::wstring& Text) { Text = WideString(Ar.ReadString()); }
    void operator<<(std::int32_t& Value) { Value = Ar.Read<std::int32_t>(); }
    void operator<<(bool& Value) { Value = Ar.Read<std::int32_t>() != 0; }
    void operator<<(std::vector<std::wstring>& Options)
    {
        Options.resize(Ar.ReadArrayCount(sizeof(std::int32_t)));
        for (auto& Option : Options)
            *this << Option;
    }

private:
    Core::FMemoryReader& Ar;
};
}

Core::FMemoryReader& operator<<(Core::FMemoryReader& Ar, FURL& Url)
{
    FPortableURLArchive Archive(Ar);
    ArchiveURLFields(Archive, Url);
    return Ar;
}

bool FURL::operator==(const FURL& Other) const
{
    return EqualInsensitive(Protocol, Other.Protocol) && EqualInsensitive(Host, Other.Host) &&
        EqualInsensitive(Map, Other.Map) && Port == Other.Port &&
        std::ranges::equal(Op, Other.Op, EqualInsensitive);
}

void FURL::LoadURLConfig(const Core::FConfigFile& Config, std::u16string_view Section)
{
    if (const auto* Options = Config.FindSection(Section))
        for (const auto& [Key, Value] : Options->Entries())
        {
            std::wstring Option(Key.begin(), Key.end());
            Option += L'=';
            Option.append(Value.begin(), Value.end());
            AddOption(Option);
        }
}

void FURL::AddOption(std::wstring_view Option)
{
    Option = NullTerminated(Option);
    const auto Equals = Option.find(L'=');
    auto Existing = Equals != Option.npos ? FindOption(Op, Option.substr(0, Equals + 1)) :
        std::ranges::find_if(Op, [Option](std::wstring_view Value) { return EqualInsensitive(Value, Option); });
    if (Existing == Op.end())
        Op.emplace_back(Option);
    else
        Existing->assign(Option);
}

bool FURL::HasOption(std::wstring_view Match) const
{
    return FindOption(Op, NullTerminated(Match)) != Op.end();
}

std::wstring_view FURL::GetOption(std::wstring_view Match, std::wstring_view Default) const
{
    Match = NullTerminated(Match);
    const auto Option = FindOption(Op, Match);
    return Option != Op.end() ? std::wstring_view(*Option).substr(Match.size()) : Default;
}
}

#endif
