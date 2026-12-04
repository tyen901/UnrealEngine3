#include "EnginePrivate.h"
#include "UIEditBox.h"
#include "UIString.h"
#include "UnCanvas.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIEditboxString)
static_assert(sizeof(UUIEditboxString) == 0xdc);

UBOOL UUIEditboxString::SetValue(const FString& Value, UBOOL bIgnoreMarkup)
{
	if (!Super::SetValue(Value, bIgnoreMarkup))
	{
		return FALSE;
	}

	UUIEditBox* Owner = GetOuterUUIEditBox();
	if (Owner->StringRenderComponent)
	{
		Owner->StringRenderComponent->UserText = GetValue(TRUE);
	}
	if (Value.Len() && Owner->bPasswordMode)
	{
		for (INT Index = 0; Index < Nodes.Num(); ++Index)
		{
			FUIStringNode* Node = Nodes(Index);
			if (Node->IsText())
			{
				FString& Text = static_cast<FUIStringNode_Text*>(Node)->RenderedText;
				for (INT Position = 0; Position < Text.Len(); ++Position)
				{
					Text[Position] = TEXT('*');
				}
			}
		}
	}
	return TRUE;
}

void UUIEditboxString::FormatString(FRenderParameters& Parameters, UBOOL bIgnoreMarkup)
{
	UUIComp_DrawStringEditbox* Component = GetOuterUUIEditBox()->StringRenderComponent;
	if (!Component)
	{
		Super::FormatString(Parameters, bIgnoreMarkup);
		return;
	}

	ResetFormatting();
	Component->UpdateVisibleCharacters(Parameters);

	FRenderParameters Metrics = Parameters;
	Metrics.DrawFont = StringStyleData.DrawFont;
	Metrics.SpacingAdjust = StringStyleData.TextSpacingAdjust;
	const FLOAT LineHeight = GetDominantLineHeight(Metrics.ViewportHeight);
	if (Metrics.DrawYL == 0.f)
	{
		Metrics.DrawYL = LineHeight * Metrics.Scaling.Y;
	}
	FVector2D UnscaledSize(0.f, 0.f);
	for (INT Index = 0; Index < Nodes.Num(); ++Index)
	{
		FUIStringNode& Node = *Nodes(Index);
		Node.Scaling = Metrics.Scaling;
		Node.CalculateExtent(LineHeight, Metrics.ViewportHeight);
		UnscaledSize.X += Node.Extent.X;
		UnscaledSize.Y = Max(UnscaledSize.Y, Node.Extent.Y);
	}
	FVector2D AutoScale(1.f, 1.f);
	GetAutoScaleValue(FVector2D(Metrics.DrawXL, Metrics.DrawYL - Metrics.DrawY), UnscaledSize, AutoScale);
	Metrics.Scaling.X *= AutoScale.X;
	Metrics.Scaling.Y *= AutoScale.Y;

	const FString Display = Component->GetDisplayText();
	const INT First = Clamp(Component->FirstCharacterPosition, 0, Display.Len());
	const INT Caret = Clamp(Component->StringCaret.CaretPosition, First, Display.Len());
	const UBOOL bStripPrefixSpacing = First == Display.Len() || appIsWhitespace(Display[First]);
	const UBOOL bStripCaretSpacing = Caret == Display.Len() || appIsWhitespace(Display[Caret]);
	const FLOAT HiddenWidth = Component->GetDisplayedTextSize(Display.Left(First), Metrics, bStripPrefixSpacing).X;
	const FLOAT CaretX = Component->GetDisplayedTextSize(Display.Mid(First, Caret - First),
		Metrics, bStripCaretSpacing).X;

	FLOAT UnclippedWidth = 0.f;
	FLOAT VisibleWidth = 0.f;
	FLOAT VisibleHeight = 0.f;
	Component->CaretOffset = 0.f;
	UBOOL bFoundCaret = FALSE;
	for (INT Index = 0; Index < Nodes.Num(); ++Index)
	{
		FUIStringNode* Node = Nodes(Index);
		Node->Scaling.X *= AutoScale.X;
		Node->Scaling.Y *= AutoScale.Y;
		Node->Extent.X *= AutoScale.X;
		Node->Extent.Y *= AutoScale.Y;
		const FLOAT NodeEnd = UnclippedWidth + Node->Extent.X;
		const FLOAT Remaining = Max(0.f, Metrics.DrawXL - VisibleWidth);

		if (NodeEnd <= HiddenWidth || Remaining == 0.f)
		{
			Node->Extent.X = 0.f;
			UnclippedWidth = NodeEnd;
			continue;
		}

		const UBOOL bClipLeft = UnclippedWidth < HiddenWidth;
		if (Node->IsText() && !Node->IsFormattedNodeParent() && (bClipLeft || Node->Extent.X > Remaining))
		{
			FUIStringNode_Text* Source = static_cast<FUIStringNode_Text*>(Node);
			FUIStringNode_FormattedNodeParent* Parent = new FUIStringNode_FormattedNodeParent(*Source);
			Nodes(Index) = Parent;

			const FString RemainingText = bClipLeft ? Source->RenderedText.Mid(First) : Source->RenderedText;
			FTextSizingParameters Sizing(0.f, 0.f, Remaining, 0.f,
				Source->NodeStyleParameters.DrawFont, Metrics.ViewportHeight);
			Sizing.Scaling = Node->Scaling;
			Sizing.SpacingAdjust = Source->NodeStyleParameters.TextSpacingAdjust;
			FWrappedStringElement Clipped(TEXT(""), 0.f, 0.f);
			ClipUIString(Sizing, RemainingText, FALSE, FALSE, Clipped);
			if (Clipped.Value.Len())
			{
				FUIStringNode_Text* Fragment = new FUIStringNode_Text(*Source);
				Fragment->ParentNode = Parent;
				Fragment->RenderedText = Clipped.Value;
				Fragment->Extent = Clipped.LineExtent;
				Nodes.InsertItem(Fragment, ++Index);
				Node = Fragment;
			}
			else
			{
				Node = Parent;
			}
			delete Source;
		}
		else if (bClipLeft || Node->Extent.X > Remaining)
		{
			Node->Extent.X = 0.f;
		}

		if (!bFoundCaret && Node->Extent.X > 0.f && Node->IsText()
			&& CaretX > VisibleWidth && CaretX <= VisibleWidth + Node->Extent.X)
		{
			Component->CaretOffset = CaretX - VisibleWidth;
			bFoundCaret = TRUE;
		}
		VisibleWidth += Node->Extent.X;
		if (Node->Extent.X > 0.f)
		{
			VisibleHeight = Max(VisibleHeight, Node->Extent.Y);
		}
		UnclippedWidth = NodeEnd;
	}

	if (FUIStringNode_Image* CaretNode = Component->CaretNode)
	{
		CaretNode->Scaling = Metrics.Scaling;
		CaretNode->CalculateExtent(LineHeight, Metrics.ViewportHeight);
		VisibleHeight = Max(VisibleHeight, CaretNode->Extent.Y);
	}
	StringExtent = FVector2D(VisibleWidth, VisibleHeight);
	Parameters.DrawYL = VisibleHeight;
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIEditboxString()
{
	return UUIEditboxString::StaticClass();
}
}
#endif
