#include "EnginePrivate.h"
#include "UIEditBox.h"

#if UE3_RETAIL_TD
#include "UIScene.h"
#include "UIState.h"
#include "UIString.h"
#include "EngineMaterialClasses.h"
#include "UnCanvas.h"
#include "UnCoreNative.h"

IMPLEMENT_CLASS(UUIComp_DrawStringEditbox)

static_assert(sizeof(FUIScreenValue_AutoSizeRegion) == 0xc);
static_assert(sizeof(FAutoSizeData) == 0x1c);
static_assert(sizeof(FUIRenderingSubregion) == 0x18);
static_assert(sizeof(FUITextStyleOverride) == 0x48);
static_assert(sizeof(FUIStringCaretParameters) == 0x1c);
static_assert(sizeof(UUIComp_DrawString) == 0x16c);
static_assert(offsetof(UUIComp_DrawString, ValueString) == 0x80);
static_assert(offsetof(UUIComp_DrawString, TextStyleCustomization) == 0xf4);
static_assert(offsetof(UUIComp_DrawString, StringStyle) == 0x13c);
static_assert(sizeof(UUIComp_DrawStringEditbox) == 0x1cc);
static_assert(offsetof(UUIComp_DrawStringEditbox, UserText) == 0x16c);
static_assert(offsetof(UUIComp_DrawStringEditbox, StringCaret) == 0x178);
static_assert(offsetof(UUIComp_DrawStringEditbox, SelectionRegion) == 0x194);
static_assert(offsetof(UUIComp_DrawStringEditbox, CaretNode) == 0x1bc);
static_assert(offsetof(UUIComp_DrawStringEditbox, FirstCharacterPosition) == 0x1c0);
static_assert(offsetof(UUIComp_DrawStringEditbox, CaretOffset) == 0x1c8);

void UUIComp_DrawStringEditbox::InitializeComponent(const TScriptInterface<IUIDataStoreSubscriber>& InSubscriber)
{
	Super::InitializeComponent(InSubscriber);
	if (CaretNode)
	{
		return;
	}

	FString Description;
	if (!BuildCaretDescription(Description))
	{
		ReleaseCaretNode();
		return;
	}

	if (UUIScene* Scene = GetOuterUUIEditBox()->GetScene())
	{
		UUIDataStore* Store = Scene->FindDataStore(FName(TEXT("Images")));
		FUIProviderFieldValue Value;
		if (Store && Store->GetDataStoreValue(Description, Value) && Value.CustomStringNode)
		{
			CaretNode = static_cast<FUIStringNode_Image*>(UUIString::CreateStringNode(Description, Value));
			CaretNode->NodeDataStore = Store;
		}
	}
}

UBOOL UUIComp_DrawStringEditbox::BuildCaretDescription(FString& Description)
{
	if (!StringCaret.bDisplayCaret || !GEngine || !GEngine->DefaultUICaretMaterial)
	{
		return FALSE;
	}

	const UUIInteraction* Controller = UUIRoot::GetDefaultUIController();
	UClass* ClientClass = Controller && Controller->SceneClientClass
		? Controller->SceneClientClass : UGameUISceneClient::StaticClass();
	const UGameUISceneClient* Defaults = ClientClass->GetDefaultObject<UGameUISceneClient>();
	if (StringCaret.CaretType >= ARRAY_COUNT(Defaults->DefaultUITexture))
	{
		return FALSE;
	}
	UTexture* Texture = Defaults->DefaultUITexture[StringCaret.CaretType];
	if (!Texture)
	{
		return FALSE;
	}

	UMaterialInstanceConstant* Material = Cast<UMaterialInstanceConstant>(StringCaret.CaretMaterial);
	if (!Material)
	{
		Material = ConstructObject<UMaterialInstanceConstant>(UMaterialInstanceConstant::StaticClass(),
			UObject::GetTransientPackage(), NAME_None, 0);
	}
	Material->SetParent(GEngine->DefaultUICaretMaterial);
	Material->SetTextureParameterValue(FName(TEXT("SourceTexture")), Texture);
	StringCaret.CaretMaterial = Material;
	Description = FString::Printf(TEXT("%s;XL=%f"), *Material->GetPathName(), StringCaret.CaretWidth);
	return TRUE;
}

