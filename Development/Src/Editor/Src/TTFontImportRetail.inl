#include "../../UnrealEd/Inc/Editor.h"
#include "../../UnrealEd/Inc/UnEdTextureImport.h"
#include <algorithm>

class UTrueTypeFontFactory : public UFontFactory
{
	DECLARE_CLASS_INTRINSIC(UTrueTypeFontFactory,UFontFactory,CLASS_CollapseCategories,Editor)

	UFontImportOptions* ImportOptions;

	void StaticConstructor();
	void InitializeIntrinsicPropertyValues();
	void SetupFontImportOptions();
	UObject* FactoryCreateNew(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
		UObject* Context, FFeedbackContext* Warn) override;

protected:
	UBOOL ImportTrueTypeFont(UFont* Font, FFeedbackContext* Warn, const TArray<FLOAT>& ResHeights);
};

class UTrueTypeMultiFontFactory : public UTrueTypeFontFactory
{
	DECLARE_CLASS_INTRINSIC(UTrueTypeMultiFontFactory,UTrueTypeFontFactory,CLASS_CollapseCategories,Editor)

	TArray<FLOAT> ResTests;
	TArray<FLOAT> ResHeights;
	TArrayNoInit<UFont*> ResFonts;

	void StaticConstructor();
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateNew(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
		UObject* Context, FFeedbackContext* Warn) override;
};

IMPLEMENT_CLASS(UTrueTypeFontFactory);
IMPLEMENT_CLASS(UTrueTypeMultiFontFactory);

static_assert(sizeof(UTrueTypeFontFactory) == 0xc0);
static_assert(offsetof(UTrueTypeFontFactory, ImportOptions) == 0xbc);
static_assert(sizeof(UTrueTypeMultiFontFactory) == 0xe4);
static_assert(offsetof(UTrueTypeMultiFontFactory, ResTests) == 0xc0);
static_assert(offsetof(UTrueTypeMultiFontFactory, ResHeights) == 0xcc);
static_assert(offsetof(UTrueTypeMultiFontFactory, ResFonts) == 0xd8);

namespace
{
constexpr INT DefaultCharacterCount = 256;
constexpr INT UnicodeCharacterCount = 1 << 16;
constexpr INT MaxFontTexturePages = MAXBYTE + 1;

struct FFontPage
{
	HDC DC;
	HFONT Font;
	HBITMAP Bitmap;
	HGDIOBJ PreviousFont;
	HGDIOBJ PreviousBitmap;
	DWORD* Pixels;

	FFontPage()
		: DC(NULL), Font(NULL), Bitmap(NULL), PreviousFont(NULL), PreviousBitmap(NULL), Pixels(NULL)
	{
		if (HDC Screen = GetDC(NULL))
		{
			DC = CreateCompatibleDC(Screen);
			ReleaseDC(NULL, Screen);
		}
	}

	~FFontPage()
	{
		if (PreviousBitmap)
		{
			SelectObject(DC, PreviousBitmap);
		}
		if (PreviousFont)
		{
			SelectObject(DC, PreviousFont);
		}
		if (Bitmap)
		{
			DeleteObject(Bitmap);
		}
		if (Font)
		{
			DeleteObject(Font);
		}
		if (DC)
		{
			DeleteDC(DC);
		}
	}

