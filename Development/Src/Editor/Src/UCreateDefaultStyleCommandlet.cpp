/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UISkin.h"
#include "UIStyle.h"
#include "UITexture.h"

namespace UE3::RetailEngine
{
UClass* StaticClassUIState_Enabled();
}

BEGIN_COMMANDLET(CreateDefaultStyle,Editor)
	UUISkin* DefaultSkin;

	UUIStyle_Text* CreateTextStyle(const TCHAR* StyleName, const FLinearColor& Color);
	UUIStyle_Image* CreateImageStyle(const TCHAR* StyleName, const FLinearColor& Color);
	UUIStyle_Combo* CreateComboStyle(UUIStyle_Text* Text, UUIStyle_Image* Image, const TCHAR* StyleName);
	void CreateConsoleStyles();
	void CreateAdditionalStyles();
	void CreateCursorResources();
END_COMMANDLET

namespace
{
UObject* GetEnabledState()
{
	return UE3::RetailEngine::StaticClassUIState_Enabled()->GetDefaultObject();
}

template<class T>
T* ConstructStyleData(UUISkin* Skin, const TCHAR* StyleName)
{
	UUIStyle* Style = ConstructObject<UUIStyle>(UUIStyle::StaticClass(), Skin, FName(StyleName),
		RF_Public|RF_Transactional|RF_PerObjectLocalized);
	Style->StyleDataClass = T::StaticClass();
	Style->StyleID = appCreateGuid();
	Style->StyleTag = FName(TEXT("<uninitialized>"));
	return CastChecked<T>(Style->AddNewStyleData(GetEnabledState()));
}

FStyleDataReference CreateStyleReference(UUIStyle_Data* Data)
{
	FStyleDataReference Reference{};
	Reference.SourceStyle = Data->GetOwnerStyle();
	Reference.SourceStyleID = Reference.SourceStyle->StyleID;
	Reference.SourceState = GetEnabledState();
	return Reference;
}

template<class T>
T* LoadEngineResource(const TCHAR* ObjectPath)
{
	return LoadObject<T>(NULL, ObjectPath, NULL, LOAD_None, NULL);
}
}

UUIStyle_Text* UCreateDefaultStyleCommandlet::CreateTextStyle(const TCHAR* StyleName, const FLinearColor& Color)
{
	UUIStyle_Text* Text = ConstructStyleData<UUIStyle_Text>(DefaultSkin, StyleName);
	Text->StyleFont = GEngine->TinyFont;
	Text->StyleColor = Color;
	return Text;
}

UUIStyle_Image* UCreateDefaultStyleCommandlet::CreateImageStyle(const TCHAR* StyleName, const FLinearColor& Color)
{
	UUIStyle_Image* Image = ConstructStyleData<UUIStyle_Image>(DefaultSkin, StyleName);
	Image->DefaultImage = LoadEngineResource<UTexture2D>(TEXT("EngineResources.DefaultTexture"));
	Image->StyleColor = Color;
	return Image;
}

UUIStyle_Combo* UCreateDefaultStyleCommandlet::CreateComboStyle(UUIStyle_Text* Text, UUIStyle_Image* Image, const TCHAR* StyleName)
{
	UUIStyle_Combo* Combo = ConstructStyleData<UUIStyle_Combo>(DefaultSkin, StyleName);
	Combo->StyleColor = FLinearColor::White;
	Combo->TextStyle = CreateStyleReference(Text);
	Combo->ImageStyle = CreateStyleReference(Image);
	return Combo;
}

void UCreateDefaultStyleCommandlet::CreateConsoleStyles()
{
	const FLinearColor ConsoleGreen(0.f, 1.f, 0.f, 1.f);
	UUIStyle_Text* ConsoleText = CreateTextStyle(TEXT("ConsoleTextStyle"), ConsoleGreen);
	UUIStyle_Image* ConsoleImage = CreateImageStyle(TEXT("ConsoleImageStyle"), ConsoleGreen);
	ConsoleImage->DefaultImage = LoadEngineResource<UTexture2D>(TEXT("EngineResources.White"));
	UUIStyle_Combo* Console = CreateComboStyle(ConsoleText, ConsoleImage, TEXT("ConsoleStyle"));

	UUIStyle_Text* BufferText = CreateTextStyle(TEXT("ConsoleBufferTextStyle"), FLinearColor::White);
	UUIStyle_Image* BufferImage = CreateImageStyle(TEXT("ConsoleBufferImageStyle"), FLinearColor::Black);
	BufferImage->DefaultImage = LoadEngineResource<UTexture2D>(TEXT("EngineResources.Black"));
	UUIStyle_Combo* Buffer = CreateComboStyle(BufferText, BufferImage, TEXT("ConsoleBufferStyle"));

	DefaultSkin->AddStyle(ConsoleText->GetOwnerStyle());
	DefaultSkin->AddStyle(ConsoleImage->GetOwnerStyle());
	DefaultSkin->AddStyle(Console->GetOwnerStyle());
	DefaultSkin->AddStyle(BufferText->GetOwnerStyle());
	DefaultSkin->AddStyle(BufferImage->GetOwnerStyle());
	DefaultSkin->AddStyle(Buffer->GetOwnerStyle());
}