void UUIComp_DrawStringEditbox::ReleaseCaretNode()
{
	delete CaretNode;
	CaretNode = NULL;
}

void UUIComp_DrawStringEditbox::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	if (CaretNode && Ar.IsObjectReferenceCollector())
	{
		CaretNode->AddReferencedObjects(Ar);
	}
}

void UUIComp_DrawStringEditbox::FinishDestroy()
{
	ReleaseCaretNode();
	Super::FinishDestroy();
}

void UUIComp_DrawStringEditbox::SetValue(const FString& Value)
{
	const FString PreviousValue = UserText;
	RefreshUserText(Value);
	if (appStricmp(*PreviousValue, *UserText) != 0)
	{
		UUIEditBox* Owner = GetOuterUUIEditBox();
		const INT PlayerIndex = Owner->GetBestPlayerIndex();
		if (!PreviousValue.Len() && !SelectionRegion.IsValid(0)
			&& Owner->HasActiveStateOfClass(UUIState_Focused::StaticClass(), PlayerIndex, NULL))
		{
			SetSelectionRange(0, UserText.Len());
			SetCaretPosition(UserText.Len(), TRUE);
		}
		else
		{
			SetCaretPosition(StringCaret.CaretPosition, FALSE);
		}
		RequestFormatting(FALSE, TRUE, FALSE, FALSE);
	}
}

FVector2D UUIComp_DrawStringEditbox::GetDisplayedTextSize(const FString& Text,
	const FRenderParameters& Parameters, UBOOL bStripTrailingSpace) const
{
	FTextSizingParameters Sizing(Parameters.DrawFont, Parameters.Scaling.X, Parameters.Scaling.Y,
		Parameters.ViewportHeight);
	Sizing.SpacingAdjust = Parameters.SpacingAdjust;
	UCanvas::CanvasStringSize(Sizing, *Text, NULL, bStripTrailingSpace);
	return FVector2D(Sizing.DrawXL, Sizing.DrawYL);
}

INT UUIComp_DrawStringEditbox::GetCaretPositionFromLocalX(FLOAT LocalX)
{
	FRenderParameters Parameters{};
	if (!GetFormattingRegion(UIFACE_Right, Parameters))
	{
		return INDEX_NONE;
	}

	FUICombinedStyleData Style;
	GetFinalStringStyle(Style);
	const FString Visible = GetDisplayText().Mid(FirstCharacterPosition);
	const FLOAT Span = Clamp(LocalX - Parameters.DrawX, 0.f, Max(0.f, Parameters.DrawXL));
	FTextSizingParameters Sizing(0.f, 0.f, Span, 0.f, Style.DrawFont, Parameters.ViewportHeight);
	const UUIEditBox* Owner = GetOuterUUIEditBox();
	const FLOAT Scale = Style.TextAutoScaling.AutoScaleMode == UIAUTOSCALE_ResolutionBased
		? Owner->GetResolutionScale(Style.DrawFont) : 1.f;
	Sizing.Scaling = Style.TextScale * Scale;
	Sizing.SpacingAdjust = Style.TextSpacingAdjust;
	FWrappedStringElement Clipped(TEXT(""), 0.f, 0.f);
	ClipUIString(Sizing, Visible, FALSE, FALSE, Clipped, TRUE);
	return FirstCharacterPosition + Clipped.Value.Len();
}