	void Clear(INT Width, INT Height)
	{
		const RECT Bounds = {0, 0, Width, Height};
		FillRect(DC, &Bounds, (HBRUSH)GetStockObject(BLACK_BRUSH));
	}
};

FString FontPageName(const UFont& Font, INT Page)
{
	const FString Suffix = Page < 26 ? FString::Printf(TEXT("%c"), 'A' + Page)
		: FString::Printf(TEXT("%c%c"), 'A' + Page / 26, 'A' + Page % 26);
	return Font.GetName() + TEXT("_Page") + Suffix;
}

void AddUnicodeRange(TArray<BYTE>& Selection, const FString& Range)
{
	INT Ends[2] = {0, 0};
	INT End = 0;
	UBOOL bHasDigits = FALSE;
	for (const TCHAR* Cursor = *Range;; ++Cursor)
	{
		const TCHAR C = *Cursor;
		if (C == TEXT(',') || !C)
		{
			if (bHasDigits)
			{
				const INT Last = End ? Ends[1] : Ends[0];
				for (INT I = Ends[0]; I <= Last && I < Selection.Num(); ++I)
				{
					Selection(I) = 1;
				}
			}
			Ends[0] = Ends[1] = End = 0;
			bHasDigits = FALSE;
			if (!C)
			{
				break;
			}
		}
		else if (C == TEXT('-'))
		{
			End = 1;
		}
		else
		{
			const INT Digit = C >= TEXT('0') && C <= TEXT('9') ? C - TEXT('0')
				: C >= TEXT('a') && C <= TEXT('f') ? C - TEXT('a') + 10
				: C >= TEXT('A') && C <= TEXT('F') ? C - TEXT('A') + 10 : -1;
			if (Digit >= 0)
			{
				Ends[End] = Min(UnicodeCharacterCount, Ends[End] * 16 + Digit);
				bHasDigits = TRUE;
			}
		}
	}
}

INT SetUpCharacterMap(UFont& Font, const FFontImportOptionsData& Options, TMap<WORD,WORD>& InverseMap)
{
	const UBOOL bUseFiles = !Options.CharsFilePath.IsEmpty() && !Options.CharsFileWildcard.IsEmpty();
	const UBOOL bUseRange = !Options.UnicodeRange.IsEmpty();
	Font.IsRemapped = bUseFiles || bUseRange;
	if (Font.IsRemapped)
	{
		TArray<BYTE> Selection;
		Selection.AddZeroed(UnicodeCharacterCount);
		if (bUseFiles)
		{
			TArray<FString> Files;
			GFileManager->FindFiles(Files, *(Options.CharsFilePath * Options.CharsFileWildcard), TRUE, FALSE);
			for (INT I = 0; I < Files.Num(); ++I)
			{
				FString FileText;
				if (appLoadFileToString(FileText, *(Options.CharsFilePath * Files(I))))
				{
					for (INT J = 0; J < FileText.Len(); ++J)
					{
						Selection((WORD)FileText[J]) = 1;
					}
				}
			}
		}
		AddUnicodeRange(Selection, Options.UnicodeRange);

		INT Slot = 0;
		for (INT Code = 0; Code < Selection.Num(); ++Code)
		{
			if (Code < DefaultCharacterCount || Selection(Code))
			{
				Font.CharRemap.Set((WORD)Code, (WORD)Slot);
				InverseMap.Set((WORD)Slot, (WORD)Code);
				++Slot;
			}
		}
		return Slot;
	}

	for (const TCHAR* Cursor = *Options.Chars; *Cursor; ++Cursor)
	{
		const TCHAR Char = *Cursor;
		const TCHAR Other = appIsUpper(Char) ? appToLower(Char) : appToUpper(Char);
		if (appIsAlpha(Char) && !appStrchr(*Options.Chars, Other))
		{
			Font.IsRemapped = TRUE;
			break;
		}
	}
	if (Font.IsRemapped)
	{
		for (const TCHAR* Cursor = *Options.Chars; *Cursor; ++Cursor)
		{
			const TCHAR Char = *Cursor;
			const TCHAR Other = appIsUpper(Char) ? appToLower(Char) : appToUpper(Char);
			Font.CharRemap.Set((WORD)Char, (WORD)Char);
			InverseMap.Set((WORD)Char, (WORD)Char);
			if (appIsAlpha(Char) && !appStrchr(*Options.Chars, Other))
			{
				Font.CharRemap.Set((WORD)Other, (WORD)Char);
			}
		}
	}
	return DefaultCharacterCount;
}

void AddKerningPage(UFont& Font, HDC DC, FFeedbackContext* Warn)
{
	Font.KerningPairPageStarts.AddItem(Font.KerningPairs.Num());
	const DWORD Count = GetKerningPairsW(DC, 0, NULL);
	if (!Count)
	{
		return;
	}
	TArray<KERNINGPAIR> Pairs;
	Pairs.Add(Count);
	const DWORD ReadCount = GetKerningPairsW(DC, Count, Pairs.GetData());
	if (!ReadCount)
	{
		Warn->Logf(NAME_Error, TEXT("GetKerningPairs failed."));
		return;
	}
	const auto Key = [](const KERNINGPAIR& Pair) -> DWORD
	{
		return (DWORD(Pair.wFirst) << 16) | DWORD(Pair.wSecond);
	};
	std::sort(Pairs.GetData(), Pairs.GetData() + ReadCount, [&](const KERNINGPAIR& A, const KERNINGPAIR& B)
	{
		return Key(A) < Key(B);
	});
	for (DWORD I = 0; I < ReadCount; ++I)
	{
		const KERNINGPAIR& Pair = Pairs(I);
		if (Pair.iKernAmount)
		{
			const FFontKerningPair Entry = {INT(Key(Pair)), FLOAT(Pair.iKernAmount)};
			Font.KerningPairs.AddItem(Entry);
		}
	}
}

void AddTexturePage(UFont& Font, HDC DC, INT UsedHeight, const FFontImportOptionsData& Options, BYTE Group)
{
	const INT Width = Options.TexturePageWidth;
	const INT Height = appRoundUpToPowerOfTwo(Max(1, UsedHeight));
	UTexture2D* Texture = new(&Font, *FontPageName(Font, Font.Textures.Num())) UTexture2D;
	Texture->SetFlags(RF_Public);
	Texture->Init(Width, Height, PF_A8R8G8B8);
	Texture->LODGroup = Group;
	Texture->NeverStream = TRUE;
	FTexture2DMipMap& Mip = Texture->Mips(0);
	FColor* Pixels = static_cast<FColor*>(Mip.Data.Lock(LOCK_READ_WRITE));
	const FColor Foreground(Options.ForegroundColor);
	for (INT X = 0; X < Width; ++X)
	{
		for (INT Y = 0; Y < Height; ++Y)
		{
			const INT Alpha = Y < Options.TexturePageMaxHeight ? GetRValue(GetPixel(DC, X, Y)) : 0;
			const INT Shadow = Options.bEnableDropShadow && X > 0 && Y > 0 && Y <= Options.TexturePageMaxHeight
				? GetRValue(GetPixel(DC, X - 1, Y - 1)) : 0;
			FColor& Pixel = Pixels[X + Y * Width];
			if (Options.bEnableAntialiasing)
			{
				const BYTE ShadowAlpha = BYTE((1.f - Alpha * (1.f / 255.f)) * Shadow);
				const FLOAT Tint = 1.f - ShadowAlpha * (1.f / 255.f);
				Pixel = FColor(BYTE(Foreground.R * Tint), BYTE(Foreground.G * Tint),
					BYTE(Foreground.B * Tint), BYTE(Alpha + ShadowAlpha));
			}
			else
			{
				Pixel = !Alpha && Shadow ? FColor(0, 0, 0, 255) : Foreground;
				Pixel.A = Alpha || Shadow ? 255 : 0;
			}
		}
	}
	Mip.Data.Unlock();
	Texture->SetUncompressedSourceArt(Mip.Data.Lock(LOCK_READ_ONLY), Mip.Data.GetBulkDataSize());
	Mip.Data.Unlock();
	Texture->CompressSourceArt();
	Texture->MipGenSettings = TMGS_NoMipmaps;
	Texture->Compress();
	Font.Textures.AddItem(Texture);
}
}

