/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "XWindow.h"
#include "Editor.h"
#include "Bitmaps.h"
#include <wx/imagpng.h>

/*-----------------------------------------------------------------------------
	WxBitmap.
-----------------------------------------------------------------------------*/

WxBitmap::WxBitmap()
{
}

WxBitmap::WxBitmap(const wxImage& img, int depth)
	: wxBitmap( img, depth )
{
}

WxBitmap::WxBitmap(int width, int height, int depth)
	: wxBitmap( width, height, depth )
{
}

WxBitmap::WxBitmap(const FString& InFilename)
{
	Load( InFilename );
}

UBOOL WxBitmap::Load(const FString& InFilename)
{
#if UE3_RETAIL_TD
	const FString Directory = FString(appBaseDir()) * TEXT("wxRes");
#else
	const FString Directory = GetEditorResourcesDir() * TEXT("wxRes");
#endif
	const FFilename FileName(InFilename);
	if (FileName.GetExtension() == TEXT("png"))
	{
		if (!wxImage::FindHandler(wxBITMAP_TYPE_PNG))
		{
			wxImage::AddHandler(new wxPNGHandler);
		}
		return LoadFile(*(Directory * InFilename), wxBITMAP_TYPE_PNG);
	}
	return LoadFile(*(Directory * (InFilename + TEXT(".bmp"))), wxBITMAP_TYPE_BMP);
}


/*-----------------------------------------------------------------------------
	WxMaskedBitmap.
-----------------------------------------------------------------------------*/

WxMaskedBitmap::WxMaskedBitmap()
{
}

WxMaskedBitmap::WxMaskedBitmap(const FString& InFilename)
	: WxBitmap( InFilename )
{
}

UBOOL WxMaskedBitmap::Load(const FString& InFilename)
{
	const UBOOL bRet = WxBitmap::Load( InFilename );

	SetMask( new wxMask( *this, wxColor(192,192,192) ) );

	return bRet;
}