void UUIComp_DrawStringEditbox::UpdateVisibleCharacters(FRenderParameters& Parameters)
{
	if (!bRecalculateFirstCharacter)
	{
		return;
	}
	bRecalculateFirstCharacter = FALSE;

	const FString DisplayText = GetDisplayText();
	const INT Caret = Clamp(StringCaret.CaretPosition, 0, DisplayText.Len());
	const UUIEditBox* Owner = GetOuterUUIEditBox();
	FUICombinedStyleData Style;
	GetFinalStringStyle(Style);
	const FLOAT Scale = Style.TextAutoScaling.AutoScaleMode == UIAUTOSCALE_ResolutionBased
		? Owner->GetResolutionScale(Style.DrawFont) : 1.f;

	if (StringCaret.bDisplayCaret)
	{
		Parameters.DrawXL -= StringCaret.CaretWidth * Scale;
	}
	if (Caret <= FirstCharacterPosition)
	{
		FirstCharacterPosition = Max(0, Caret - 1);
		return;
	}

	FTextSizingParameters Sizing(0.f, 0.f, Parameters.DrawX + Parameters.DrawXL, 0.f, Style.DrawFont,
		Parameters.ViewportHeight);
	Sizing.Scaling = Style.TextScale * Scale;
	Sizing.SpacingAdjust = Style.TextSpacingAdjust;
	FWrappedStringElement Clipped(TEXT(""), 0.f, 0.f);
	ClipUIString(Sizing, DisplayText.Left(Caret), Style.TextClipAlignment == UIALIGN_Right, FALSE, Clipped);
	if (Clipped.Value.Len() < Caret - FirstCharacterPosition)
	{
		FirstCharacterPosition = Caret - Clipped.Value.Len();
	}
}

void UUIComp_DrawStringEditbox::RenderFormattedString(FCanvas* Canvas, FRenderParameters& Parameters)
{
	Super::RenderFormattedString(Canvas, Parameters);
	const UUIEditBox* Owner = GetOuterUUIEditBox();
	UBOOL bFocused = FALSE;
	for (INT PlayerIndex = 0; GEngine && PlayerIndex < GEngine->GamePlayers.Num(); ++PlayerIndex)
	{
		if (Owner->HasActiveStateOfClass(UUIState_Focused::StaticClass(), PlayerIndex, NULL))
		{
			bFocused = TRUE;
			break;
		}
	}
	if (!bFocused)
	{
		return;
	}

	INT Start;
	INT End;
	if (ValueString && GetSelectionRange(Start, End) && End > FirstCharacterPosition)
	{
		FRenderParameters Text = Parameters;
		FUICombinedStyleData Style;
		GetFinalStringStyle(Style);
		Text.DrawFont = Style.DrawFont;
		Text.Scaling = Style.TextScale;
		Text.SpacingAdjust = Style.TextSpacingAdjust;
		FVector2D UnscaledSize(0.f, 0.f);
		for (INT Index = 0; Index < ValueString->Nodes.Num(); ++Index)
		{
			const FVector2D& Extent = ValueString->Nodes(Index)->Extent;
			UnscaledSize.X += Extent.X;
			UnscaledSize.Y = Max(UnscaledSize.Y, Extent.Y);
		}
		FVector2D Scale(1.f, 1.f);
		ValueString->GetAutoScaleValue(FVector2D(Parameters.DrawXL, Parameters.DrawYL), UnscaledSize, Scale);
		Text.Scaling.X *= Scale.X;
		Text.Scaling.Y *= Scale.Y;

		const FString Display = GetDisplayText();
		Start = Max(Start, FirstCharacterPosition);
		if (Start > FirstCharacterPosition)
		{
			const FString Prefix = Display.Mid(FirstCharacterPosition, Start - FirstCharacterPosition);
			const UBOOL bStripSpacing = Start >= Display.Len() || appIsWhitespace(Display[Start]);
			const FLOAT PrefixWidth = GetDisplayedTextSize(Prefix, Text, bStripSpacing).X;
			Text.DrawX += PrefixWidth;
			Text.DrawXL -= PrefixWidth;
		}
		if (Text.DrawXL > 0.f)
		{
			FString Selected = Display.Mid(Start, End - Start);
			FVector2D Size = GetDisplayedTextSize(Selected, Text, End == Display.Len());
			if (Size.X > Text.DrawXL + 0.00001)
			{
				FTextSizingParameters Sizing(0.f, 0.f, Text.DrawXL, 0.f, Text.DrawFont, Text.ViewportHeight);
				Sizing.Scaling = Text.Scaling;
				Sizing.SpacingAdjust = Text.SpacingAdjust;
				FWrappedStringElement Clipped(TEXT(""), 0.f, 0.f);
				ClipUIString(Sizing, Selected, FALSE, FALSE, Clipped);
				Selected = Clipped.Value;
				Size = Clipped.LineExtent;
			}
			DrawTile(Canvas, Text.DrawX, Text.DrawY, Size.X, Size.Y, 0.f, 0.f, 0.f, 0.f,
				SelectionBackgroundColor, static_cast<const FTexture*>(NULL), TRUE);
			DrawUIString(Canvas, Text.DrawX, Text.DrawY, *Selected, Text.DrawFont, SelectionTextColor,
				Text.Scaling.X, Text.Scaling.Y, Text.SpacingAdjust.X, &Text.ViewportHeight, FALSE);
		}
	}

	if (CaretNode && StringCaret.bDisplayCaret && !Owner->bReadOnly)
	{
		FRenderParameters Caret = Parameters;
		Caret.DrawX += CaretOffset;
		Caret.DrawXL = StringCaret.CaretWidth;
		Caret.ImageExtent = CaretNode->Extent;
		CaretNode->Render(Canvas, Caret);
	}
}

