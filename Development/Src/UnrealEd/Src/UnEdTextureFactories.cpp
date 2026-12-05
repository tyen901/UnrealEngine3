/*=============================================================================
	UnEdTextureFactories.cpp: Texture creation and bitmap exporters.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "../Inc/Editor.h"
#else
#include "UnrealEd.h"
#endif
#include "../Inc/UnEdTextureFactories.h"
#include "EditorImageClasses.h"

/*-----------------------------------------------------------------------------
	UTextureRenderTargetFactoryNew
-----------------------------------------------------------------------------*/

/**
 * Constructor (default)
 */
UTextureRenderTargetFactoryNew::UTextureRenderTargetFactoryNew()
{
}

/**
 * Init class
 */
void UTextureRenderTargetFactoryNew::StaticConstructor()
{
	// hide UObject props
	new(GetClass()->HideCategories) FName(NAME_Object);
	// hide UTexture props
	new(GetClass()->HideCategories) FName(TEXT("Texture"));

	// enumerate all of the pixel formats
	UEnum* FormatEnum = new(GetClass(),TEXT("Format"),RF_Public) UEnum();
	TArray<FName> EnumNames;
	for( BYTE Idx=0; Idx < PF_MAX; Idx++ )
	{
		if( FTextureRenderTargetResource::IsSupportedFormat((EPixelFormat)Idx) )
		{
			EnumNames.AddItem( FName(GPixelFormats[Idx].Name) );
		}
	}
	FormatEnum->SetEnums( EnumNames );

	// initialize the properties
	new(GetClass(),TEXT("Width"),	RF_Public)UIntProperty  (CPP_PROPERTY(Width),	TEXT("Width"), CPF_Edit );
	new(GetClass(),TEXT("Height"),	RF_Public)UIntProperty  (CPP_PROPERTY(Height),	TEXT("Height"), CPF_Edit );
	new(GetClass(),TEXT("Format"),	RF_Public)UByteProperty	(CPP_PROPERTY(Format),	TEXT("Format"), CPF_Edit, FormatEnum	);
}

/**
 * Initializes property values for intrinsic classes.  It is called immediately after the class default object
 * is initialized against its archetype, but before any objects of this class are created.
 */
void UTextureRenderTargetFactoryNew::InitializeIntrinsicPropertyValues()
{
	// class type that will be created by this factory
	SupportedClass		= UTextureRenderTarget2D::StaticClass();
	// only allow creation since a render target can't be imported
	bCreateNew			= TRUE;
	bEditAfterNew		= TRUE;
	// don't allow importing
	bEditorImport		= 0;
	// textual description of the supported class type
#if UE3_RETAIL_TD
	Description = TEXT("RenderToTexture");
#else
	Description			= SupportedClass->GetName();
#endif

	// set default width/height/format
	Width = 256;
	Height = 256;
	Format = 0;
}
/**
 * Create a new object of the supported type and return it
 */
UObject* UTextureRenderTargetFactoryNew::FactoryCreateNew(UClass* Class,UObject* InParent,FName Name,EObjectFlags Flags,UObject* Context,FFeedbackContext* Warn)
{
	// create the new object
	UTextureRenderTarget2D* Result = CastChecked<UTextureRenderTarget2D>( StaticConstructObject(Class,InParent,Name,Flags) );
	// array of allowed formats
	TArray<BYTE> AllowedFormats;
	for( BYTE Idx=0; Idx < PF_MAX; Idx++ )
	{
		if( FTextureRenderTargetResource::IsSupportedFormat((EPixelFormat)Idx) )
		{
			AllowedFormats.AddItem(Idx);
		}
	}
	// initialize the resource
	Result->Init( Width, Height, (EPixelFormat)AllowedFormats(Format) );
	return( Result );
}

IMPLEMENT_CLASS(UTextureRenderTargetFactoryNew);

/*-----------------------------------------------------------------------------
	UTextureRenderTargetCubeFactoryNew
-----------------------------------------------------------------------------*/

/**
 * Constructor (default)
 */
UTextureRenderTargetCubeFactoryNew::UTextureRenderTargetCubeFactoryNew()
{
}

/**
 * Init class and set defaults
 */
