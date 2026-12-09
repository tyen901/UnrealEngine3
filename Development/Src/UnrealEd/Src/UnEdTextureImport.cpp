/*=============================================================================
	UnEdTextureImport.cpp: Retail Editor texture import.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/
#include "../Inc/Editor.h"
#include "EngineMaterialClasses.h"
#include "../Inc/EditorImageClasses.h"
#include "../Inc/UnEdTextureImport.h"
#include "../../Editor/Inc/MaterialFactoryNew.h"
#include <stddef.h>

namespace UE3::RetailEditor
{
TArray<UObject*>*& PendingInterchangeCubeEdits()
{
	static TArray<UObject*>* Pending = NULL;
	return Pending;
}

UBOOL DeferInterchangeCubeEdit(UObject* Object)
{
	TArray<UObject*>* Pending = PendingInterchangeCubeEdits();
	if (!Pending || !Object->IsA(UTextureCube::StaticClass()))
		return FALSE;
	Pending->AddUniqueItem(Object);
	return TRUE;
}
}

void UTextureFactory::StaticConstructor()
{

	UEnum* Enum = new(GetClass(),TEXT("TextureCompressionSettings"),RF_Public) UEnum();
	TArray<FName> EnumNames;
	EnumNames.AddItem( FName(TEXT("TC_Default")) );
	EnumNames.AddItem( FName(TEXT("TC_Normalmap")) );
	EnumNames.AddItem( FName(TEXT("TC_Displacementmap")) );
	EnumNames.AddItem( FName(TEXT("TC_NormalmapAlpha")) );
	EnumNames.AddItem( FName(TEXT("TC_Grayscale")) );
	EnumNames.AddItem( FName(TEXT("TC_HighDynamicRange")) );
	Enum->SetEnums( EnumNames );

	new(GetClass()->HideCategories) FName(NAME_Object);
	new(GetClass(),TEXT("NoCompression")			,RF_Public) UBoolProperty(CPP_PROPERTY(NoCompression			),TEXT("Compression"),0							);
	new(GetClass(),TEXT("CompressionNoAlpha")		,RF_Public)	UBoolProperty(CPP_PROPERTY(NoAlpha					),TEXT("Compression"),CPF_Edit					);
	new(GetClass(),TEXT("CompressionSettings")		,RF_Public) UByteProperty(CPP_PROPERTY(CompressionSettings		),TEXT("Compression"),CPF_Edit, Enum			);
	new(GetClass(),TEXT("DeferCompression")			,RF_Public) UBoolProperty(CPP_PROPERTY(bDeferCompression		),TEXT("Compression"),CPF_Edit					);
	new(GetClass(),TEXT("Create Material?")			,RF_Public) UBoolProperty(CPP_PROPERTY(bCreateMaterial			),TEXT("Compression"),CPF_Edit					);

	UEnum* TextureGroupEnum = new(GetClass(),TEXT("LODGroup"),RF_Public) UEnum();
	EnumNames.Empty();
#define ADDTEXGROUPNAME(Group) EnumNames.AddItem( FName(TEXT(#Group)) );
	FOREACH_ENUM_TEXTUREGROUP(ADDTEXGROUPNAME)
#undef ADDTEXGROUPNAME
	TextureGroupEnum->SetEnums( EnumNames );

	UEnum* BlendEnum = new(GetClass(),TEXT("Blending"),RF_Public) UEnum();
	EnumNames.Empty();
	EnumNames.AddItem( FName(TEXT("BLEND_Opaque")) );
	EnumNames.AddItem( FName(TEXT("BLEND_Masked")) );
	EnumNames.AddItem( FName(TEXT("BLEND_Translucent")) );
	EnumNames.AddItem( FName(TEXT("BLEND_Additive")) );
	EnumNames.AddItem( FName(TEXT("BLEND_Modulate")) );
	BlendEnum->SetEnums( EnumNames );

	UEnum* LightingModelEnum = new(GetClass(),TEXT("Lighting Model"),RF_Public) UEnum();
	EnumNames.Empty();
	EnumNames.AddItem( FName(TEXT("MLM_Phong")) );
	EnumNames.AddItem( FName(TEXT("MLM_NonDirectional")) );
	EnumNames.AddItem( FName(TEXT("MLM_Unlit")) );
	EnumNames.AddItem( FName(TEXT("MLM_Custom")) );
	LightingModelEnum->SetEnums( EnumNames );

	new(GetClass(),TEXT("RGB To Diffuse")				,RF_Public) UBoolProperty(CPP_PROPERTY(bRGBToDiffuse			),TEXT("Create Material"),	CPF_Edit					);
	new(GetClass(),TEXT("RGB To Emissive")			,RF_Public) UBoolProperty(CPP_PROPERTY(bRGBToEmissive			),TEXT("Create Material"),	CPF_Edit					);
	new(GetClass(),TEXT("Alpha To Specular")			,RF_Public) UBoolProperty(CPP_PROPERTY(bAlphaToSpecular			),TEXT("Create Material"),	CPF_Edit					);
	new(GetClass(),TEXT("Alpha To Emissive")			,RF_Public) UBoolProperty(CPP_PROPERTY(bAlphaToEmissive			),TEXT("Create Material"),	CPF_Edit					);
	new(GetClass(),TEXT("Alpha To Opacity")			,RF_Public) UBoolProperty(CPP_PROPERTY(bAlphaToOpacity			),TEXT("Create Material"),	CPF_Edit					);
	new(GetClass(),TEXT("Alpha To Opacity Mask")		,RF_Public) UBoolProperty(CPP_PROPERTY(bAlphaToOpacityMask		),TEXT("Create Material"),	CPF_Edit					);
	new(GetClass(),TEXT("Two Sided?")				,RF_Public) UBoolProperty(CPP_PROPERTY(bTwoSided				),TEXT("Create Material"),	CPF_Edit					);
	new(GetClass(),TEXT("Blending")					,RF_Public) UByteProperty(CPP_PROPERTY(Blending					),TEXT("Create Material"),	CPF_Edit, BlendEnum			);
	new(GetClass(),TEXT("Lighting Model")			,RF_Public) UByteProperty(CPP_PROPERTY(LightingModel			),TEXT("Create Material"),	CPF_Edit, LightingModelEnum	);
	new(GetClass(),TEXT("LODGroup")					,RF_Public) UByteProperty(CPP_PROPERTY(LODGroup					),TEXT("Create Material"),	CPF_Edit, TextureGroupEnum	);
	new(GetClass(),TEXT("FlipBook")					,RF_Public) UBoolProperty(CPP_PROPERTY(bFlipBook				),TEXT("FlipBook"),			CPF_Edit					);
	new(GetClass(),TEXT("Dither Mip-maps alpha?")		,RF_Public) UBoolProperty(CPP_PROPERTY(bDitherMipMapAlpha		),TEXT("DitherMipMaps"),	CPF_Edit					);


	new(GetClass(),TEXT("Preserve border R")	,RF_Public) UBoolProperty(CPP_PROPERTY(bPreserveBorderR		),TEXT("PreserverBorderR"),	 CPF_Edit			);
	new(GetClass(),TEXT("Preserve border G")	,RF_Public) UBoolProperty(CPP_PROPERTY(bPreserveBorderG		),TEXT("PreserverBorderG"),	 CPF_Edit			);
	new(GetClass(),TEXT("Preserve border B")	,RF_Public) UBoolProperty(CPP_PROPERTY(bPreserveBorderB		),TEXT("PreserverBorderB"),	 CPF_Edit			);
	new(GetClass(),TEXT("Preserve border A")	,RF_Public) UBoolProperty(CPP_PROPERTY(bPreserveBorderA		),TEXT("PreserverBorderA"),	 CPF_Edit			);

}


void UTextureFactory::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UTexture2D::StaticClass();
	new(Formats) FString(TEXT("bmp;Texture"));
#if _WINDOWS && !CONSOLE
	new(Formats) FString(TEXT("png;Texture"));
#endif
	new(Formats) FString(TEXT("pcx;Texture"));
	new(Formats) FString(TEXT("tga;Texture"));
	new(Formats) FString(TEXT("float;Texture"));
	new(Formats) FString(TEXT("psd;Texture"));
	bCreateNew = FALSE;
	bEditorImport = TRUE;
}

UTextureFactory::UTextureFactory()
{
	bEditorImport = TRUE;
	bFlipBook = FALSE;
}

UTexture2D* UTextureFactory::CreateTexture(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags)
{
	return CastChecked<UTexture2D>(StaticConstructObject(
		bFlipBook ? UTextureFlipBook::StaticClass() : Class, InParent, Name, Flags));
}

UTexture2D* UTextureFactory::ImportSourceImage(UClass* Class, UObject* Outer, FName Name, EObjectFlags Flags,
	const FString& Filename, FFeedbackContext* Warn)
{
	if (!Class || !Class->IsChildOf(UTexture2D::StaticClass()))
		return NULL;
	UObject* Existing = StaticFindObjectFast(Class, Outer, Name, TRUE);

	// A nested PNG import must not change the path used by its enclosing text factory.
	const TGuardValue<FString> EnclosingFile(CurrentFilename, CurrentFilename);
	UTextureFactory* Factory = new UTextureFactory;
	Factory->NoCompression = Existing ? CastChecked<UTexture2D>(Existing)->CompressionNone
		: Class->GetDefaultObject<UTexture2D>()->CompressionNone;
	SuppressImportOverwriteDialog();
	return Cast<UTexture2D>(StaticImportObject(Class, Outer, Name, Flags, *Filename, NULL, Factory, NULL, Warn));
}

UBOOL UTextureFactory::bSuppressImportOverwriteDialog = FALSE;

void UTextureFactory::SuppressImportOverwriteDialog()
{
	bSuppressImportOverwriteDialog = TRUE;
}

namespace
{
	UBOOL ValidTextureDimensions(INT Width, INT Height)
	{
		return Width > 0 && Height > 0
			&& appIsPowerOfTwo(Width) && appIsPowerOfTwo(Height)
			&& QWORD(Width) * Height <= QWORD(MAXINT) / sizeof(FColor);
	}

	WORD ReadImageBE16(const BYTE* Bytes)
	{
		return (WORD(Bytes[0]) << 8) | Bytes[1];
	}

	DWORD ReadImageBE32(const BYTE* Bytes)
	{
		return (DWORD(Bytes[0]) << 24) | (DWORD(Bytes[1]) << 16)
			| (DWORD(Bytes[2]) << 8) | Bytes[3];
	}

	UBOOL ReadPSDComposite(FColor* Dest, INT Width, INT Height, INT Channels,
		const BYTE* Cursor, const BYTE* End)
	{
		for (INT Section = 0; Section < 3; ++Section)
		{
			if (End - Cursor < 4)
				return FALSE;
			const DWORD Length = ReadImageBE32(Cursor);
			Cursor += 4;
			if (QWORD(End - Cursor) < Length)
				return FALSE;
			Cursor += Length;
		}

		if (End - Cursor < 2)
			return FALSE;
		const WORD Compression = ReadImageBE16(Cursor);
		Cursor += 2;
		const INT Texels = Width * Height;
		if (Compression == 0)
		{
			if (QWORD(End - Cursor) < QWORD(Texels) * Channels)
				return FALSE;
			for (INT Pixel = 0; Pixel < Texels; ++Pixel)
			{
				Dest[Pixel] = FColor(Cursor[Pixel], Cursor[Texels + Pixel], Cursor[2 * Texels + Pixel],
					Channels == 4 ? Cursor[3 * Texels + Pixel] : 255);
			}
			return TRUE;
		}
		if (Compression != 1 || QWORD(End - Cursor) < QWORD(Channels) * Height * sizeof(WORD))
			return FALSE;

		const BYTE* Rows = Cursor;
		Cursor += Channels * Height * sizeof(WORD);
		for (INT Pixel = 0; Pixel < Texels; ++Pixel)
			Dest[Pixel].A = 255;

		const INT ColorOffsets[] = {
			STRUCT_OFFSET(FColor, R), STRUCT_OFFSET(FColor, G),
			STRUCT_OFFSET(FColor, B), STRUCT_OFFSET(FColor, A)
		};
		for (INT Plane = 0; Plane < Channels; ++Plane)
		{
			for (INT Y = 0; Y < Height; ++Y)
			{
				const WORD RowSize = ReadImageBE16(Rows);
				Rows += sizeof(WORD);
				if (End - Cursor < RowSize)
					return FALSE;
				const BYTE* RowEnd = Cursor + RowSize;
				INT X = 0;
				while (Cursor < RowEnd)
				{
					const SBYTE Code = SBYTE(*Cursor++);
					if (Code == -128)
						continue;
					const UBOOL bRepeat = Code < 0;
					const INT Count = bRepeat ? 1 - Code : 1 + Code;
					if (Count > Width - X || RowEnd - Cursor < (bRepeat ? 1 : Count))
						return FALSE;
					const BYTE Value = bRepeat ? *Cursor++ : 0;
					for (INT I = 0; I < Count; ++I, ++X)
					{
						BYTE* Color = reinterpret_cast<BYTE*>(&Dest[Y * Width + X]);
						Color[ColorOffsets[Plane]] = bRepeat ? Value : *Cursor++;
					}
				}
				if (X != Width)
					return FALSE;
			}
		}
		return TRUE;
	}

	UBOOL ReadPCXRun(const BYTE*& Cursor, const BYTE* End, BYTE& Value, INT& Count)
	{
		if (Cursor == End)
			return FALSE;
		Value = *Cursor++;
		Count = 1;
		if ((Value & 0xc0) == 0xc0)
		{
			Count = Value & 0x3f;
			if (!Count || Cursor == End)
				return FALSE;
			Value = *Cursor++;
		}
		return TRUE;
	}

	UBOOL ReadPCXPixels(FColor* Dest, INT Width, INT Height, const FPCXFileHeader& Header,
		const BYTE*& Cursor, const BYTE* End)
	{
		if (Header.NumPlanes == 1)
		{
			constexpr INT PaletteBytes = 256 * 3;
			if (End - Cursor < PaletteBytes)
				return FALSE;
			End -= PaletteBytes;
			FColor Palette[256];
			for (INT I = 0; I < ARRAY_COUNT(Palette); ++I)
				Palette[I] = FColor(End[I * 3], End[I * 3 + 1], End[I * 3 + 2], I ? 255 : 0);
			INT Pixels = Width * Height;
			while (Pixels)
			{
				BYTE Index;
				INT Count;
				if (!ReadPCXRun(Cursor, End, Index, Count) || Count > Pixels)
					return FALSE;
				Pixels -= Count;
				for (INT I = 0; I < Count; ++I)
					*Dest++ = Palette[Index];
			}
			return TRUE;
		}

		for (INT I = 0; I < Width * Height; ++I)
			Dest[I] = FColor(0, 0, 0, 255);
		const INT PlaneWidth = Min<INT>(Header.BytesPerLine, Width);
		const INT ColorOffsets[] = {
			STRUCT_OFFSET(FColor, R), STRUCT_OFFSET(FColor, G), STRUCT_OFFSET(FColor, B)
		};
		for (INT Y = 0; Y < Height; ++Y)
		{
			BYTE Color = 0;
			INT Run = 0;
			for (INT Plane = 0; Plane < 3; ++Plane)
			{
				for (INT X = 0; X < PlaneWidth; ++X)
				{
					if (!Run && !ReadPCXRun(Cursor, End, Color, Run))
						return FALSE;
					BYTE* Pixel = reinterpret_cast<BYTE*>(&Dest[Y * Width + X]);
					Pixel[ColorOffsets[Plane]] = Color;
					--Run;
				}
			}
		}
		return TRUE;
	}

	FColor ReadTGAColor(const BYTE* Pixel, INT BytesPerPixel)
	{
		return FColor(Pixel[2], Pixel[1], Pixel[0], BytesPerPixel == 4 ? Pixel[3] : 255);
	}

	UBOOL ReadTGAPixels(void* Dest, const FTGAFileHeader& Header, const BYTE* Start, const BYTE* End)
	{
		const INT ImageOffset = sizeof(FTGAFileHeader) + Header.IdFieldLength
			+ (Header.ColorMapEntrySize + 4) / 8 * Header.ColorMapLength;
		if (End - Start < ImageOffset)
			return FALSE;
		const BYTE* Cursor = Start + ImageOffset;
		const INT BytesPerPixel = Header.BitsPerPixel / 8;
		const INT Texels = Header.Width * Header.Height;
		const UBOOL bRightToLeft = (Header.ImageDescriptor & 0x10) != 0;
		const UBOOL bTopToBottom = (Header.ImageDescriptor & 0x20) != 0;
		INT Position = 0;
		while (Position < Texels)
		{
			INT Count = 1;
			UBOOL bRepeat = FALSE;
			if (Header.ImageTypeCode == 10)
			{
				if (Cursor == End)
					return FALSE;
				const BYTE Packet = *Cursor++;
				Count = (Packet & 0x7f) + 1;
				bRepeat = (Packet & 0x80) != 0;
			}
			if (Count > Texels - Position || End - Cursor < BytesPerPixel * (bRepeat ? 1 : Count))
				return FALSE;
			for (INT I = 0; I < Count; ++I, ++Position)
			{
				INT X = Position % Header.Width;
				INT Y = Position / Header.Width;
				if (bRightToLeft)
					X = Header.Width - X - 1;
				if (!bTopToBottom)
					Y = Header.Height - Y - 1;
				const BYTE* Pixel = Cursor + (bRepeat ? 0 : I * BytesPerPixel);
				const INT Index = Y * Header.Width + X;
				if (BytesPerPixel == 2)
					static_cast<WORD*>(Dest)[Index] = WORD(Pixel[0]) | (WORD(Pixel[1]) << 8);
				else
					static_cast<FColor*>(Dest)[Index] = ReadTGAColor(Pixel, BytesPerPixel);
			}
			Cursor += BytesPerPixel * (bRepeat ? 1 : Count);
		}
		return TRUE;
	}

	void SetTextureMaterialInput(FExpressionInput& Input, UMaterialExpressionTextureSample* Sample,
		const FExpressionOutput& Output, UBOOL bAlpha)
	{
		Input.Expression = Sample;
		Input.Mask = Output.Mask;
		Input.MaskR = bAlpha ? 0 : Output.MaskR;
		Input.MaskG = bAlpha ? 0 : Output.MaskG;
		Input.MaskB = bAlpha ? 0 : Output.MaskB;
		Input.MaskA = bAlpha ? 1 : Output.MaskA;
	}
}

UObject* UTextureFactory::FactoryCreateBinary(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
	UObject* Context, const TCHAR* Type, const BYTE*& Buffer, const BYTE* BufferEnd, FFeedbackContext* Warn)
{
	UTexture2D* ExistingTexture = Cast<UTexture2D>(StaticFindObjectFast(
		bFlipBook ? UTextureFlipBook::StaticClass() : Class, InParent, Name, TRUE));
	const UBOOL bImportTurtleLightmaps = GWorld && GWorld->bUseTurtleLighting;
	UBOOL bUseExistingSettings = bSuppressImportOverwriteDialog && !bImportTurtleLightmaps;
	if (ExistingTexture && !bSuppressImportOverwriteDialog && !bImportTurtleLightmaps)
	{
		if (OverwriteYesOrNoToAllState != ART_YesAll && OverwriteYesOrNoToAllState != ART_NoAll)
		{
			const FString TextureName = Name.ToString();
			OverwriteYesOrNoToAllState = appMsgf(AMT_YesNoYesAllNoAllCancel,
				LocalizeSecure(LocalizeUnrealEd("ImportedTextureAlreadyExists_F"), *TextureName, *TextureName));
		}

		switch (OverwriteYesOrNoToAllState)
		{
		case ART_Yes:
		case ART_YesAll:
			bUseExistingSettings = TRUE;
			break;
		case ART_No:
		case ART_NoAll:
			bUseExistingSettings = FALSE;
			break;
		default:
			return NULL;
		}
	}
	bSuppressImportOverwriteDialog = FALSE;

	struct FTextureSettings
	{
		BYTE AddressX;
		BYTE AddressY;
		BYTE Filter;
		BYTE LODGroup;
		BYTE CompressionSettings;
		INT LODBias;
		UBOOL SRGB;
		UBOOL NeverStream;
		UBOOL CompressionFullDynamicRange;
		UBOOL CompressionNone;
		UBOOL CompressionNoAlpha;
		UBOOL DeferCompression;
		UBOOL bDitherMipMapAlpha;
		UBOOL bPreserveBorderR;
		UBOOL bPreserveBorderG;
		UBOOL bPreserveBorderB;
		UBOOL bPreserveBorderA;
		FLOAT UnpackMin[4];
		FLOAT UnpackMax[4];
	} Saved = {};
	bUseExistingSettings = bUseExistingSettings && ExistingTexture;
	if (bUseExistingSettings)
	{
		Saved.AddressX = ExistingTexture->AddressX;
		Saved.AddressY = ExistingTexture->AddressY;
		Saved.Filter = ExistingTexture->Filter;
		Saved.LODGroup = ExistingTexture->LODGroup;
		Saved.CompressionSettings = ExistingTexture->CompressionSettings;
		Saved.LODBias = ExistingTexture->LODBias;
		Saved.SRGB = ExistingTexture->SRGB;
		Saved.NeverStream = ExistingTexture->NeverStream;
		Saved.CompressionFullDynamicRange = ExistingTexture->CompressionFullDynamicRange;
		Saved.CompressionNone = ExistingTexture->CompressionNone;
		Saved.CompressionNoAlpha = ExistingTexture->CompressionNoAlpha;
		Saved.DeferCompression = ExistingTexture->DeferCompression;
		Saved.bDitherMipMapAlpha = ExistingTexture->bDitherMipMapAlpha;
		Saved.bPreserveBorderR = ExistingTexture->bPreserveBorderR;
		Saved.bPreserveBorderG = ExistingTexture->bPreserveBorderG;
		Saved.bPreserveBorderB = ExistingTexture->bPreserveBorderB;
		Saved.bPreserveBorderA = ExistingTexture->bPreserveBorderA;
		appMemcpy(Saved.UnpackMin, ExistingTexture->UnpackMin, sizeof Saved.UnpackMin);
		appMemcpy(Saved.UnpackMax, ExistingTexture->UnpackMax, sizeof Saved.UnpackMax);
	}

	UTexture2D* Texture = CreateTexture(Class, InParent, Name, Flags);
	const INT Length = BufferEnd - Buffer;
	const INT PSDHeaderBytes = 26;
	if (appStricmp(Type, TEXT("FLOAT")) == 0)
	{
		const INT SrcComponents = 3;
		const INT Dimension = appCeil(appSqrt(Length / sizeof(FLOAT) / SrcComponents));
		if (Dimension <= 0 || QWORD(Dimension) * Dimension * SrcComponents * sizeof(FLOAT) != QWORD(Length))
		{
			Warn->Logf(NAME_Error, TEXT("Couldn't figure out texture dimensions"));
			return NULL;
		}

		Texture->Init(Dimension, Dimension, PF_A8R8G8B8);
		Texture->RGBE = TRUE;
		Texture->SRGB = FALSE;
		Texture->CompressionNoMipmaps = TRUE;
		CompressionSettings = TC_HighDynamicRange;

		FTexture2DMipMap& Mip = Texture->Mips(0);
		FColor* Dest = static_cast<FColor*>(Mip.Data.Lock(LOCK_READ_WRITE));
		const FLOAT* Src = reinterpret_cast<const FLOAT*>(Buffer);
		for (INT Y = 0; Y < Dimension; ++Y)
		{
			for (INT X = 0; X < Dimension; ++X)
			{
				const FLOAT* Pixel = Src + ((Dimension - Y - 1) * Dimension + X) * SrcComponents;
				Dest[Y * Dimension + X] = FLinearColor(Pixel[0], Pixel[1], Pixel[2]).ToRGBE();
			}
		}
		Mip.Data.Unlock();
	}
#if _WINDOWS && !CONSOLE
	else if (appStricmp(Type, TEXT("PNG")) == 0)
	{
		const BYTE Signature[] = {137, 80, 78, 71, 13, 10, 26, 10};
		// FPNGLoader decodes RGB/RGBA into four 8-bit components per pixel.
		constexpr INT BitDepthOffset = 24;
		if (Length <= BitDepthOffset || appMemcmp(Buffer, Signature, sizeof(Signature)) != 0
			|| Buffer[BitDepthOffset] != 8)
		{
			Warn->Logf(NAME_Error, TEXT("Expected an 8-bit RGB or RGBA PNG texture"));
			return NULL;
		}

		FPNGLoader Loader(Buffer, Length);
		if (!ValidTextureDimensions(Loader.Width(), Loader.Height()))
		{
			Warn->Logf(NAME_Error, TEXT("Texture dimensions are not valid powers of two"));
			return NULL;
		}

		Texture->Init(Loader.Width(), Loader.Height(), PF_A8R8G8B8);
		FTexture2DMipMap& Mip = Texture->Mips(0);
		const UBOOL bDecoded = Loader.Decode(static_cast<BYTE*>(Mip.Data.Lock(LOCK_READ_WRITE)));
		Mip.Data.Unlock();
		if (!bDecoded)
		{
			Texture->MarkPendingKill();
			Warn->Logf(NAME_Error, TEXT("Failed to decode PNG texture"));
			return NULL;
		}
	}
#endif
	else if (Length >= INT(sizeof(FBitmapFileHeader) + sizeof(FBitmapInfoHeader)) && Buffer[0] == 'B' && Buffer[1] == 'M')
	{
		const FBitmapFileHeader& File = *reinterpret_cast<const FBitmapFileHeader*>(Buffer);
		const FBitmapInfoHeader& Info = *reinterpret_cast<const FBitmapInfoHeader*>(Buffer + sizeof(FBitmapFileHeader));
		if (!ValidTextureDimensions(Info.biWidth, Info.biHeight))
		{
			Warn->Logf(NAME_Error, TEXT("Texture dimensions are not powers of two"));
			return NULL;
		}
		if (Info.biCompression != BCBI_RGB)
		{
			Warn->Logf(NAME_Error, TEXT("RLE compression of BMP images not supported"));
			return NULL;
		}
		if (Info.biPlanes == 1 && Info.biBitCount == 16)
		{
			Warn->Logf(NAME_Error, TEXT("BMP 16 bit format no longer supported. Use terrain tools for importing/exporting heightmaps."));
			return NULL;
		}
		if (Info.biPlanes != 1 || (Info.biBitCount != 8 && Info.biBitCount != 24))
		{
			Warn->Logf(NAME_Error, TEXT("BMP uses an unsupported format (%i/%i)"), Info.biPlanes, Info.biBitCount);
			return NULL;
		}
		const DWORD BytesPerPixel = Info.biBitCount / 8;
		const QWORD Stride = (QWORD(Info.biWidth) * BytesPerPixel + 3) & ~QWORD(3);
		if (QWORD(File.bfOffBits) + Stride * Info.biHeight > QWORD(Length))
			return NULL;

		FColor Palette[256];
		if (BytesPerPixel == 1)
		{
			const DWORD PaletteOffset = sizeof(FBitmapFileHeader) + sizeof(FBitmapInfoHeader);
			const DWORD PaletteCount = Info.biClrUsed ? Info.biClrUsed : ARRAY_COUNT(Palette);
			if (PaletteCount > ARRAY_COUNT(Palette) || PaletteOffset + PaletteCount * 4 > File.bfOffBits)
				return NULL;
			const BYTE* Colors = Buffer + PaletteOffset;
			for (DWORD I = 0; I < ARRAY_COUNT(Palette); ++I)
			{
				Palette[I] = I < PaletteCount
					? FColor(Colors[I * 4 + 2], Colors[I * 4 + 1], Colors[I * 4], Colors[I * 4 + 3])
					: FColor(0, 0, 0, 255);
			}
		}

		Texture->Init(Info.biWidth, Info.biHeight, PF_A8R8G8B8);
		FTexture2DMipMap& Mip = Texture->Mips(0);
		FColor* Dest = static_cast<FColor*>(Mip.Data.Lock(LOCK_READ_WRITE));
		for (DWORD Y = 0; Y < Info.biHeight; ++Y)
		{
			const BYTE* Row = Buffer + File.bfOffBits + Stride * (Info.biHeight - Y - 1);
			for (DWORD X = 0; X < Info.biWidth; ++X)
			{
				const BYTE* Pixel = Row + X * BytesPerPixel;
				Dest[Y * Info.biWidth + X] = BytesPerPixel == 1
					? Palette[Pixel[0]] : FColor(Pixel[2], Pixel[1], Pixel[0], 255);
			}
		}
		Mip.Data.Unlock();
	}
	else if (Length >= INT(sizeof(FPCXFileHeader)) && Buffer[0] == 10)
	{
		const FPCXFileHeader& Header = *reinterpret_cast<const FPCXFileHeader*>(Buffer);
		const INT Width = Header.XMax + 1 - Header.XMin;
		const INT Height = Header.YMax + 1 - Header.YMin;
		if (!ValidTextureDimensions(Width, Height))
		{
			Warn->Logf(NAME_Error, TEXT("Texture dimensions are not powers of two"));
			return NULL;
		}
		if (Header.BitsPerPixel != 8 || (Header.NumPlanes != 1 && Header.NumPlanes != 3))
		{
			Warn->Logf(NAME_Error, TEXT("PCX uses an unsupported format (%i/%i)"), Header.NumPlanes, Header.BitsPerPixel);
			return NULL;
		}

		Buffer += sizeof(FPCXFileHeader);
		Texture->Init(Width, Height, PF_A8R8G8B8);
		FTexture2DMipMap& Mip = Texture->Mips(0);
		FColor* Dest = static_cast<FColor*>(Mip.Data.Lock(LOCK_READ_WRITE));
		const UBOOL bDecoded = ReadPCXPixels(Dest, Width, Height, Header, Buffer, BufferEnd);
		Mip.Data.Unlock();
		if (!bDecoded)
			return NULL;
	}
	else if (Length >= INT(sizeof(FTGAFileHeader)) && (Buffer[2] == 2 || Buffer[2] == 10))
	{
		const FTGAFileHeader& Header = *reinterpret_cast<const FTGAFileHeader*>(Buffer);
		if (!Header.Width || !appIsPowerOfTwo(Header.Width))
		{
			Warn->Logf(NAME_Error, TEXT("Can't import non-power of two texture width (%i)"), Header.Width);
			return NULL;
		}
		if (!ValidTextureDimensions(Header.Width, Header.Height))
		{
			Warn->Logf(NAME_Error, TEXT("Can't import non-power of two texture height (%i)"), Header.Height);
			return NULL;
		}
		if (Header.BitsPerPixel != 16 && Header.BitsPerPixel != 24 && Header.BitsPerPixel != 32)
		{
			Warn->Logf(NAME_Error, Header.ImageTypeCode == 10
				? TEXT("TGA uses an unsupported rle-compressed bit-depth: %u")
				: TEXT("TGA uses an unsupported bit-depth: %u"), Header.BitsPerPixel);
			return NULL;
		}

		Texture->Init(Header.Width, Header.Height, Header.BitsPerPixel == 16 ? PF_G16 : PF_A8R8G8B8);
		FTexture2DMipMap& Mip = Texture->Mips(0);
		void* Dest = Mip.Data.Lock(LOCK_READ_WRITE);
		const UBOOL bDecoded = ReadTGAPixels(Dest, Header, Buffer, BufferEnd);
		Mip.Data.Unlock();
		if (!bDecoded)
			return NULL;
	}
	else if (Length > PSDHeaderBytes && ReadImageBE32(Buffer) == 0x38425053)
	{
		const INT Channels = ReadImageBE16(Buffer + 12);
		const INT Height = ReadImageBE32(Buffer + 14);
		const INT Width = ReadImageBE32(Buffer + 18);
		if (Width <= 0 || !appIsPowerOfTwo(Width))
		{
			Warn->Logf(NAME_Error, TEXT("Can't import non-power of two texture width (%i)"), Width);
			return NULL;
		}
		if (!ValidTextureDimensions(Width, Height))
		{
			Warn->Logf(NAME_Error, TEXT("Can't import non-power of two texture height (%i)"), Height);
			return NULL;
		}
		if (ReadImageBE16(Buffer + 4) != 1 || (Channels != 3 && Channels != 4) || ReadImageBE16(Buffer + 24) != 3)
		{
			Warn->Logf(TEXT("Format of this PSD is not supported"));
			return NULL;
		}

		Texture->Init(Width, Height, PF_A8R8G8B8);
		FTexture2DMipMap& Mip = Texture->Mips(0);
		FColor* Dest = static_cast<FColor*>(Mip.Data.Lock(LOCK_READ_WRITE));
		const UBOOL bDecoded = ReadPSDComposite(Dest, Width, Height, Channels, Buffer + PSDHeaderBytes, BufferEnd);
		Mip.Data.Unlock();
		if (!bDecoded)
		{
			Warn->Logf(TEXT("Failed to read this PSD"));
			return NULL;
		}
	}
	else
	{
		Warn->Logf(NAME_Error, TEXT("Bad image format for texture import"));
		return NULL;
	}

	const UBOOL bNormalMapLODGroup = LODGroup == TEXTUREGROUP_WorldNormalMap
		|| LODGroup == TEXTUREGROUP_CharacterNormalMap || LODGroup == TEXTUREGROUP_VehicleNormalMap
		|| LODGroup == TEXTUREGROUP_WeaponNormalMap;
	if (bNormalMapLODGroup && CompressionSettings == TC_Default)
		CompressionSettings = TC_Normalmap;

	Texture->LODGroup = LODGroup;
	if (CompressionSettings != TC_Normalmap && CompressionSettings != TC_NormalmapAlpha)
	{
		if (bImportTurtleLightmaps)
			Texture->LODGroup = TEXTUREGROUP_LightAndShadowMap;
	}
	else
	{
		Texture->SRGB = FALSE;
		const FLOAT NormalMapUnpackMin[4] = {-1, -1, -1, 0};
		const FLOAT NormalMapUnpackMax[4] = {1, 1, 1, 1};
		appMemcpy(Texture->UnpackMin, NormalMapUnpackMin, sizeof NormalMapUnpackMin);
		appMemcpy(Texture->UnpackMax, NormalMapUnpackMax, sizeof NormalMapUnpackMax);
		if (!bNormalMapLODGroup)
			Texture->LODGroup = TEXTUREGROUP_WorldNormalMap;
	}

	Texture->CompressionSettings = CompressionSettings;
	Texture->CompressionNone = NoCompression;
	Texture->CompressionNoAlpha = NoAlpha;
	Texture->DeferCompression = bDeferCompression;
	Texture->bDitherMipMapAlpha = bDitherMipMapAlpha;
	Texture->bPreserveBorderR = bPreserveBorderR;
	Texture->bPreserveBorderG = bPreserveBorderG;
	Texture->bPreserveBorderB = bPreserveBorderB;
	Texture->bPreserveBorderA = bPreserveBorderA;
	Texture->SourceFilePath = CurrentFilename;
	Texture->SourceFileTimestamp.Empty();
	FFileManager::FTimeStamp Timestamp;
	if (GFileManager->GetTimestamp(*CurrentFilename, Timestamp))
		FFileManager::FTimeStamp::TimestampToFString(Timestamp, Texture->SourceFileTimestamp);

	if (bUseExistingSettings)
	{
		Texture->AddressX = Saved.AddressX;
		Texture->AddressY = Saved.AddressY;
		Texture->Filter = Saved.Filter;
		Texture->LODGroup = Saved.LODGroup;
		Texture->CompressionSettings = Saved.CompressionSettings;
		Texture->LODBias = Saved.LODBias;
		Texture->SRGB = Saved.SRGB;
		Texture->NeverStream = Saved.NeverStream;
		Texture->CompressionFullDynamicRange = Saved.CompressionFullDynamicRange;
		Texture->CompressionNone = Saved.CompressionNone;
		Texture->CompressionNoAlpha = Saved.CompressionNoAlpha;
		Texture->DeferCompression = Saved.DeferCompression;
		Texture->bDitherMipMapAlpha = Saved.bDitherMipMapAlpha;
		Texture->bPreserveBorderR = Saved.bPreserveBorderR;
		Texture->bPreserveBorderG = Saved.bPreserveBorderG;
		Texture->bPreserveBorderB = Saved.bPreserveBorderB;
		Texture->bPreserveBorderA = Saved.bPreserveBorderA;
		appMemcpy(Texture->UnpackMin, Saved.UnpackMin, sizeof Saved.UnpackMin);
		appMemcpy(Texture->UnpackMax, Saved.UnpackMax, sizeof Saved.UnpackMax);
	}

	if (Texture->Format == PF_A8R8G8B8)
	{
		FTexture2DMipMap& Mip = Texture->Mips(0);
		Texture->SetUncompressedSourceArt(Mip.Data.Lock(LOCK_READ_ONLY), Mip.Data.GetBulkDataSize());
		Mip.Data.Unlock();
	}
	else
	{
		Texture->CompressionNone = TRUE;
	}
	// Allocation only needs the decoded PNG and editable source.
	if (!UE3::RetailEditor::DefersInterchangeEditChange())
		Texture->PostEditChange();

	if (bCreateMaterial)
	{
		UMaterialFactoryNew* Factory = new UMaterialFactoryNew;
		const FName MaterialName(*FString::Printf(TEXT("%s_Mat"), *Name.ToString()));
		UMaterial* Material = CastChecked<UMaterial>(Factory->FactoryCreateNew(
			UMaterial::StaticClass(), InParent, MaterialName, Flags, Context, Warn));
		UMaterialExpressionTextureSample* Sample = ConstructObject<UMaterialExpressionTextureSample>(
			UMaterialExpressionTextureSample::StaticClass(), Material);
		Sample->Texture = Texture;
		Material->Expressions.AddItem(Sample);
		TArray<FExpressionOutput> Outputs;
		Sample->GetOutputs(Outputs);

		if (!bRGBToDiffuse && !bRGBToEmissive && !bAlphaToSpecular && !bAlphaToEmissive && !bAlphaToOpacity && !bAlphaToOpacityMask)
			bRGBToDiffuse = TRUE;
		if (bRGBToDiffuse)
			SetTextureMaterialInput(Material->DiffuseColor, Sample, Outputs(0), FALSE);
		if (bRGBToEmissive)
			SetTextureMaterialInput(Material->EmissiveColor, Sample, Outputs(0), FALSE);
		if (bAlphaToSpecular)
			SetTextureMaterialInput(Material->SpecularColor, Sample, Outputs(0), TRUE);
		if (bAlphaToEmissive)
			SetTextureMaterialInput(Material->EmissiveColor, Sample, Outputs(0), TRUE);
		if (bAlphaToOpacity)
			SetTextureMaterialInput(Material->Opacity, Sample, Outputs(0), TRUE);
		if (bAlphaToOpacityMask)
			SetTextureMaterialInput(Material->OpacityMask, Sample, Outputs(0), TRUE);

		Material->TwoSided = bTwoSided;
		Material->BlendMode = Blending;
		Material->LightingModel = LightingModel;
	}
	return Texture;
}


IMPLEMENT_CLASS(UTextureFactory);

namespace
{
constexpr BYTE FontRemap[] =
{
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
	16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
	32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
	48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
	64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
	80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95,
	96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111,
	112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	26, 173, 184, 156, 207, 190, 124, 245, 28, 184, 166, 174, 170, 196, 169, 238,
	248, 241, 253, 252, 239, 230, 244, 250, 247, 251, 248, 175, 172, 171, 243, 168,
	183, 181, 182, 199, 142, 143, 146, 128, 212, 144, 210, 211, 222, 214, 215, 216,
	209, 165, 227, 224, 226, 229, 153, 158, 157, 235, 233, 234, 154, 237, 231, 225,
	133, 160, 131, 196, 132, 134, 145, 135, 138, 130, 136, 137, 141, 161, 140, 139,
	208, 164, 149, 162, 147, 228, 148, 246, 155, 151, 163, 150, 129, 236, 232, 152,
};
constexpr BYTE GlyphBorder = 255;
constexpr INT FirstAtlasGlyph = 32;

UBOOL ScanFontBox(const BYTE* Data, INT Stride, INT Height, INT X, INT Y, INT& Width, INT& BoxHeight)
{
	if (X + 1 >= Stride || Y + 1 >= Height)
	{
		return FALSE;
	}

	INT Right = X + 1;
	while (Right < Stride && Data[Y * Stride + Right] == GlyphBorder &&
		Data[(Y + 1) * Stride + Right] != GlyphBorder)
	{
		++Right;
	}
	if (Right == Stride || Data[Y * Stride + Right] != GlyphBorder)
	{
		return FALSE;
	}

	INT Bottom = Y + 1;
	while (Bottom < Height && Data[Bottom * Stride + X] == GlyphBorder &&
		Data[Bottom * Stride + X + 1] != GlyphBorder)
	{
		++Bottom;
	}
	if (Bottom == Height || Data[Bottom * Stride + X] != GlyphBorder)
	{
		return FALSE;
	}

	Width = Right - X - 1;
	BoxHeight = Bottom - Y - 1;
	return TRUE;
}
}

IMPLEMENT_CLASS(UFontFactory);
static_assert(sizeof(UFontFactory) == 0xbc);

void UFontFactory::InitializeIntrinsicPropertyValues()
{
	Super::InitializeIntrinsicPropertyValues();
	SupportedClass = UFont::StaticClass();
	bEditorImport = FALSE;
	LODGroup = TEXTUREGROUP_UI;
}

UObject* UFontFactory::FactoryCreateBinary(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
	UObject* Context, const TCHAR* Type, const BYTE*& Buffer, const BYTE* BufferEnd, FFeedbackContext* Warn)
{
	check(Class == UFont::StaticClass());
	UFont* Font = new(InParent, Name, Flags) UFont;
	UTexture2D* Texture = Cast<UTexture2D>(Super::FactoryCreateBinary(
		UTexture2D::StaticClass(), Font, NAME_None, RF_Public, Context, Type, Buffer, BufferEnd, Warn));
	if (!Texture || !Texture->Mips.Num())
	{
		Font->MarkPendingKill();
		return NULL;
	}

	const INT Width = Texture->SizeX;
	const INT Height = Texture->SizeY;
	FTexture2DMipMap& TopMip = Texture->Mips(0);
	if (Width <= 0 || Height <= 0 || static_cast<QWORD>(Width) * Height > TopMip.Data.GetBulkDataSize())
	{
		Font->MarkPendingKill();
		return NULL;
	}

	Texture->LODGroup = TEXTUREGROUP_UI;
	Font->Textures.AddItem(Texture);
	Font->Characters.AddZeroed(ARRAY_COUNT(FontRemap));

	const BYTE* Pixels = static_cast<const BYTE*>(TopMip.Data.Lock(LOCK_READ_ONLY));
	INT Glyph = FirstAtlasGlyph;
	for (INT Y = 0; Y < Height && Glyph < Font->Characters.Num();)
	{
		INT X = 0;
		while (Y < Height && Pixels[Y * Width + X] != GlyphBorder)
		{
			if (++X == Width)
			{
				X = 0;
				++Y;
			}
		}

		INT RowHeight = 0;
		INT GlyphWidth, GlyphHeight;
		while (Glyph < Font->Characters.Num() && ScanFontBox(Pixels, Width, Height, X, Y, GlyphWidth, GlyphHeight))
		{
			FFontCharacter& Character = Font->Characters(Glyph++);
			Character.StartU = X + 1;
			Character.StartV = Y + 1;
			Character.USize = GlyphWidth;
			Character.VSize = GlyphHeight;
			Character.TextureIndex = 0;
			X += GlyphWidth + 1;
			RowHeight = Max(RowHeight, GlyphHeight);
		}
		Y += RowHeight + 1;
	}
	TopMip.Data.Unlock();

	for (INT Index = 0; Index < Texture->Mips.Num(); ++Index)
	{
		FTexture2DMipMap& Mip = Texture->Mips(Index);
		BYTE* Data = static_cast<BYTE*>(Mip.Data.Lock(LOCK_READ_WRITE));
		for (INT Pixel = 0; Pixel < Mip.Data.GetBulkDataSize(); ++Pixel)
		{
			if (Data[Pixel] == GlyphBorder)
			{
				Data[Pixel] = 0;
			}
		}
		Mip.Data.Unlock();
	}

	const TArray<FFontCharacter> Glyphs = Font->Characters;
	for (INT Index = 0; Index < Font->Characters.Num(); ++Index)
	{
		Font->Characters(Index) = Glyphs(FontRemap[Index]);
	}
	Font->CacheCharacterCountAndMaxCharHeight();
	Font->CacheHasKerningPairs();
	return Font;
}


#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(UTextureFactory) == 0xbc);
static_assert(offsetof(UTextureFactory, CompressionSettings) == 0x7c);
static_assert(offsetof(UTextureFactory, bFlipBook) == 0xa4);
static_assert(offsetof(UTextureFactory, bPreserveBorderA) == 0xb8);
#endif

namespace UE3::RetailEditor
{
	UClass* StaticClassTextureFactory() { return UTextureFactory::StaticClass(); }
	UClass* StaticClassFontFactory() { return UFontFactory::StaticClass(); }
}