UBOOL FUIStringSelectionRegion::IsValid(INT TextLength) const
{
	const INT Start = Min(SelectionStartCharIndex, SelectionEndCharIndex);
	const INT End = Max(SelectionStartCharIndex, SelectionEndCharIndex);
	return Start >= 0 && End > Start && (TextLength <= 0 || End <= TextLength);
}

UBOOL UUIComp_DrawStringEditbox::SetUserText(const FString& NewValue)
{
	if (appStricmp(*UserText, *NewValue) == 0)
	{
		return FALSE;
	}

	UserText = NewValue;
	RefreshUserText(UserText);

	SetCaretPosition(StringCaret.CaretPosition, FALSE);
	RequestFormatting(FALSE, TRUE, FALSE, FALSE);
	return TRUE;
}

INT UUIComp_DrawStringEditbox::GetUserTextLength() const
{
	return UserText.Len();
}

UBOOL UUIComp_DrawStringEditbox::SetCaretPosition(INT NewPosition, UBOOL bSelectText)
{
	const INT OldPosition = StringCaret.CaretPosition;
	StringCaret.CaretPosition = Clamp(NewPosition, 0, UserText.Len());
	if (!bSelectText)
	{
		ClearSelection();
	}
	if (StringCaret.CaretPosition == OldPosition)
	{
		return FALSE;
	}

	if (bSelectText)
	{
		if (!SelectionRegion.IsValid(0))
		{
			SetSelectionStart(OldPosition);
		}
		SetSelectionEnd(NewPosition);
	}
	RefreshUserText(UserText);
	RequestFormatting(FALSE, TRUE, FALSE, FALSE);
	return TRUE;
}

UBOOL UUIComp_DrawStringEditbox::SetSelectionRange(INT StartIndex, INT EndIndex)
{
	const UBOOL bSetStart = SetSelectionStart(StartIndex);
	const UBOOL bSetEnd = SetSelectionEnd(EndIndex);
	return bSetStart || bSetEnd;
}

UBOOL UUIComp_DrawStringEditbox::SetSelectionStart(INT StartIndex)
{
	if (StartIndex == INDEX_NONE)
	{
		return FALSE;
	}
	SelectionRegion.SelectionStartCharIndex = StartIndex;
	return TRUE;
}

UBOOL UUIComp_DrawStringEditbox::SetSelectionEnd(INT EndIndex)
{
	if (EndIndex == INDEX_NONE)
	{
		return FALSE;
	}
	SelectionRegion.SelectionEndCharIndex = EndIndex;
	return TRUE;
}

UBOOL UUIComp_DrawStringEditbox::ClearSelection()
{
	SelectionRegion.SelectionStartCharIndex = INDEX_NONE;
	SelectionRegion.SelectionEndCharIndex = INDEX_NONE;
	return TRUE;
}

UBOOL UUIComp_DrawStringEditbox::GetSelectionRange(INT& OutStartIndex, INT& OutEndIndex) const
{
	OutStartIndex = Min(SelectionRegion.SelectionStartCharIndex, SelectionRegion.SelectionEndCharIndex);
	OutEndIndex = Max(SelectionRegion.SelectionStartCharIndex, SelectionRegion.SelectionEndCharIndex);
	return SelectionRegion.IsValid(UserText.Len());
}

