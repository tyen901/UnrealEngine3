/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "XWindow.h"
#include "Editor.h"
#include "UFactory.h"
#include "Bitmaps.h"
#else
#include "UnrealEd.h"
#endif

/*-----------------------------------------------------------------------------
	WxAlphaBitmap.
-----------------------------------------------------------------------------*/

WxAlphaBitmap::WxAlphaBitmap()
{
}

WxAlphaBitmap::WxAlphaBitmap(const FString& InFilename, UBOOL InBorderBackground)
	: WxBitmap( LoadAlpha( InFilename, InBorderBackground ) )
{
}

wxImage WxAlphaBitmap::LoadAlpha(const FString& InFilename, UBOOL InBorderBackground)
{
	// Import the TGA file into a temporary texture
	#if UE3_RETAIL_TD
	const FString FullFilename = FString::Printf(TEXT("%swxres\\%s.tga"), appBaseDir(), *InFilename);
#else
	const FString FullFilename = FString::Printf( TEXT("%swxres\\%s.tga"), *GetEditorResourcesDir(), *InFilename );
#endif
	UTexture2D* Tex = ImportObject<UTexture2D>( GEngine, NAME_None, RF_Public, *FullFilename, NULL, NULL, TEXT("NOMIPMAPS=1 NOCOMPRESSION=1") );

	// If we can't load the file from the disk, create a small empty image as a placeholder and return that instead.
	if( !Tex )
	{
		GWarn->Logf( NAME_Warning, TEXT("WxAlphaBitmap::LoadAlpha : Couldn't load '%s'"), *FullFilename );
		return wxImage( 16, 16 );
	}

	// Get the background color we need to blend with.
	wxColour clr = wxSystemSettings::GetColour(wxSYS_COLOUR_3DFACE);

	if( InBorderBackground )
	{
		clr.Set( 140,190,190 );
	}

	// Create a wxImage of the alpha'd image data combined with the background color.

	wxImage img( Tex->SizeX, Tex->SizeY );

	BYTE* MipData = (BYTE*) Tex->Mips(0).Data.Lock(LOCK_READ_ONLY);
	INT Toggle = 0;
	for( INT x = 0 ; x < Tex->SizeX ; ++x )
	{
		for( INT y = 0 ; y < Tex->SizeY ; ++y )
		{
			const INT idx = ((y * Tex->SizeX) + x) * 4;
			FLOAT B = MipData[idx];
			FLOAT G = MipData[idx+1];
			FLOAT R = MipData[idx+2];
			FLOAT SrcA = MipData[idx+3] / 255.f;

			if( InBorderBackground )
			{
				if( x == 0 || x == 1 || x == Tex->SizeX-1 || x == Tex->SizeX-2 || y == 0 || y == 1 || y == Tex->SizeY-1 || y == Tex->SizeY-2 )
				{
					R = 170;
					G = 220;
					B = 220;
					SrcA = 1.f;
				}
			}

			if( InBorderBackground )
			{
				Toggle++;
				if( Toggle%3 )
				{
					clr.Set( 140,190,190 );
				}
				else
				{
					clr = wxSystemSettings::GetColour(wxSYS_COLOUR_3DFACE);
				}
			}

			const FLOAT DstA = 1.f - SrcA;
			const BYTE NewR = ((R*SrcA) + (clr.Red()*DstA));
			const BYTE NewG = ((G*SrcA) + (clr.Green()*DstA));
			const BYTE NewB = ((B*SrcA) + (clr.Blue()*DstA));

			img.SetRGB( x, y, NewR, NewG, NewB );
		}
	}
	Tex->Mips(0).Data.Unlock();

	return img;
}