void UTextureRenderTargetCubeFactoryNew::StaticConstructor()
{
	// hide UObject props
	new(GetClass()->HideCategories) FName(NAME_Object);
	// hide UTexture props
	new(GetClass()->HideCategories) FName(TEXT("Texture"));

	// enumerate all of the pixel formats
	UEnum* FormatEnum = new(GetClass(),TEXT("Format"),RF_Public) UEnum();
	TArray<FName> EnumNames;
	for( BYTE Idx=0; Idx < PF_MAX; Idx++ )
	{
		if( FTextureRenderTargetResource::IsSupportedFormat((EPixelFormat)Idx) )
		{
			EnumNames.AddItem( FName(GPixelFormats[Idx].Name) );
		}
	}
	FormatEnum->SetEnums( EnumNames );

	// initialize the properties
	new(GetClass(),TEXT("Width"),	RF_Public)UIntProperty  (CPP_PROPERTY(Width),	TEXT("Width"), CPF_Edit );
	new(GetClass(),TEXT("Format"),	RF_Public)UByteProperty	(CPP_PROPERTY(Format),	TEXT("Format"), CPF_Edit, FormatEnum	);
}

/**
 * Initializes property values for intrinsic classes.  It is called immediately after the class default object
 * is initialized against its archetype, but before any objects of this class are created.
 */
void UTextureRenderTargetCubeFactoryNew::InitializeIntrinsicPropertyValues()
{
	// class type that will be created by this factory
	SupportedClass		= UTextureRenderTargetCube::StaticClass();
	// only allow creation since a render target can't be imported
	bCreateNew			= TRUE;
	bEditAfterNew		= TRUE;
	// don't allow importing
	bEditorImport		= 0;
	// textual description of the supported class type
#if UE3_RETAIL_TD
	Description = TEXT("RenderToTextureCube");
#else
	Description			= SupportedClass->GetName();
#endif

	// set default width/format
	Width = 256;
	Format = 0;
}
/**
 * Create a new object of the supported type and return it
 */
UObject* UTextureRenderTargetCubeFactoryNew::FactoryCreateNew(UClass* Class,UObject* InParent,FName Name,EObjectFlags Flags,UObject* Context,FFeedbackContext* Warn)
{
	// create the new object
	UTextureRenderTargetCube* Result = CastChecked<UTextureRenderTargetCube>( StaticConstructObject(Class,InParent,Name,Flags) );
	// array of allowed formats
	TArray<BYTE> AllowedFormats;
	for( BYTE Idx=0; Idx < PF_MAX; Idx++ )
	{
		if( FTextureRenderTargetResource::IsSupportedFormat((EPixelFormat)Idx) )
		{
			AllowedFormats.AddItem(Idx);
		}
	}
	// initialize the resource
	Result->Init( Width, (EPixelFormat)AllowedFormats(Format) );
	return( Result );
}

IMPLEMENT_CLASS(UTextureRenderTargetCubeFactoryNew);


/*------------------------------------------------------------------------------
	UTextureExporterPCX implementation.
------------------------------------------------------------------------------*/

/**
 * Initializes property values for intrinsic classes.  It is called immediately after the class default object
 * is initialized against its archetype, but before any objects of this class are created.
 */
void UTextureExporterPCX::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UTexture2D::StaticClass();
	PreferredFormatIndex = FormatExtension.AddItem( FString(TEXT("PCX")) );
	new(FormatDescription)FString(TEXT("PCX File"));
}
UBOOL UTextureExporterPCX::ExportBinary( UObject* Object, const TCHAR* Type, FArchive& Ar, FFeedbackContext* Warn, INT FileIndex, DWORD PortFlags )
{
	UTexture2D* Texture = CastChecked<UTexture2D>( Object );

	if( !Texture->HasSourceArt() )
	{
		return FALSE;
	}

	TArray<BYTE> RawData;
	Texture->GetUncompressedSourceArt(RawData);

	// Set all PCX file header properties.
	FPCXFileHeader PCX;
	appMemzero( &PCX, sizeof(PCX) );
	PCX.Manufacturer	= 10;
	PCX.Version			= 05;
	PCX.Encoding		= 1;
	PCX.BitsPerPixel	= 8;
	PCX.XMin			= 0;
	PCX.YMin			= 0;
	PCX.XMax			= Texture->SizeX-1;
	PCX.YMax			= Texture->SizeY-1;
	PCX.XDotsPerInch	= Texture->SizeX;
	PCX.YDotsPerInch	= Texture->SizeY;
	PCX.BytesPerLine	= Texture->SizeX;
	PCX.PaletteType		= 0;
	PCX.HScreenSize		= 0;
	PCX.VScreenSize		= 0;

	// Copy all RLE bytes.
	BYTE RleCode=0xc1;

	PCX.NumPlanes = 3;
	Ar << PCX;
	for( INT Line=0; Line<Texture->SizeY; Line++ )
	{
		for( INT ColorPlane = 2; ColorPlane >= 0; ColorPlane-- )
		{
			BYTE* ScreenPtr = &RawData(0) + (Line * Texture->SizeX * 4) + ColorPlane;
			for( INT Row=0; Row<Texture->SizeX; Row++ )
			{
				if( (*ScreenPtr&0xc0)==0xc0 )
					Ar << RleCode;
				Ar << *ScreenPtr;
				ScreenPtr += 4;
			}
		}
	}

	return TRUE;

}
IMPLEMENT_CLASS(UTextureExporterPCX);