FString UUIComp_DrawStringEditbox::GetSelectedText() const
{
	const FString DisplayText = GetDisplayText();
	return SelectionRegion.IsValid(DisplayText.Len()) ?
		DisplayText.Mid(Min(SelectionRegion.SelectionStartCharIndex, SelectionRegion.SelectionEndCharIndex),
			Abs(SelectionRegion.SelectionEndCharIndex - SelectionRegion.SelectionStartCharIndex)) :
		FString();
}

FString UUIComp_DrawStringEditbox::GetValue(UBOOL bReturnUserText) const
{
	return bReturnUserText ? FString(UserText) : GetOuterUUIEditBox()->GetValue(FALSE);
}

FString UUIComp_DrawStringEditbox::GetDisplayText() const
{
	return GetOuterUUIEditBox()->bPasswordMode ? Super::GetValue(TRUE) : FString(UserText);
}

void UUIComp_DrawStringEditbox::RequestFormatting(
	UBOOL bDocking, UBOOL bPositions, UBOOL bNavigation, UBOOL bWidgetStyles)
{
	bRecalculateFirstCharacter = TRUE;
	Super::RequestFormatting(bDocking, bPositions, bNavigation, bWidgetStyles);
}

void UUIComp_DrawStringEditbox::RefreshUserText(const FString& Text)
{
	Super::SetValue(Text);
}

void UUIComp_DrawStringEditbox::execSetUserText(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(NewValue);
	P_FINISH;
	*(UBOOL*)Result = SetUserText(NewValue);
}

void UUIComp_DrawStringEditbox::execGetUserTextLength(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*(INT*)Result = GetUserTextLength();
}

void UUIComp_DrawStringEditbox::execSetSelectionRange(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(StartIndex);
	P_GET_INT(EndIndex);
	P_FINISH;
	*(UBOOL*)Result = SetSelectionRange(StartIndex, EndIndex);
}

void UUIComp_DrawStringEditbox::execSetSelectionStart(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(StartIndex);
	P_FINISH;
	*(UBOOL*)Result = SetSelectionStart(StartIndex);
}

void UUIComp_DrawStringEditbox::execSetSelectionEnd(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(EndIndex);
	P_FINISH;
	*(UBOOL*)Result = SetSelectionEnd(EndIndex);
}

void UUIComp_DrawStringEditbox::execClearSelection(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*(UBOOL*)Result = ClearSelection();
}

void UUIComp_DrawStringEditbox::execGetSelectionRange(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_REF(StartIndex);
	P_GET_INT_REF(EndIndex);
	P_FINISH;
	*(UBOOL*)Result = GetSelectionRange(StartIndex, EndIndex);
}

void UUIComp_DrawStringEditbox::execGetSelectedText(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*(FString*)Result = GetSelectedText();
}

namespace
{
const Native* FindEditBoxStringNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUIComp_DrawStringEditboxexecGetSelectedText"), static_cast<Native>(&UUIComp_DrawStringEditbox::execGetSelectedText) },
		{ TEXT("intUUIComp_DrawStringEditboxexecGetSelectionRange"), static_cast<Native>(&UUIComp_DrawStringEditbox::execGetSelectionRange) },
		{ TEXT("intUUIComp_DrawStringEditboxexecClearSelection"), static_cast<Native>(&UUIComp_DrawStringEditbox::execClearSelection) },
		{ TEXT("intUUIComp_DrawStringEditboxexecSetSelectionEnd"), static_cast<Native>(&UUIComp_DrawStringEditbox::execSetSelectionEnd) },
		{ TEXT("intUUIComp_DrawStringEditboxexecSetSelectionStart"), static_cast<Native>(&UUIComp_DrawStringEditbox::execSetSelectionStart) },
		{ TEXT("intUUIComp_DrawStringEditboxexecSetSelectionRange"), static_cast<Native>(&UUIComp_DrawStringEditbox::execSetSelectionRange) },
		{ TEXT("intUUIComp_DrawStringEditboxexecGetUserTextLength"), static_cast<Native>(&UUIComp_DrawStringEditbox::execGetUserTextLength) },
		{ TEXT("intUUIComp_DrawStringEditboxexecSetUserText"), static_cast<Native>(&UUIComp_DrawStringEditbox::execSetUserText) },
	};
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailUIComp_DrawStringEditboxRegistrant(INT& Lookup)
{
	UUIComp_DrawStringEditbox::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindEditBoxStringNative);
}
#endif
