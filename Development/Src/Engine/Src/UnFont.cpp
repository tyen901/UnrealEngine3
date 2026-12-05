/*=============================================================================
	UnFont.cpp: Unreal font code.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#if UE3_RETAIL_TD
#include "UnCoreNative.h"
#endif

IMPLEMENT_CLASS(UFont);
IMPLEMENT_CLASS(UFontImportOptions);
IMPLEMENT_CLASS(UMultiFont);

#if UE3_RETAIL_TD
static_assert(sizeof(FFontCharacter) == 0x18);
static_assert(sizeof(FFontKerningPair) == 0x8);
static_assert(sizeof(FFontImportOptionsData) == 0x8c);
static_assert(sizeof(UFontImportOptions) == 0xc8);
static_assert(sizeof(UFont) == 0x150);
static_assert(offsetof(UFont, CharRemap) == 0x54);
static_assert(offsetof(UFont, IsRemapped) == 0x90);
static_assert(offsetof(UFont, ImportOptions) == 0x98);
static_assert(offsetof(UFont, NumCharacters) == 0x124);
static_assert(offsetof(UFont, KerningPairs) == 0x134);
static_assert(offsetof(UFont, KerningPairPageStarts) == 0x140);
static_assert(sizeof(UMultiFont) == 0x15c);
static_assert(offsetof(UMultiFont, ResolutionTestTable) == 0x150);

namespace
{
	const INT VER_RETAIL_LICENSEE_FONT_KERNING_PAIRS = 24;

	const Native* FindFontNative(const TCHAR* Name)
	{
		static const struct
		{
			const TCHAR* Name;
			Native Callback;
		} Table[] =
		{
			{ TEXT("intUFontexecGetMaxCharHeight"), static_cast<Native>(&UFont::execGetMaxCharHeight) },
			{ TEXT("intUFontexecGetAuthoredViewportHeight"), static_cast<Native>(&UFont::execGetAuthoredViewportHeight) },
			{ TEXT("intUFontexecGetScalingFactor"), static_cast<Native>(&UFont::execGetScalingFactor) },
			{ TEXT("intUFontexecGetResolutionPageIndex"), static_cast<Native>(&UFont::execGetResolutionPageIndex) }
		};
		for (const auto& Entry : Table)
		{
			if (appStrcmp(Name, Entry.Name) == 0)
			{
				return &Entry.Callback;
			}
		}
		return NULL;
	}

	const Native* FindMultiFontNative(const TCHAR* Name)
	{
		static const Native Callback = static_cast<Native>(&UMultiFont::execGetResolutionTestTableIndex);
		return appStrcmp(Name, TEXT("intUMultiFontexecGetResolutionTestTableIndex")) == 0 ? &Callback : NULL;
	}
}

void InitializeRetailFontRegistrant(INT& Lookup)
{
	UFont::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindFontNative);
}

void InitializeRetailMultiFontRegistrant(INT& Lookup)
{
	UMultiFont::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindMultiFontNative);
}
#endif


/**
* Serialize the object struct with the given archive
*
* @param Ar - archive to serialize with
*/
void UFont::Serialize( FArchive& Ar )
{
	Super::Serialize( Ar );

	if ( Ar.Ver() < VER_FIXED_FONTS_SERIALIZATION && Ar.IsLoading() )
	{
		Ar << Characters << Textures << Kerning;
	}

	Ar << CharRemap;

	if ( Ar.Ver() < VER_FIXED_FONTS_SERIALIZATION && Ar.IsLoading() )
	{
		Ar << IsRemapped;
	}

#if UE3_RETAIL_TD
	if (Ar.IsLoading() && Ar.LicenseeVer() < VER_RETAIL_LICENSEE_FONT_KERNING_PAIRS)
	{
		KerningPairs.Empty();
		KerningPairPageStarts.Empty();
	}
	else
	{
		Ar << KerningPairs << KerningPairPageStarts;
	}
#endif
}

/**
* Called after object and all its dependencies have been serialized.
*/
void UFont::PostLoad()
{
	Super::PostLoad();


	// Cache the character count and the maximum character height for this font
	CacheCharacterCountAndMaxCharHeight();
#if UE3_RETAIL_TD
	CacheHasKerningPairs();
#endif


	for( INT TextureIndex = 0 ; TextureIndex < Textures.Num() ; ++TextureIndex )
	{
		UTexture2D* Texture = Textures(TextureIndex);
		if( Texture )
		{	
			Texture->SetFlags(RF_Public);
			Texture->LODGroup = TEXTUREGROUP_UI;	
		}
	}
}



/**
 * Caches the character count and maximum character height for this font (as well as sub-fonts, in the multi-font case)
 */