/*------------------------------------------------------------------------------
	UTextureExporterBMP implementation.
------------------------------------------------------------------------------*/

/**
 * Initializes property values for intrinsic classes.  It is called immediately after the class default object
 * is initialized against its archetype, but before any objects of this class are created.
 */
void UTextureExporterBMP::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UTexture2D::StaticClass();
	PreferredFormatIndex = FormatExtension.AddItem( FString(TEXT("BMP")) );
	new(FormatDescription)FString(TEXT("Windows Bitmap"));
}

UBOOL UTextureExporterBMP::ExportBinary( UObject* Object, const TCHAR* Type, FArchive& Ar, FFeedbackContext* Warn, INT FileIndex, DWORD PortFlags )
{
	UTexture2D* Texture = CastChecked<UTexture2D>( Object );

	// Figure out format.
	EPixelFormat Format = (EPixelFormat)Texture->Format;

	FBitmapFileHeader bmf;
	FBitmapInfoHeader bmhdr;

	// File header.
	bmf.bfType      = 'B' + (256*(INT)'M');
	bmf.bfReserved1 = 0;
	bmf.bfReserved2 = 0;
	INT biSizeImage;

	if( Format == PF_G16 )
	{
		biSizeImage		= Texture->SizeX * Texture->SizeY * 2;
		bmf.bfOffBits   = sizeof(FBitmapFileHeader) + sizeof(FBitmapInfoHeader);
		bmhdr.biBitCount= 16;
	}
	else if( Texture->HasSourceArt() )
	{
		biSizeImage		= Texture->SizeX * Texture->SizeY * 3;
		bmf.bfOffBits   = sizeof(FBitmapFileHeader) + sizeof(FBitmapInfoHeader);
		bmhdr.biBitCount= 24;
	}
	else
		return 0;

	bmf.bfSize		= bmf.bfOffBits + biSizeImage;
	Ar << bmf;

	// Info header.
	bmhdr.biSize          = sizeof(FBitmapInfoHeader);
	bmhdr.biWidth         = Texture->SizeX;
	bmhdr.biHeight        = Texture->SizeY;
	bmhdr.biPlanes        = 1;
	bmhdr.biCompression   = BCBI_RGB;
	bmhdr.biSizeImage     = biSizeImage;
	bmhdr.biXPelsPerMeter = 0;
	bmhdr.biYPelsPerMeter = 0;
	bmhdr.biClrUsed       = 0;
	bmhdr.biClrImportant  = 0;
	Ar << bmhdr;

	if( Format == PF_G16 )
	{
		BYTE* MipData = (BYTE*) Texture->Mips(0).Data.Lock(LOCK_READ_ONLY);
		for( INT i=Texture->SizeY-1; i>=0; i-- )
		{
			Ar.Serialize( &MipData[i*Texture->SizeX*2], Texture->SizeX*2 );
		}
		Texture->Mips(0).Data.Unlock();
	}
	else if( Texture->HasSourceArt() )
	{
		TArray<BYTE> RawData;
		Texture->GetUncompressedSourceArt(RawData);

		// Upside-down scanlines.
		for( INT i=Texture->SizeY-1; i>=0; i-- )
		{
			BYTE* ScreenPtr = &RawData(i*Texture->SizeX*4);
			for( INT j=Texture->SizeX; j>0; j-- )
			{
				Ar << *ScreenPtr++;
				Ar << *ScreenPtr++;
				Ar << *ScreenPtr++;
				ScreenPtr++;
			}
		}
	}
	else
	{
		return FALSE;
	}

	return TRUE;
}