void UTrueTypeFontFactory::StaticConstructor()
{
	new(GetClass()->HideCategories) FName(NAME_Object);
	new(GetClass(), TEXT("ImportOptions"), RF_Public) UObjectProperty(
		CPP_PROPERTY(ImportOptions), TEXT(""), CPF_Edit | CPF_EditInline | CPF_NoClear,
		UFontImportOptions::StaticClass());
	GetClass()->EmitObjectReference(STRUCT_OFFSET(UTrueTypeFontFactory, ImportOptions));
}

void UTrueTypeFontFactory::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UFont::StaticClass();
	Description = TEXT("Font Imported From TrueType");
	bCreateNew = TRUE;
	bEditAfterNew = TRUE;
	AutoPriority = -1;
}

void UTrueTypeFontFactory::SetupFontImportOptions()
{
	if (!ImportOptions)
	{
		ImportOptions = ConstructObject<UFontImportOptions>(UFontImportOptions::StaticClass(), this);
	}
}

UObject* UTrueTypeFontFactory::FactoryCreateNew(UClass* Class, UObject* InParent, FName Name,
	EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn)
{
	check(Class == UFont::StaticClass());
	SetupFontImportOptions();

	UFont* Font = new(InParent, Name, Flags) UFont;
	Font->ImportOptions = ImportOptions->Data;
	TArray<FLOAT> Heights;
	Heights.AddItem(ImportOptions->Data.Height);
	return ImportTrueTypeFont(Font, Warn, Heights) ? Font : NULL;
}

