/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "XWindow.h"
#include "Editor.h"
#include "Bitmaps.h"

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
	return LoadFile(*FString::Printf(TEXT("%swxres\\%s.bmp"), appBaseDir(), *InFilename), wxBITMAP_TYPE_BMP);
#else
	FFilename FileName = InFilename;
	if (FileName.GetExtension().InStr(TEXT("png")) != INDEX_NONE)
	{
		//make sure the handler is available
		wxImageHandler* PngHandler = wxImage::FindHandler(wxBITMAP_TYPE_PNG);
		if (PngHandler == NULL)
		{
			wxImage::AddHandler(new wxPNGHandler);
		}
		check(wxImage::FindHandler(wxBITMAP_TYPE_PNG));	//ensure that it the handler is now setup properly
		return LoadFile( *FString::Printf( TEXT("%s\\wxres\\%s"), *GetEditorResourcesDir(), *InFilename ), wxBITMAP_TYPE_PNG );
	}
	else 
	{
		return LoadFile( *FString::Printf( TEXT("%s\\wxres\\%s.bmp"), *GetEditorResourcesDir(), *InFilename ), wxBITMAP_TYPE_BMP );
	}
#endif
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