UBOOL UTextureExporterBMP::ExportBinary(const BYTE* Data, EPixelFormat Format, INT SizeX, INT SizeY,
	const TCHAR* Type, FArchive& Ar, FFeedbackContext* Warn, DWORD PortFlags)
{
	// Figure out format.
	FBitmapFileHeader bmf;
	FBitmapInfoHeader bmhdr;

	// File header.
	bmf.bfType      = 'B' + (256*(INT)'M');
	bmf.bfReserved1 = 0;
	bmf.bfReserved2 = 0;
	INT biSizeImage;

	if (Format == PF_G16)
	{
		biSizeImage		= SizeX * SizeY * 2;
		bmf.bfOffBits   = sizeof(FBitmapFileHeader) + sizeof(FBitmapInfoHeader);
		bmhdr.biBitCount= 16;
	}
	else
	if (Format == PF_A8R8G8B8)
	{
		biSizeImage		= SizeX * SizeY * 3;
		bmf.bfOffBits   = sizeof(FBitmapFileHeader) + sizeof(FBitmapInfoHeader);
		bmhdr.biBitCount= 24;
	}
	else
	{
		return 0;
	}

	bmf.bfSize		= bmf.bfOffBits + biSizeImage;
	Ar << bmf;

	// Info header.
	bmhdr.biSize          = sizeof(FBitmapInfoHeader);
	bmhdr.biWidth         = SizeX;
	bmhdr.biHeight        = SizeY;
	bmhdr.biPlanes        = 1;
	bmhdr.biCompression   = BCBI_RGB;
	bmhdr.biSizeImage     = biSizeImage;
	bmhdr.biXPelsPerMeter = 0;
	bmhdr.biYPelsPerMeter = 0;
	bmhdr.biClrUsed       = 0;
	bmhdr.biClrImportant  = 0;
	Ar << bmhdr;

	if (Format == PF_G16)
	{
		for (INT i = SizeY - 1; i >= 0; i--)
		{
			Ar.Serialize((void*)(&Data[(i * SizeX * 2)]), (SizeX * 2));
		}
	}
	else
	if (Format == PF_A8R8G8B8)
	{
		// Upside-down scanlines.
		for (INT i = SizeY - 1; i >= 0; i--)
		{
			// Bad type-casting!!!!! (const to non-const)
			BYTE* ScreenPtr = (BYTE*)(&Data[i * SizeX * 4]);
			for (INT j = SizeX; j > 0; j--)
			{
				Ar << *ScreenPtr++;
				Ar << *ScreenPtr++;
				Ar << *ScreenPtr++;
				*ScreenPtr++;
			}
		}
	}
	else
	{
		return 0;
	}

	return 1;
}

IMPLEMENT_CLASS(UTextureExporterBMP);

#if !UE3_RETAIL_TD
/**
 * Determines if the texture has a valid alpha channel (Not all alphas set to 255)
 *
 * @param TextureToCheck	 The texture to scan
 * @return TRUE if the texutre has alpha and FALSE if it does not.
 */
static UBOOL TextureHasAlpha( UTexture2D* TextureToCheck )
{
	UBOOL bTextureHasAlpha = FALSE;

	UBOOL bUseMipData = FALSE;

	BYTE* RawData = NULL;
	TArray<BYTE> Data;
	if ( TextureToCheck->HasSourceArt() )
	{
		// Get source art data if possible
		TextureToCheck->GetUncompressedSourceArt(Data);
		RawData = &Data(0);

	}
	else if ( TextureToCheck->Mips.Num() > 0 )
	{
		// If no source art data is available, check the base mip
		bUseMipData = TRUE;
		FTexture2DMipMap& BaseMip = TextureToCheck->Mips(0);
		RawData = (BYTE*)BaseMip.Data.Lock(LOCK_READ_ONLY);
	}

	// Iterate through each pixel, checking the alpha values
	for( INT Y = TextureToCheck->SizeY - 1; Y >= 0; --Y )
	{
		BYTE* Color = &RawData[Y * TextureToCheck->SizeX * 4];
		for( INT X = TextureToCheck->SizeX; X > 0; --X )
		{
			// Skip color info
			Color+=3;
			// Get Alpha value then increment the pointer past it for the next pixel
			BYTE Alpha = *Color++;
			if( Alpha != 255 )
			{
				// When a texture is imported with no alpha, the alpha bits are set to 255
				// So if the texture has non 255 alpha values, the texture is a valid alpha channel
				bTextureHasAlpha = TRUE;
				break;
			}
		}
		if( bTextureHasAlpha )
		{
			break;
		}
	}

	if( bUseMipData )
	{
		// Unlock the mip data
		FTexture2DMipMap& BaseMip = TextureToCheck->Mips(0);
		BaseMip.Data.Unlock();
	}

	return bTextureHasAlpha;
}
#endif