void UFont::CacheCharacterCountAndMaxCharHeight()
{
	// Cache the number of characters in the font.  Obviously this is pretty simple, but note that it will be
	// computed differently for MultiFonts.  We need to cache it so that we have it available in inline functions
	NumCharacters = Characters.Num();

	// Cache maximum character height
	MaxCharHeight.Reset();
	INT MaxCharHeightForThisFont = 1;
	for( INT CurCharNum = 0; CurCharNum < NumCharacters; ++CurCharNum )
	{
		MaxCharHeightForThisFont = Max( MaxCharHeightForThisFont, Characters( CurCharNum ).VSize );
	}

	// Add to the array
	MaxCharHeight.AddItem( MaxCharHeightForThisFont );
}


#if UE3_RETAIL_TD
void UFont::CacheHasKerningPairs()
{
	bHasKerningPairs = KerningPairs.Num() > 0;
}

FLOAT UFont::GetKerningPairAmount(INT ResolutionPageIndex, TCHAR First, TCHAR Second) const
{
	if (!bHasKerningPairs)
	{
		return 0.0f;
	}

	const INT Page = ResolutionPageIndex / NumCharacters;
	INT FirstPair = KerningPairPageStarts(Page);
	INT LastPair = KerningPairPageStarts(Page + 1) - 1;
	const DWORD Pair = (DWORD(ToUnicode(First)) << 16) | DWORD(ToUnicode(Second));
	while (FirstPair <= LastPair)
	{
		const INT Middle = FirstPair + (LastPair - FirstPair) / 2;
		const FFontKerningPair& Entry = KerningPairs(Middle);
		// The retail search branches on the signed result of the 32-bit subtraction.
		const DWORD Difference = Pair - DWORD(Entry.Pair);
		if (Difference == 0)
		{
			return Entry.Amount;
		}
		if (Difference & 0x80000000u)
		{
			LastPair = Middle - 1;
		}
		else
		{
			FirstPair = Middle + 1;
		}
	}
	return 0.0f;
}
#endif


UBOOL UFont::IsLocalizedResource()
{
	//@todo: maybe this should be a flag?
	return TRUE;
}

/**
 * Calulate the index for the texture page containing the multi-font character set to use, based on the specified screen resolution.
 *
 * @param	HeightTest	the height (in pixels) of the viewport being rendered to.
 *
 * @return	the index of the multi-font "subfont" that most closely matches the specified resolution.  this value is used
 *			as the value for "ResolutionPageIndex" when calling other font-related methods.
 */
INT UFont::GetResolutionPageIndex(FLOAT HeightTest) const
{
	return 0;
}

/**
 * Calculate the amount of scaling necessary to match the multi-font subfont which most closely matches the specified resolution.
 *
 * @param	HeightTest	the height (in pixels) of the viewport being rendered to.
 *
 * @return	the percentage scale required to match the size of the multi-font's closest matching subfont.
 */
FLOAT UFont::GetScalingFactor(FLOAT HeightTest) const
{
#if UE3_RETAIL_TD
	return 1.0f;
#else
	return ScalingFactor;
#endif
}

/**
 * Determine the height of the mutli-font resolution page which will be used for the specified resolution.
 *
 * @param	ViewportHeight	the height (in pixels) of the viewport being rendered to.
 */
FLOAT UFont::GetAuthoredViewportHeight( FLOAT ViewportHeight ) const
{
	return UCONST_DEFAULT_SIZE_Y;
}

/**
 * Returns the maximum height for any character in this font
 */
FLOAT UFont::GetMaxCharHeight() const
{
	// @todo: Provide a version of this function that supports multi-fonts properly.  It should take a
	//    HeightTest parameter and report the appropriate multi-font MaxCharHeight value back.
	INT MaxCharHeightForAllMultiFonts = 1;
	for( INT CurMultiFontIndex = 0; CurMultiFontIndex < MaxCharHeight.Num(); ++CurMultiFontIndex )
	{
		MaxCharHeightForAllMultiFonts = Max( MaxCharHeightForAllMultiFonts, MaxCharHeight( CurMultiFontIndex ) );
	}
	return MaxCharHeightForAllMultiFonts;
}


#if !UE3_RETAIL_TD
/**
 * Determines the height and width for the passed in string.
 */
void UFont::GetStringHeightAndWidth( const FString& InString, INT& Height, INT& Width ) const
{
	Height = GetStringHeightSize( *InString );
	Width = GetStringSize( *InString );
}
#endif

/**
 * Returns the size of the object/ resource for display to artists/ LDs in the Editor.
 *
 * @return		Size of resource as to be displayed to artists/ LDs in the Editor.
 */
INT UFont::GetResourceSize()
{
#if !UE3_RETAIL_TD
	if (GExclusiveResourceSizeMode)
	{
		return 0;
	}
#endif
	FArchiveCountMem CountBytesSize(this);
	INT ResourceSize = CountBytesSize.GetNum();
	for (INT TextureIndex = 0; TextureIndex < Textures.Num(); ++TextureIndex)
	{
		if (UTexture2D* Texture = Textures(TextureIndex))
		{
			ResourceSize += Texture->GetResourceSize();
		}
	}
	return ResourceSize;
}

/**
 * Serialize the ResolutionTestTable as well
 */
