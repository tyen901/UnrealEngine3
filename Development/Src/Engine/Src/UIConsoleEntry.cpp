#include "EnginePrivate.h"
#include "ConsoleEntry.h"
#include "UIEditBox.h"
#include "UIImage.h"
#include "UILabel.h"
#include "UnCanvas.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UConsoleEntry)

static_assert(sizeof(UConsoleEntry) == 0x400);
static_assert(offsetof(UConsoleEntry, ConsolePromptLabel) == 0x3dc);
static_assert(offsetof(UConsoleEntry, InputBox) == 0x3e4);
static_assert(offsetof(UConsoleEntry, CursorPosition) == 0x3f0);
static_assert(offsetof(UUIEditBox, StringRenderComponent) == 0x410);
static_assert(offsetof(UUIEditBox, BackgroundImageComponent) == 0x414);
static_assert(offsetof(UUIComp_DrawStringEditbox, StringCaret) == 0x178);
static_assert(offsetof(UUIString, Nodes) == 0x3c);
static_assert(offsetof(FUIStringNode, Extent) == 0x18);

void UConsoleEntry::Initialize(UUIScene* InOwnerScene, UUIObject* InOwner)
{
	const FName ConsoleStyle(TEXT("ConsoleStyle"));
	const FName BufferImageStyle(TEXT("ConsoleBufferImageStyle"));
	const FName BorderImageStyle(TEXT("ConsoleImageStyle"));

	UUIComp_DrawStringEditbox* Input = InputBox->StringRenderComponent;
	Input->SetWrapMode(CLIP_None);
	Input->bIgnoreMarkup = TRUE;
	Input->StringCaret.bDisplayCaret = TRUE;
	Input->StringCaret.CaretWidth = 1.5f;
	Input->StringStyle.DefaultStyleTag = ConsoleStyle;
	Input->eventEnableAutoSizing(UIORIENT_Vertical, TRUE);
	Input->eventSetAutoSizePadding(UIORIENT_Vertical, 3.f, 1.f, UIEXTENTEVAL_Pixels, UIEXTENTEVAL_Pixels);

	InputBox->BackgroundImageComponent->SetStyleResolverTag(FName(TEXT("Background Image Style")));
	InputBox->BackgroundImageComponent->ImageStyle.DefaultStyleTag = BufferImageStyle;
	ConsolePromptBackground->ImageComponent->ImageStyle.DefaultStyleTag = BufferImageStyle;

	UUIComp_DrawString* Prompt = ConsolePromptLabel->StringRenderComponent;
	Prompt->bIgnoreMarkup = TRUE;
	Prompt->eventEnableAutoSizing(UIORIENT_Horizontal, TRUE);
	Prompt->StringStyle.DefaultStyleTag = ConsoleStyle;
	LowerConsoleBorder->ImageComponent->ImageStyle.DefaultStyleTag = BorderImageStyle;
	UpperConsoleBorder->ImageComponent->ImageStyle.DefaultStyleTag = BorderImageStyle;

	Super::Initialize(InOwnerScene, InOwner);
}

void UConsoleEntry::PostRender_Widget(FCanvas* Canvas)
{
	if (!InputBox || !bRenderCursor)
	{
		return;
	}

	const UUIString* String = InputBox->StringRenderComponent->ValueString;
	const TArrayNoInit<FUIStringNode*>& Nodes = String->Nodes;
	INT PositionInNode = CursorPosition;
	INT NodeIndex = 0;
	FLOAT PreviousExtent = 0.f;
	for (; NodeIndex < Nodes.Num() - 1; ++NodeIndex)
	{
		const TCHAR* Text = Nodes(NodeIndex)->GetText(TRUE);
		const INT Length = Text ? appStrlen(Text) : 0;
		if (PositionInNode < Length)
		{
			break;
		}
		PreviousExtent += Nodes(NodeIndex)->Extent.Y;
		PositionInNode -= Length;
	}

	const TCHAR* NodeText = Nodes.Num() ? Nodes(NodeIndex)->GetText(TRUE) : NULL;
	const FString Text(NodeText ? NodeText : TEXT(""));
	const FLOAT ViewportHeight = GetViewportHeight();
	const FUICombinedStyleData& Style = String->StringStyleData;
	FTextSizingParameters PrefixSize(Style.DrawFont, 1.f, 1.f, ViewportHeight);
	UCanvas::CanvasStringSize(PrefixSize, *Text.Left(PositionInNode));

	const FLOAT X = InputBox->RenderBounds[UIFACE_Left] + PrefixSize.DrawXL;
	// The retail caret uses the preceding node extents on its vertical offset.
	const FLOAT Y = InputBox->RenderBounds[UIFACE_Top] + PreviousExtent
		+ InputBox->GetDockPaddingPixels(UIFACE_Bottom);
	DrawUIString(Canvas, X, Y, TEXT("_"), Style.DrawFont, Style.TextColor,
		1.f, 1.f, 0.f, &ViewportHeight, FALSE);
}
#endif