UBOOL UTrueTypeFontFactory::ImportTrueTypeFont(UFont* Font, FFeedbackContext* Warn, const TArray<FLOAT>& Heights)
{
	const FFontImportOptionsData& Options = ImportOptions->Data;
	const INT Width = Options.TexturePageWidth;
	const INT Height = Options.TexturePageMaxHeight;
	if (Width <= 0 || Height <= 0 || Options.XPadding < 0 || Options.YPadding < 0)
	{
		Warn->Logf(NAME_Error, TEXT("Invalid font texture page dimensions or padding"));
		return FALSE;
	}

	Font->Kerning = Options.Kerning;
	TMap<WORD,WORD> InverseMap;
	const INT CharactersPerResolution = SetUpCharacterMap(*Font, Options, InverseMap);
	Font->Characters.AddZeroed(CharactersPerResolution * Heights.Num());
	const INT Total = Font->Characters.Num();

	const DWORD CharSet = Options.CharacterSet == FontICS_Ansi ? ANSI_CHARSET
		: Options.CharacterSet == FontICS_Symbol ? SYMBOL_CHARSET : DEFAULT_CHARSET;
	for (INT Page = 0; Page < Heights.Num(); ++Page)
	{
		FFontPage DC;
		if (!DC.DC)
		{
			Warn->Logf(NAME_Error, TEXT("CreateDC failed: %s"), appGetSystemErrorMessage());
			return FALSE;
		}

		const INT PointHeight = -appRound(Heights(Page) * (GetDeviceCaps(DC.DC, LOGPIXELSY) / 72.f));
		DC.Font = CreateFontW(PointHeight, 0, 0, 0, Options.bEnableBold ? FW_BOLD : FW_NORMAL,
			Options.bEnableItalic, Options.bEnableUnderline, FALSE, CharSet, OUT_DEFAULT_PRECIS,
			CLIP_DEFAULT_PRECIS, Options.bEnableAntialiasing ? ANTIALIASED_QUALITY : NONANTIALIASED_QUALITY,
			VARIABLE_PITCH, *Options.FontName);
		if (!DC.Font)
		{
			Warn->Logf(NAME_Error, TEXT("CreateFont failed: %s"), appGetSystemErrorMessage());
			return FALSE;
		}
		DC.PreviousFont = SelectObject(DC.DC, DC.Font);
		if (Options.bImportKerningPairs)
		{
			AddKerningPage(*Font, DC.DC, Warn);
		}

		BITMAPINFO Info = {};
		Info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
		Info.bmiHeader.biWidth = Width;
		Info.bmiHeader.biHeight = Height;
		Info.bmiHeader.biPlanes = 1;
		Info.bmiHeader.biBitCount = 32;
		Info.bmiHeader.biCompression = BI_RGB;
		if (Options.bEnableAntialiasing)
		{
			void* RawPixels = NULL;
			DC.Bitmap = CreateDIBSection(NULL, &Info, DIB_RGB_COLORS, &RawPixels, NULL, 0);
			DC.Pixels = static_cast<DWORD*>(RawPixels);
		}
		else
		{
			DC.Bitmap = CreateBitmap(Width, Height, 1, 1, NULL);
		}
		if (!DC.Bitmap)
		{
			Warn->Logf(NAME_Error, TEXT("CreateBitmap failed: %s"), appGetSystemErrorMessage());
			return FALSE;
		}

		TEXTMETRICW Metrics = {};
		GetTextMetricsW(DC.DC, &Metrics);
		DC.PreviousBitmap = SelectObject(DC.DC, DC.Bitmap);
		SetTextColor(DC.DC, RGB(255, 255, 255));
		SetBkColor(DC.DC, RGB(0, 0, 0));
		DC.Clear(Width, Height);

		INT X = Options.XPadding;
		INT Y = Options.YPadding;
		INT RowHeight = 0;
		TArray<BYTE> Glyph;
		const MAT2 Identity = {0, 1, 0, 0, 0, 0, 0, 1};
		for (INT I = 0; I < CharactersPerResolution; ++I)
		{
			const INT Index = Page * CharactersPerResolution + I;
			Warn->UpdateProgress(Index, Total);
			TCHAR Char = (TCHAR)I;
			if (Font->IsRemapped)
			{
				const WORD* Mapped = InverseMap.Find((WORD)I);
				if (!Mapped)
				{
					continue;
				}
				Char = (TCHAR)*Mapped;
			}
			if ((Char < DefaultCharacterCount && !Options.Chars.IsEmpty() && (!Char || !appStrchr(*Options.Chars, Char)))
				|| (Options.bCreatePrintableOnly && !iswprint(Char)))
			{
				continue;
			}

			SIZE Extent = {};
			GetTextExtentPoint32W(DC.DC, &Char, 1, &Extent);
			GLYPHMETRICS Outline = {};
			const DWORD Bytes = !Options.bEnableLegacyMode && Options.bEnableAntialiasing
				? GetGlyphOutlineW(DC.DC, Char, GGO_GRAY8_BITMAP, &Outline, 0, NULL, &Identity) : 0;
			const UBOOL bUseOutline = Bytes && Bytes != GDI_ERROR;
			const INT GlyphWidth = (bUseOutline ? INT(Outline.gmBlackBoxX) + 1 : INT(Extent.cx)) + Options.bEnableDropShadow;
			const INT GlyphHeight = (bUseOutline ? INT(Outline.gmBlackBoxY) : INT(Extent.cy)) + Options.bEnableDropShadow;
			if (GlyphWidth + Options.XPadding > Width || GlyphHeight + Options.YPadding > Height)
			{
				Warn->Logf(NAME_Error, TEXT("Font glyph does not fit in the texture page"));
				return FALSE;
			}

			if (X + GlyphWidth + 2 > Width && X != Options.XPadding)
			{
				X = Options.XPadding;
				Y += RowHeight + Options.YPadding;
				RowHeight = 0;
			}
			if (Y + Max(RowHeight, GlyphHeight) > Height)
			{
				AddTexturePage(*Font, DC.DC, Min(Y + RowHeight, Height), Options, LODGroup);
				DC.Clear(Width, Height);
				X = Options.XPadding;
				Y = Options.YPadding;
				RowHeight = 0;
			}
			RowHeight = Max(RowHeight, GlyphHeight);

			if (Font->Textures.Num() >= MaxFontTexturePages)
			{
				Warn->Logf(NAME_Error, TEXT("Font exceeds the texture page index range"));
				return FALSE;
			}
			FFontCharacter& Character = Font->Characters(Index);
			Character.StartU = Clamp(X - Options.ExtendBoxLeft, 0, Width - 1);
			Character.StartV = Clamp(Y + (bUseOutline ? 0 : 1) - Options.ExtendBoxTop, 0, Height - 1);
			Character.USize = Clamp(GlyphWidth + Options.ExtendBoxLeft + Options.ExtendBoxRight, 0, Width - Character.StartU);
			Character.VSize = Clamp(GlyphHeight + Options.ExtendBoxTop + Options.ExtendBoxBottom, 0, Height - Character.StartV);
			Character.TextureIndex = BYTE(Font->Textures.Num());
			Character.VerticalOffset = bUseOutline ? Metrics.tmAscent - Outline.gmptGlyphOrigin.y : 0;

			if (bUseOutline)
			{
				if (DWORD(Glyph.Num()) < Bytes)
				{
					Glyph.Add(Bytes - Glyph.Num());
				}
				if (GetGlyphOutlineW(DC.DC, Char, GGO_GRAY8_BITMAP, &Outline, Bytes, Glyph.GetData(), &Identity) == GDI_ERROR)
				{
					return FALSE;
				}
				const UINT Pitch = Align(Outline.gmBlackBoxX, 4u);
				SelectObject(DC.DC, DC.PreviousBitmap);
				for (UINT Row = 0; Row < Outline.gmBlackBoxY; ++Row)
				{
					DWORD* Dest = DC.Pixels + (Height - 1 - Y - Row) * Width + X;
					for (UINT Col = 0; Col < Outline.gmBlackBoxX; ++Col)
					{
						Dest[Col] = DWORD(Glyph(Row * Pitch + Col) * 255 / 64) * 0x010101;
					}
				}
				SelectObject(DC.DC, DC.Bitmap);
			}
			else
			{
				TextOutW(DC.DC, X, Y, &Char, 1);
			}
			X += GlyphWidth + Options.XPadding;
		}
		AddTexturePage(*Font, DC.DC, Y + RowHeight, Options, LODGroup);
	}
	if (Options.bImportKerningPairs)
	{
		Font->KerningPairPageStarts.AddItem(Font->KerningPairs.Num());
	}
	Font->CacheCharacterCountAndMaxCharHeight();
	Font->CacheHasKerningPairs();
	Warn->UpdateProgress(Total, Total);
	return TRUE;
}