/*------------------------------------------------------------------------------
	UTextureExporterTGA implementation.
------------------------------------------------------------------------------*/
/**
 * Initializes property values for intrinsic classes.  It is called immediately after the class default object
 * is initialized against its archetype, but before any objects of this class are created.
 */
void UTextureExporterTGA::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UTexture2D::StaticClass();
	PreferredFormatIndex = FormatExtension.AddItem( FString(TEXT("TGA")) );
	new(FormatDescription)FString(TEXT("Targa"));
}
UBOOL UTextureExporterTGA::ExportBinary( UObject* Object, const TCHAR* Type, FArchive& Ar, FFeedbackContext* Warn, INT FileIndex, DWORD PortFlags )
{
	UTexture2D* Texture = CastChecked<UTexture2D>( Object );

#if UE3_RETAIL_TD
	if (!Texture->HasSourceArt())
	{
		return FALSE;
	}

	TArray<BYTE> RawData;
	Texture->GetUncompressedSourceArt(RawData);

	FTGAFileHeader TGA = {};
	TGA.ImageTypeCode = 2;
	TGA.BitsPerPixel = 32;
	TGA.Height = Texture->SizeY;
	TGA.Width = Texture->SizeX;
	Ar.Serialize(&TGA, sizeof(TGA));

	const INT RowSize = Texture->SizeX * 4;
	for (INT Y = Texture->SizeY - 1; Y >= 0; --Y)
	{
		Ar.Serialize(&RawData(Y * RowSize), RowSize);
	}

	FTGAFileFooter Footer = {};
	appMemcpy(Footer.Signature, "TRUEVISION-XFILE", sizeof(Footer.Signature));
	Footer.TrailingPeriod = '.';
	Ar.Serialize(&Footer, sizeof(Footer));

	return TRUE;
#else
	if( !Texture->HasSourceArt() && Texture->Format != PF_A8R8G8B8 )
	{
		warnf(TEXT("Failed to export TGA, source art was not found and texture wasn't PF_A8R8G8B8!"));
		return FALSE;
	}

	// If we should export the file with no alpha info.
	// If the texture is compressed with no alpha we should definitely not export an alpha channel
	UBOOL bExportWithAlpha = !Texture->CompressionNoAlpha;
	if( bExportWithAlpha )
	{
		// If the texture isn't compressed with no alpha scan the texture to see if the alpha values are all 255 which means we can skip exporting it.
		// This is a relatively slow process but we are just exporting textures
		bExportWithAlpha = TextureHasAlpha( Texture );
	}

	const INT OriginalWidth = Texture->GetOriginalSurfaceWidth();
	const INT OriginalHeight = Texture->GetOriginalSurfaceHeight();

	FTGAFileHeader TGA;
	appMemzero( &TGA, sizeof(TGA) );
	TGA.ImageTypeCode = 2;
	TGA.BitsPerPixel = bExportWithAlpha ? 32 : 24 ;
	if (Texture->HasSourceArt())
	{
		TGA.Height = OriginalHeight;
		TGA.Width = OriginalWidth;
	}
	else
	{
		TGA.Height = Texture->SizeY;
		TGA.Width = Texture->SizeX;
	}
	Ar.Serialize( &TGA, sizeof(TGA) );

	if (Texture->HasSourceArt())
	{
		TArray<BYTE> RawData;
		Texture->GetUncompressedSourceArt(RawData);

		if( bExportWithAlpha )
		{
			for( INT Y=0;Y < OriginalHeight;Y++ )
			{
				// If we aren't skipping alpha channels we can serialize each line
				Ar.Serialize( &RawData( (OriginalHeight - Y - 1) * OriginalWidth * 4 ), OriginalWidth * 4 );
			}
		}
		else
		{
			// Serialize each pixel
			for( INT Y = OriginalHeight - 1; Y >= 0; --Y )
			{
				BYTE* Color = &RawData(Y * OriginalWidth * 4);
				for( INT X = OriginalWidth; X > 0; --X )
				{
					Ar << *Color++;
					Ar << *Color++;
					Ar << *Color++;
					// Skip alpha channel since we are exporting with no alpha
					Color++;
				}
			}
		}
	}
	else if (Texture->Format == PF_A8R8G8B8 && Texture->Mips.Num() > 0)
	{
		FTexture2DMipMap& BaseMip = Texture->Mips(0);
		BYTE* RawData = (BYTE*)BaseMip.Data.Lock(LOCK_READ_ONLY);

		if( bExportWithAlpha )
		{
			for( INT Y=0;Y < Texture->SizeY;Y++ )
			{
				// If we aren't skipping alpha channels we can serialize each line
				Ar.Serialize( &RawData[(Texture->SizeY - Y - 1) * Texture->SizeX * 4 ], Texture->SizeX * 4 );
			}
		}
		else
		{
			// Serialize each pixel
			for( INT Y = Texture->SizeY - 1; Y >= 0; --Y )
			{
				BYTE* Color = &RawData[Y * Texture->SizeX * 4];
				for( INT X = Texture->SizeX; X > 0; --X )
				{
					Ar << *Color++;
					Ar << *Color++;
					Ar << *Color++;
					// Skip alpha channel since we are exporting with no alpha
					Color++;
				}
			}
		}

		BaseMip.Data.Unlock();
	}

	FTGAFileFooter Ftr;
	appMemzero( &Ftr, sizeof(Ftr) );
	appMemcpy( Ftr.Signature, "TRUEVISION-XFILE", 16 );
	Ftr.TrailingPeriod = '.';
	Ar.Serialize( &Ftr, sizeof(Ftr) );

	return TRUE;
#endif
}
IMPLEMENT_CLASS(UTextureExporterTGA);