void UMultiFont::Serialize( FArchive& Ar )
{
	Super::Serialize( Ar );

	if ( Ar.Ver() < VER_FIXED_FONTS_SERIALIZATION && Ar.IsLoading() )
	{
		Ar << ResolutionTestTable;
	}
}


/**
* Called after object and all its dependencies have been serialized.
*/
void UMultiFont::PostLoad()
{
	// Call our parent implementation
	Super::PostLoad();

	// Also, we'll need to cache the character count and maximum character height for each multi-font
	CacheCharacterCountAndMaxCharHeight();
#if UE3_RETAIL_TD
	CacheHasKerningPairs();
#endif
}



/**
 * Caches the character count and maximum character height for this font (as well as sub-fonts, in the multi-font case)
 */
void UMultiFont::CacheCharacterCountAndMaxCharHeight()
{
	// Cache character count for multi-font
#if UE3_RETAIL_TD
	NumCharacters = ResolutionTestTable.Num() > 0 ? Characters.Num() / ResolutionTestTable.Num() : 0;
#else
	NumCharacters = Characters.Num() / ResolutionTestTable.Num();
#endif

	// Cache maximum character height for each multi-font
	MaxCharHeight.Reset();
	INT BaseCharIndex = 0;
	for( INT CurMultiFontIndex = 0; CurMultiFontIndex < ResolutionTestTable.Num(); ++CurMultiFontIndex )
	{
		INT MaxCharHeightForThisFont = 1;
		for( INT CurCharNum = 0; CurCharNum < NumCharacters; ++CurCharNum )
		{
			const INT CurCharIndex = BaseCharIndex + CurCharNum;
			MaxCharHeightForThisFont = Max( MaxCharHeightForThisFont, Characters( CurCharIndex ).VSize );
		}

		// Add to the array
		MaxCharHeight.AddItem( MaxCharHeightForThisFont );

		// On to the next multi-font!
		BaseCharIndex += NumCharacters;
	}
}


/**
 * Find the best fit in the resolution table.
 *
 * @returns the index that best fits the HeightTest
 */
INT UMultiFont::GetResolutionTestTableIndex(FLOAT HeightTest) const
{
#if UE3_RETAIL_TD
	INT BestIndex = 0;
	// Prefer a page at least this tall; preserve the first page on ties or when
	// none of its siblings qualifies.
	const DOUBLE MinimumHeight = DOUBLE(HeightTest) - 0.0001;
	for (INT Page = 1; Page < ResolutionTestTable.Num(); ++Page)
	{
		const FLOAT Candidate = ResolutionTestTable(Page);
		const FLOAT Best = ResolutionTestTable(BestIndex);
		if (Candidate > MinimumHeight &&
			(Best < MinimumHeight || Abs(DOUBLE(Candidate) - HeightTest) < Abs(DOUBLE(Best) - HeightTest)))
		{
			BestIndex = Page;
		}
	}
	return BestIndex;
#else
	int RTTIndex = 0;
	for (INT i=1;i< ResolutionTestTable.Num(); i++)
	{
		if (Abs( ResolutionTestTable(i) - HeightTest) < Abs( ResolutionTestTable(RTTIndex) - HeightTest) )
		{
			RTTIndex = i;
		}
	}
	return RTTIndex;
#endif
}

/**
 * Calculate the starting index in to the character array for a given resolution
 *
 * @returns the index
 */
INT UMultiFont::GetResolutionPageIndex(FLOAT HeightTest) const
{
	INT RTTIndex = GetResolutionTestTableIndex(HeightTest);
	if ( RTTIndex < ResolutionTestTable.Num() )
	{
		return RTTIndex * NumCharacters;
	}

	return Super::GetResolutionPageIndex(HeightTest);
}

/**
 * Determine the height of the mutli-font resolution page which will be used for the specified resolution.
 *
 * @param	ViewportHeight	the height (in pixels) of the viewport being rendered to.
 */
FLOAT UMultiFont::GetAuthoredViewportHeight( FLOAT ViewportHeight ) const
{
	INT RTTIndex = GetResolutionTestTableIndex(ViewportHeight);
	if (RTTIndex < ResolutionTestTable.Num() )
	{
		return ResolutionTestTable(RTTIndex);
	}

	return Super::GetAuthoredViewportHeight(ViewportHeight);
}

/**
 * Calculate the scaling factor for between resolutions
 *
 * @returns the scaling factor
 */
FLOAT UMultiFont::GetScalingFactor(FLOAT HeightTest) const
{
	INT RTTIndex = GetResolutionTestTableIndex(HeightTest);
	if (RTTIndex < ResolutionTestTable.Num() )
	{
#if UE3_RETAIL_TD
		return HeightTest / ResolutionTestTable(RTTIndex);
#else
		return ((HeightTest / ResolutionTestTable(RTTIndex)) * ScalingFactor);
#endif
	}

	return Super::GetScalingFactor(HeightTest);
}

#if UE3_RETAIL_TD
namespace UE3::RetailEngine
{
UClass* StaticClassFontImportOptions() { return UFontImportOptions::StaticClass(); }
}
#endif