void UTrueTypeMultiFontFactory::StaticConstructor()
{
	new(GetClass()->HideCategories) FName(NAME_Object);
	UArrayProperty* Tests = new(GetClass(), TEXT("ResTests"), RF_Public)
		UArrayProperty(CPP_PROPERTY(ResTests), TEXT(""), CPF_Edit);
	Tests->Inner = new(Tests, TEXT("FloatProperty0"), RF_Public)
		UFloatProperty(EC_CppProperty, 0, TEXT(""), CPF_Edit);
	UArrayProperty* Heights = new(GetClass(), TEXT("ResHeights"), RF_Public)
		UArrayProperty(CPP_PROPERTY(ResHeights), TEXT(""), CPF_Edit);
	Heights->Inner = new(Heights, TEXT("FloatProperty0"), RF_Public)
		UFloatProperty(EC_CppProperty, 0, TEXT(""), CPF_Edit);
	UArrayProperty* Fonts = new(GetClass(), TEXT("ResFonts"), RF_Public)
		UArrayProperty(CPP_PROPERTY(ResFonts), TEXT(""), CPF_Edit);
	Fonts->Inner = new(Fonts, TEXT("ObjectProperty0"), RF_Public)
		UObjectProperty(EC_CppProperty, 0, TEXT(""), CPF_Edit, UFont::StaticClass());
}