#if UE3_RETAIL_TD
void URenderTargetExporterTGA::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UTextureRenderTarget2D::StaticClass();
	PreferredFormatIndex = FormatExtension.AddItem(TEXT("TGA"));
	FormatDescription.AddItem(TEXT("Targa"));
}

UBOOL URenderTargetExporterTGA::ExportBinary(UObject*, const TCHAR*, FArchive&, FFeedbackContext*, INT, DWORD)
{
	return FALSE;
}

IMPLEMENT_CLASS(URenderTargetExporterTGA);

void URenderTargetCubeExporterTGA::StaticConstructor()
{
	UEnum* FaceEnum = new(GetClass(), TEXT("CubeFace"), RF_Public) UEnum();
	TArray<FName> Faces;
	FaceEnum->SetEnums(Faces);
	new(GetClass(), TEXT("CubeFace"), RF_Public) UByteProperty(
		CPP_PROPERTY(CubeFace), TEXT("CubeFace"), CPF_Edit, FaceEnum);
}

void URenderTargetCubeExporterTGA::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UTextureRenderTargetCube::StaticClass();
	PreferredFormatIndex = FormatExtension.AddItem(TEXT("TGA"));
	FormatDescription.AddItem(TEXT("Targa"));
}

UBOOL URenderTargetCubeExporterTGA::ExportBinary(UObject*, const TCHAR*, FArchive&, FFeedbackContext*, INT, DWORD)
{
	return FALSE;
}

IMPLEMENT_CLASS(URenderTargetCubeExporterTGA);

static_assert(sizeof(URenderTargetExporterTGA) == 0x70);
static_assert(sizeof(URenderTargetCubeExporterTGA) == 0x74);
static_assert(offsetof(URenderTargetCubeExporterTGA, CubeFace) == 0x70);
#endif

#if UE3_RETAIL_TD
#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(UTextureRenderTargetFactoryNew) == 0x7c);
static_assert(sizeof(UTextureRenderTargetCubeFactoryNew) == 0x78);
static_assert(sizeof(UTextureExporterPCX) == 0x70);
static_assert(sizeof(UTextureExporterBMP) == 0x70);
static_assert(sizeof(UTextureExporterTGA) == 0x70);
#endif

namespace UE3::RetailEditor
{
	UClass* StaticClassTextureRenderTargetFactoryNew() { return UTextureRenderTargetFactoryNew::StaticClass(); }
	UClass* StaticClassTextureRenderTargetCubeFactoryNew() { return UTextureRenderTargetCubeFactoryNew::StaticClass(); }
	UClass* StaticClassTextureExporterBMP() { return UTextureExporterBMP::StaticClass(); }
	UClass* StaticClassTextureExporterPCX() { return UTextureExporterPCX::StaticClass(); }
	UClass* StaticClassTextureExporterTGA() { return UTextureExporterTGA::StaticClass(); }
	UClass* StaticClassRenderTargetExporterTGA() { return URenderTargetExporterTGA::StaticClass(); }
	UClass* StaticClassRenderTargetCubeExporterTGA() { return URenderTargetCubeExporterTGA::StaticClass(); }
}

#endif