void UCreateDefaultStyleCommandlet::CreateAdditionalStyles()
{
	CreateConsoleStyles();

	UUIStyle_Image* Cursor = CreateImageStyle(TEXT("CursorImageStyle"), FLinearColor::White);
	Cursor->DefaultImage = LoadEngineResource<UTexture>(TEXT("EngineResources.Cursors.Arrow"));
	DefaultSkin->AddStyle(Cursor->GetOwnerStyle());

	UUIStyle_Image* Caret = CreateImageStyle(TEXT("DefaultCaretStyle"), FLinearColor::White);
	Caret->DefaultImage = LoadEngineResource<UTexture>(TEXT("EngineResources.White"));
	DefaultSkin->AddStyle(Caret->GetOwnerStyle());
}

void UCreateDefaultStyleCommandlet::CreateCursorResources()
{
	UUITexture* Arrow = ConstructObject<UUITexture>(UUITexture::StaticClass(), DefaultSkin);
	UUITexture* SplitterVert = ConstructObject<UUITexture>(UUITexture::StaticClass(), DefaultSkin);
	UUITexture* SplitterHorz = ConstructObject<UUITexture>(UUITexture::StaticClass(), DefaultSkin);

	Arrow->ImageTexture = LoadEngineResource<UTexture>(TEXT("EngineResources.Cursors.Arrow"));
	SplitterVert->ImageTexture = LoadEngineResource<UTexture>(TEXT("EngineResources.Cursors.SplitterVert"));
	SplitterHorz->ImageTexture = LoadEngineResource<UTexture>(TEXT("EngineResources.Cursors.SplitterHorz"));

	const FName CursorStyle(TEXT("CursorImageStyle"));
	DefaultSkin->AddCursorResource(FName(TEXT("Arrow")), FUIMouseCursor{CursorStyle, Arrow});
	DefaultSkin->AddCursorResource(FName(TEXT("SplitterHorz")), FUIMouseCursor{CursorStyle, SplitterHorz});
	DefaultSkin->AddCursorResource(FName(TEXT("SplitterVert")), FUIMouseCursor{CursorStyle, SplitterVert});
}

INT UCreateDefaultStyleCommandlet::Main(const FString&)
{
	UPackage* Package = CreatePackage(NULL, TEXT("DefaultUISkin"));
	LoadClass<UUISkin>(NULL, TEXT("Engine.UISkin"), NULL, LOAD_None, NULL);
	LoadClass<UUIStyle>(NULL, TEXT("Engine.UIStyle"), NULL, LOAD_None, NULL);
	LoadClass<UUIStyle_Data>(NULL, TEXT("Engine.UIStyle_Combo"), NULL, LOAD_None, NULL);
	DefaultSkin = ConstructObject<UUISkin>(UUISkin::StaticClass(), Package, FName(TEXT("DefaultSkin")),
		RF_Public|RF_Standalone);
	DefaultSkin->Tag = FName(TEXT("DefaultSkin"));

	UUIStyle_Text* Text = CreateTextStyle(TEXT("DefaultTextStyle"), FLinearColor::White);
	UUIStyle_Image* Image = CreateImageStyle(TEXT("DefaultImageStyle"), FLinearColor::White);
	UUIStyle_Combo* Combo = CreateComboStyle(Text, Image, TEXT("DefaultComboStyle"));
	DefaultSkin->AddStyle(Text->GetOwnerStyle());
	DefaultSkin->AddStyle(Image->GetOwnerStyle());
	DefaultSkin->AddStyle(Combo->GetOwnerStyle());
	CreateAdditionalStyles();
	CreateCursorResources();

	const TCHAR* Filename = TEXT("../Engine/Content/DefaultUISkin.upk");
	return SavePackage(Package, DefaultSkin, 0, Filename, GWarn) ? 0 : 1;
}

IMPLEMENT_CLASS(UCreateDefaultStyleCommandlet)

static_assert(sizeof(UCreateDefaultStyleCommandlet) == 0x80);

namespace UE3::RetailEditor
{
UClass* StaticClassCreateDefaultStyleCommandlet()
{
	return UCreateDefaultStyleCommandlet::StaticClass();
}
}