void UTrueTypeMultiFontFactory::InitializeIntrinsicPropertyValues()
{
	Super::InitializeIntrinsicPropertyValues();
	SupportedClass = UMultiFont::StaticClass();
	Description = TEXT("MultiFont Imported From TrueType");
}

UObject* UTrueTypeMultiFontFactory::FactoryCreateNew(UClass* Class, UObject* InParent, FName Name,
	EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn)
{
	check(Class == UMultiFont::StaticClass());
	if (!ResTests.Num())
	{
		Warn->Logf(NAME_Error, TEXT("Could not create fonts: At least 1 resolution test is required"));
		return NULL;
	}
	if (ResFonts.Num() ? ResFonts.Num() != ResTests.Num() : ResHeights.Num() != ResTests.Num())
	{
		Warn->Logf(NAME_Error, ResFonts.Num()
			? TEXT("Could not combine fonts: Resolution Tests must equal Heights & Fonts")
			: TEXT("Could not create fonts: Resolution Tests must equal Heights/Fonts"));
		return NULL;
	}

	UMultiFont* Font = new(InParent, Name, Flags) UMultiFont;
	Font->ResolutionTestTable = ResTests;
	if (!ResFonts.Num())
	{
		SetupFontImportOptions();
		return ImportTrueTypeFont(Font, Warn, ResHeights) ? Font : NULL;
	}

	if (!ResFonts(0))
	{
		Warn->Logf(NAME_Error, TEXT("Could not combine fonts: Missing first font"));
		return NULL;
	}
	Font->Kerning = ResFonts(0)->Kerning;
	Font->IsRemapped = ResFonts(0)->IsRemapped;
	Font->CharRemap = ResFonts(0)->CharRemap;
	for (INT I = 0; I < ResFonts.Num(); ++I)
	{
		UFont* Source = ResFonts(I);
		if (!Source || Source->IsA(UMultiFont::StaticClass()))
		{
			Warn->Logf(NAME_Error, TEXT("Could not process %s because it's already a multifont.. Skipping!"),
				Source ? *Source->GetFullName() : TEXT("None"));
			continue;
		}

		const INT FirstTexture = Font->Textures.Num();
		if (FirstTexture + Source->Textures.Num() > MaxFontTexturePages)
		{
			Warn->Logf(NAME_Error, TEXT("MultiFont exceeds the texture page index range"));
			return NULL;
		}
		for (INT J = 0; J < Source->Textures.Num(); ++J)
		{
			UTexture2D* Original = Source->Textures(J);
			const FString PageName = FontPageName(*Font, FirstTexture + J);
			Font->Textures.AddItem(Cast<UTexture2D>(StaticDuplicateObject(Original, Original, Font, *PageName)));
		}
		for (INT J = 0; J < Source->Characters.Num(); ++J)
		{
			FFontCharacter Character = Source->Characters(J);
			Character.TextureIndex = BYTE(Character.TextureIndex + FirstTexture);
			Font->Characters.AddItem(Character);
		}
	}
	Font->CacheCharacterCountAndMaxCharHeight();
	return Font;
}

namespace UE3::RetailEditor
{
	UClass* StaticClassTrueTypeFontFactory() { return UTrueTypeFontFactory::StaticClass(); }
	UClass* StaticClassTrueTypeMultiFontFactory() { return UTrueTypeMultiFontFactory::StaticClass(); }
}
