#include "EnginePrivate.h"
#include "UIString.h"
#include "EngineUIPrivateClasses.h"
#include "UnCoreNative.h"
#include "UIScene.h"
#include "UnUIMarkupResolver.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIString)
IMPLEMENT_CLASS(UUIListString)

namespace UE3::RetailEngine
{
UClass* StaticClassUIListString()
{
	return UUIListString::StaticClass();
}
}

static_assert(sizeof(FUIStringNode) == 0x2c);
static_assert(offsetof(FUIStringNode, NodeDataStore) == 0x04);
static_assert(sizeof(UUIString) == 0xdc);
static_assert(sizeof(UUIListString) == 0xdc);
static_assert(offsetof(UUIString, StringStyleData) == 0x48);
static_assert(offsetof(UUIString, StringExtent) == 0xd4);
static_assert(sizeof(FUIStringNode_Image) == 0x48);
static_assert(offsetof(UUIString, Nodes) == 0x3c);

static_assert(sizeof(FUIStringNode_Text) == 0xc4);
static_assert(offsetof(FUIStringNode_Text, RenderedText) == 0x2c);
static_assert(offsetof(FUIStringNode_Text, NodeStyleParameters) == 0x38);

FUIStringNode::FUIStringNode(const FString& InSourceText)
	: NodeDataStore(NULL), ParentNode(NULL), SourceText(InSourceText),
	  Extent(0.f, 0.f), Scaling(1.f, 1.f), bForceWrap(FALSE)
{
}

FUIStringNode::~FUIStringNode() = default;

void FUIStringNode::ApplyStyle(const FUICombinedStyleData&)
{
}

void FUIStringNode::CalculateExtent(FLOAT, FLOAT)
{
	Extent = FVector2D(0.f, 0.f);
}

void FUIStringNode::AddReferencedObjects(FArchive& Ar)
{
	Ar << NodeDataStore;
}

void FUIStringNode_Text::ApplyStyle(const FUICombinedStyleData& Style)
{
	NodeStyleParameters = Style;
}

void FUIStringNode_Text::CalculateExtent(FLOAT, FLOAT ViewportHeight)
{
	UFont* Font = NodeStyleParameters.DrawFont;
	if (Font)
	{
		FTextSizingParameters Parameters(Font, Scaling.X, Scaling.Y, ViewportHeight);
		Parameters.SpacingAdjust = NodeStyleParameters.TextSpacingAdjust;
		const TCHAR* Text = *RenderedText;
		if (bForceWrap && *Text == TCHAR('\n'))
		{
			++Text;
		}
		UCanvas::CanvasStringSize(Parameters, Text);
		Extent = FVector2D(Parameters.DrawXL, Parameters.DrawYL);
	}
}

void FUIStringNode_Text::AddReferencedObjects(FArchive& Ar)
{
	FUIStringNode::AddReferencedObjects(Ar);
	Ar << NodeStyleParameters.DrawFont << NodeStyleParameters.FallbackImage;
}

void FUIStringNode_Image::ApplyStyle(const FUICombinedStyleData& Style)
{
	if (Image)
	{
		Image->ImageStyleData = Style;
	}
}

void FUIStringNode_Image::CalculateExtent(FLOAT LineHeight, FLOAT)
{
	if (Image)
	{
		Image->GetSurfaceSize(Extent.X, Extent.Y);
		if (ForcedExtent.X != 0.f)
		{
			Extent.X = ForcedExtent.X;
		}
		Extent.Y = ForcedExtent.Y != 0.f ? ForcedExtent.Y : LineHeight;
		Extent.X *= Scaling.X;
		Extent.Y *= Scaling.Y;
	}
}

void FUIStringNode_Image::AddReferencedObjects(FArchive& Ar)
{
	FUIStringNode::AddReferencedObjects(Ar);
	Ar << Image;
}

void FUIStringNode_Image::Render(FCanvas* Canvas, const FRenderParameters& Parameters) const
{
	if (!Image)
	{
		return;
	}
	if (UUITexture::HasZeroImageCoordinates(AtlasCoords))
	{
		Image->Render_Texture(Canvas, Parameters);
	}
	else
	{
		FRenderParameters Draw = Parameters;
		Draw.DrawCoords = AtlasCoords;
		Image->Render_Texture(Canvas, Draw);
	}
}

void UUIString::ClearNodes()
{
	for (INT Index = 0; Index < Nodes.Num(); ++Index)
	{
		delete Nodes(Index);
	}
	Nodes.Empty();
}

void UUIString::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	if (Ar.IsObjectReferenceCollector())
	{
		for (INT Index = 0; Index < Nodes.Num(); ++Index)
		{
			Nodes(Index)->AddReferencedObjects(Ar);
		}
	}
}

void UUIString::FinishDestroy()
{
	ClearNodes();
	Super::FinishDestroy();
}

UUIDataStore* UUIString::FindDataStore(const FString& Tag) const
{
	UUIScreenObject* Owner = GetOuterUUIScreenObject();
	if (Owner->HasAnyFlags(RF_ClassDefaultObject))
	{
		return NULL;
	}
	if (UUIScene* Scene = Owner->GetScene())
	{
		TArray<INT> PlayerIndexes;
		Owner->GetSupportedPlayerIndexes(PlayerIndexes);
		return Scene->FindDataStore(FName(*Tag),
			PlayerIndexes.Num() == 1 ? Owner->GetPlayerOwner(PlayerIndexes(0)) : NULL);
	}
	return NULL;
}

FUIStringNode* UUIString::CreateStringNode(const FString& Source, const FUIProviderFieldValue& Value)
{
	if (Value.CustomStringNode)
	{
		return Value.CustomStringNode;
	}
	if (!Source.Len())
	{
		return NULL;
	}
	if (Value.PropertyType == DATATYPE_RangeProperty && Value.RangeValue.HasValue())
	{
		FUIStringNode_Text* Node = new FUIStringNode_Text(Source);
		Node->RenderedText = FString::Printf(TEXT("%f"), Value.RangeValue.GetCurrentValue());
		return Node;
	}
	if (Value.ImageValue)
	{
		FUIStringNode_Image* Node = new FUIStringNode_Image(Source);
		Node->ForcedExtent = FVector2D(0.f, 0.f);
		Node->AtlasCoords = FTextureCoordinates(0.f, 0.f, 0.f, 0.f);
		Node->Image = ConstructObject<UUITexture>(UUITexture::StaticClass(), UObject::GetTransientPackage(),
			NAME_None, RF_Transient);
		Node->Image->ImageTexture = Value.ImageValue;
		return Node;
	}

	FUIStringNode_Text* Node = new FUIStringNode_Text(Source);
	Node->RenderedText = Value.StringValue;
	return Node;
}

void FUIStringNodeModifier::PushFont(UFont* Font)
{
	if (Font && !FontStack.ContainsItem(Font))
	{
		FontStack.AddItem(Font);
		CurrentStyle.DrawFont = Font;
	}
}

void FUIStringNodeModifier::PopFont()
{
	if (!FontStack.Num())
	{
		return;
	}

	UFont* RemovedFont = FontStack.Pop();
	if (CurrentStyle.DrawFont == RemovedFont)
	{
		if (FontStack.Num())
		{
			CurrentStyle.DrawFont = FontStack.Last();
		}
		else
		{
			CurrentStyle = BaseStyle;
		}
	}
}

UBOOL UUIString::ParseString(const FString& InValue, UBOOL bIgnoreMarkup,
	TArray<FUIStringNode*>& OutNodes, FUIStringNodeModifier& Modifier)
{
	FUIStringParser Parser;
	Parser.ScanString(InValue, bIgnoreMarkup);
	const TIndirectArray<FTextChunk>& Chunks = *Parser.GetTextChunks();
	UBOOL bCreatedNode = FALSE;
	for (INT Index = 0; Index < Chunks.Num(); ++Index)
	{
		const FTextChunk& Chunk = Chunks(Index);
		FUIProviderFieldValue Value;
		UUIDataStore* Store = NULL;
		UBOOL bHideUnresolvedText = FALSE;
		if (Chunk.IsMarkup())
		{
			FString Tag, Field;
			if (!Chunk.GetDataStoreMarkup(Tag, Field) || !(Store = FindDataStore(Tag)))
			{
				continue;
			}
			if (!Store->GetDataStoreValue(Field, Value))
			{
				if (Store->ApplyStringStyle(Field, Modifier))
				{
					Value = FUIProviderFieldValue();
				}
				else
				{
					Value.StringValue = Chunk.ChunkValue;
					bHideUnresolvedText = TRUE;
				}
			}
		}
		else
		{
			Value.StringValue = Chunk.ChunkValue;
		}

		FUIStringNode* Node = CreateStringNode(Chunk.ChunkValue, Value);
		if (!Node)
		{
			continue;
		}
		Node->NodeDataStore = Store;
		if (Store && Node->IsText())
		{
			FUIStringNode_Text* TextNode = static_cast<FUIStringNode_Text*>(Node);
			if (bHideUnresolvedText)
			{
				TextNode->RenderedText.Empty();
			}
			if (FUIStringParser::StringContainsMarkup(TextNode->RenderedText, bIgnoreMarkup))
			{
				TArray<FUIStringNode*> Children;
				if (ParseString(TextNode->RenderedText, bIgnoreMarkup, Children, Modifier))
				{
					FUIStringNode* Parent = new FUIStringNode_NestedMarkupParent(Chunk.ChunkValue);
					Parent->NodeDataStore = Store;
					OutNodes.AddItem(Parent);
					for (INT ChildIndex = 0; ChildIndex < Children.Num(); ++ChildIndex)
					{
						if (!Children(ChildIndex)->ParentNode)
						{
							Children(ChildIndex)->ParentNode = Parent;
						}
						OutNodes.AddItem(Children(ChildIndex));
					}
					delete Node;
					bCreatedNode = TRUE;
					continue;
				}
			}
		}

		Node->ApplyStyle(Modifier.CurrentStyle);
		OutNodes.AddItem(Node);
		bCreatedNode = TRUE;
	}
	return bCreatedNode;
}

UUIState* UUIString::GetCurrentMenuState() const
{
	return GetOuterUUIScreenObject()->GetCurrentState(INDEX_NONE);
}

UBOOL UUIString::GetViewportSize(FVector2D& OutSize) const
{
	UUIScreenObject* Owner = GetOuterUUIScreenObject();
	return !Owner->HasAnyFlags(RF_ClassDefaultObject) && Owner->GetViewportSize(OutSize);
}

UBOOL UUIString::SetValue(const FString& Value, UBOOL bIgnoreMarkup)
{
	ClearNodes();
	if (!Value.Len())
	{
		return TRUE;
	}

	FUIStringNodeModifier Modifier(StringStyleData, GetCurrentMenuState());
	return ParseString(Value, bIgnoreMarkup, Nodes, Modifier);
}

void UUIString::SetValueFromProvider(const FString& Source, const FUIProviderFieldValue& Value)
{
	if (FUIStringNode* Node = CreateStringNode(Source, Value))
	{
		ClearNodes();
		Nodes.AddItem(Node);
		if (StringStyleData.bInitialized)
		{
			ApplyStyleToNodes();
		}
	}
}

void UUIString::ApplyStyleToNodes()
{
	FUIStringNodeModifier Modifier(StringStyleData, GetCurrentMenuState());
	for (INT Index = 0; Index < Nodes.Num(); ++Index)
	{
		FUIStringNode* Node = Nodes(Index);
		if (Node->NodeDataStore && Node->IsText() && !Node->GetText(TRUE))
		{
			FUIStringParser Parser;
			Parser.ScanString(Node->SourceText);
			const TIndirectArray<FTextChunk>& Chunks = *Parser.GetTextChunks();
			FString Tag, Field;
			if (Chunks.Num() == 1 && Chunks(0).GetDataStoreMarkup(Tag, Field))
			{
				Node->NodeDataStore->ApplyStringStyle(Field, Modifier);
			}
		}
		Node->ApplyStyle(Modifier.CurrentStyle);
	}
}

const TCHAR* FUIStringNode::GetText(UBOOL bProcessed) const
{
	return !bProcessed && SourceText.Len() ? *SourceText : NULL;
}

void FUIStringNode::Render(FCanvas*, const FRenderParameters&) const
{
}

const TCHAR* FUIStringNode_Text::GetText(UBOOL bProcessed) const
{
	const FString& Text = bProcessed ? RenderedText : SourceText;
	return Text.Len() ? *Text : NULL;
}

void FUIStringNode_Text::Render(FCanvas* Canvas, const FRenderParameters& Parameters) const
{
	UFont* Font = NodeStyleParameters.DrawFont;
	if (!Font)
	{
		return;
	}
	if (Parameters.DrawFont)
	{
		Font = Parameters.DrawFont;
	}

	FLOAT DrawY = Parameters.DrawY;
	switch (Parameters.TextAlignment[UIORIENT_Vertical])
	{
	case UIALIGN_Center:
		DrawY += (Parameters.DrawYL - Extent.Y) * 0.5f;
		break;
	case UIALIGN_Right:
		DrawY += Parameters.DrawYL - Extent.Y;
		break;
	}

	const FLinearColor& Color = Parameters.bForceRenderColor ? Parameters.ForcedColor : NodeStyleParameters.TextColor;
	DrawUIString(Canvas, Parameters.DrawX, DrawY, *RenderedText, Font, Color,
		Parameters.Scaling.X, Parameters.Scaling.Y, Parameters.SpacingAdjust.X,
		&Parameters.ViewportHeight, Parameters.bForcePixelAlignment);
}

void FUIStringNode_FormattedNodeParent::Render(FCanvas*, const FRenderParameters&) const
{
}

UBOOL UUIString::SetStringStyle(const FUICombinedStyleData& Style)
{
	if (!Style.bInitialized || &Style == &StringStyleData)
	{
		return FALSE;
	}
	StringStyleData = Style;
	ApplyStyleToNodes();
	return TRUE;
}

FString UUIString::GetValue(UBOOL bProcessed) const
{
	FString Value;
	for (INT Index = 0; Index < Nodes.Num(); ++Index)
	{
		const FUIStringNode* Node = Nodes(Index);
		const UBOOL bNestedMarkup = Node->IsNestedMarkupParent();
		if (bNestedMarkup && bProcessed)
		{
			continue;
		}
		if (const TCHAR* Text = Node->GetText(bProcessed))
		{
			Value += Text;
		}
		if (bNestedMarkup || Node->IsFormattedNodeParent())
		{
			while (Index + 1 < Nodes.Num())
			{
				const FUIStringNode* Parent = Nodes(Index + 1)->ParentNode;
				while (Parent && Parent != Node)
				{
					Parent = Parent->ParentNode;
				}
				if (Parent != Node)
				{
					break;
				}
				++Index;
			}
		}
	}
	return Value;
}

namespace
{
struct FUIStringRenderLine
{
	TArray<const FUIStringNode*> Nodes;
	FLOAT Width = 0.f;
	FLOAT Height = 0.f;
};
}

void UUIString::Render(FCanvas* Canvas, const FRenderParameters& Parameters) const
{
	if (!Nodes.Num())
	{
		return;
	}

	const UBOOL bWrapping = StringStyleData.TextClipMode == CLIP_Wrap;
	const UBOOL bFromBottom = bWrapping && StringStyleData.TextClipAlignment == UIALIGN_Right;
	const DOUBLE LineFitTolerance = 0.0001;
	TArray<FUIStringRenderLine> Lines;
	new (Lines) FUIStringRenderLine();
	FLOAT LayoutY = bFromBottom ? Parameters.DrawY + Parameters.DrawYL : Parameters.DrawY;

	const INT First = bFromBottom ? Nodes.Num() - 1 : 0;
	const INT End = bFromBottom ? INDEX_NONE : Nodes.Num();
	for (INT Index = First; Index != End; Index += bFromBottom ? -1 : 1)
	{
		const FUIStringNode* Node = Nodes(Index);
		if (bFromBottom)
		{
			LayoutY -= Node->Extent.Y;
			if (LayoutY <= Parameters.DrawY - LineFitTolerance)
			{
				break;
			}
			new (Lines) FUIStringRenderLine();
		}
		else if (bWrapping && Index > 0 && Node->bForceWrap)
		{
			LayoutY += Lines.Last().Height;
			if (LayoutY + Node->Extent.Y >= Parameters.DrawY + Parameters.DrawYL + LineFitTolerance)
			{
				break;
			}
			new (Lines) FUIStringRenderLine();
		}

		if (Node->Extent.X > 0.f && Node->Extent.Y > 0.f)
		{
			FUIStringRenderLine& Line = Lines.Last();
			Line.Nodes.AddItem(Node);
			Line.Width += Node->Extent.X;
			Line.Height = Max(Line.Height, Node->Extent.Y);
		}
	}

	FRenderParameters Draw = Parameters;
	if (bFromBottom)
	{
		Draw.DrawY += Draw.DrawYL;
	}

	for (INT LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
	{
		const FUIStringRenderLine& Line = Lines(LineIndex);
		if (!Line.Nodes.Num())
		{
			continue;
		}
		if (bFromBottom)
		{
			Draw.DrawY -= Line.Height;
		}
		switch (Parameters.TextAlignment[UIORIENT_Horizontal])
		{
		case UIALIGN_Left:
		case UIALIGN_Default:
			Draw.DrawX = Parameters.DrawX;
			break;
		case UIALIGN_Center:
			Draw.DrawX = Parameters.DrawX + (Parameters.DrawXL - Line.Width) * 0.5f;
			break;
		case UIALIGN_Right:
			Draw.DrawX = Parameters.DrawX + Parameters.DrawXL - Line.Width;
			break;
		}

		Draw.DrawYL = Line.Height ? Line.Height : Parameters.DrawYL / Lines.Num();
		for (INT NodeIndex = 0; NodeIndex < Line.Nodes.Num(); ++NodeIndex)
		{
			const FUIStringNode* Node = Line.Nodes(NodeIndex);
			Draw.DrawXL = Node->Extent.X;
			Draw.ImageExtent = Node->Extent;
			Draw.Scaling = Node->Scaling;
			if (const FUICombinedStyleData* TextStyle = Node->GetTextStyle())
			{
				Draw.SpacingAdjust = TextStyle->TextSpacingAdjust;
				Draw.TextAlignment[UIORIENT_Horizontal] = TextStyle->TextAlignment[UIORIENT_Horizontal];
				Draw.TextAlignment[UIORIENT_Vertical] = TextStyle->TextAlignment[UIORIENT_Vertical];
			}
			Node->Render(Canvas, Draw);
			Draw.DrawX += Node->Extent.X;
		}
		if (!bFromBottom)
		{
			Draw.DrawY += Line.Height;
		}
	}
}

void UUIString::GetResolvedDataStores(TArray<UUIDataStore*>& OutBoundDataStores) const
{
	for (INT Index = 0; Index < Nodes.Num(); ++Index)
	{
		if (UUIDataStore* DataStore = Nodes(Index)->NodeDataStore)
		{
			OutBoundDataStores.AddUniqueItem(DataStore);
		}
	}
}

namespace
{
FLOAT GetScaledDefaultCharHeight(UFont* Font, FLOAT ViewportHeight)
{
	FLOAT Width, Height;
	GetCanvasDefaultCharSize(Font, Width, Height, ViewportHeight);
	return Height * Font->GetScalingFactor(ViewportHeight);
}
}

FLOAT UUIString::GetDominantLineHeight(FLOAT ViewportHeight) const
{
	UFont* DefaultFont = StringStyleData.DrawFont;
	if (!StringStyleData.bInitialized || !DefaultFont)
	{
		return 0.f;
	}

	FLOAT Height = 0.f;
	for (INT Index = 0; Index < Nodes.Num(); ++Index)
	{
		const FUIStringNode& Node = *Nodes(Index);
		if (const FUICombinedStyleData* Style = Node.GetTextStyle())
		{
			UFont* Font = DefaultFont;
			if (!Node.GetText(TRUE) && FUIStringParser::StringContainsMarkup(Node.SourceText) && Style->DrawFont)
			{
				Font = Style->DrawFont;
			}
			Height = Max(Height, GetScaledDefaultCharHeight(Font, ViewportHeight));
		}
	}
	return Height != 0.f ? Height : GetScaledDefaultCharHeight(DefaultFont, ViewportHeight);
}

void UUIString::ResetFormatting()
{
	for (INT Index = 0; Index < Nodes.Num(); ++Index)
	{
		FUIStringNode* Node = Nodes(Index);
		Node->bForceWrap = FALSE;
		if (!Node->IsFormattedNodeParent())
		{
			continue;
		}

		INT End = Index + 1;
		while (Nodes.IsValidIndex(End))
		{
			FUIStringNode* Parent = Nodes(End)->ParentNode;
			while (Parent && Parent != Node)
			{
				Parent = Parent->ParentNode;
			}
			if (Parent != Node)
			{
				break;
			}
			++End;
		}
		const INT Descendants = End - Index - 1;
		if (Descendants)
		{
			for (INT ChildIndex = End - 1; ChildIndex > Index; --ChildIndex)
			{
				delete Nodes(ChildIndex);
			}
			Nodes.Remove(Index + 1, Descendants);
		}

		Nodes(Index) = new FUIStringNode_Text(*static_cast<FUIStringNode_Text*>(Node));
		delete Node;
	}
}

void UUIString::FormatString(FRenderParameters& Parameters, UBOOL)
{
	constexpr DOUBLE FitTolerance = 0.0001;
	const FLOAT Left = Parameters.DrawX;
	const FLOAT Top = Parameters.DrawY;
	const FLOAT Right = Left + Parameters.DrawXL;
	const FLOAT Bottom = Parameters.DrawYL;
	const FVector2D Bounds(Parameters.DrawXL, Bottom - Top);
	const FLOAT DominantLineHeight = GetDominantLineHeight(Parameters.ViewportHeight);
	Parameters.DrawYL = 0.f;
	StringExtent = FVector2D(0.f, 0.f);
	ResetFormatting();

	const BYTE ClipMode = StringStyleData.TextClipMode;
	const UBOOL bWrap = ClipMode == CLIP_Wrap;
	const UBOOL bClip = ClipMode == CLIP_Normal || ClipMode == CLIP_Ellipsis;
	FVector2D AutoScale(1.f, 1.f);
	FVector2D InitialExtent(0.f, 0.f);
	if (bWrap)
	{
		GetAutoScaleValue(Bounds, InitialExtent, AutoScale);
	}

	for (INT Index = 0; Index < Nodes.Num(); ++Index)
	{
		FUIStringNode& Node = *Nodes(Index);
		if (bClip)
		{
			Node.Scaling = FVector2D(1.f, 1.f);
		}
		else if (Node.IsText())
		{
			Node.Scaling = Parameters.Scaling;
		}
		if (bWrap)
		{
			Node.Scaling.X *= AutoScale.X;
			Node.Scaling.Y *= AutoScale.Y;
		}
		Node.CalculateExtent(DominantLineHeight, Parameters.ViewportHeight);
		InitialExtent.X += Node.Extent.X;
		InitialExtent.Y = Max(InitialExtent.Y, Node.Extent.Y);
	}
	if (!bWrap)
	{
		GetAutoScaleValue(Bounds, InitialExtent, AutoScale);
	}

	FLOAT CursorX = Left;
	FLOAT CursorY = Top;
	FLOAT LineHeight = 0.f;
	auto PlaceNode = [&](const FUIStringNode& Node)
	{
		CursorX += Node.Extent.X;
		LineHeight = Max(LineHeight, Node.Extent.Y);
		StringExtent.X = Max(StringExtent.X, CursorX - Left);
	};
	auto NextLine = [&]()
	{
		CursorY += LineHeight;
		CursorX = Left;
		LineHeight = 0.f;
	};
	UBOOL bClipped = FALSE;
	for (INT Index = 0; Index < Nodes.Num(); ++Index)
	{
		FUIStringNode* Node = Nodes(Index);
		if (bClipped)
		{
			Node->Extent = FVector2D(0.f, 0.f);
			continue;
		}
		if (!bWrap)
		{
			Node->Scaling.X *= AutoScale.X;
			Node->Scaling.Y *= AutoScale.Y;
			Node->Extent.X *= AutoScale.X;
			Node->Extent.Y *= AutoScale.Y;
		}

		const UBOOL bOverflow = CursorX + Node->Extent.X > Right + FitTolerance;
		if (!Node->IsText())
		{
			if (bWrap && bOverflow && CursorX != Left)
			{
				NextLine();
				Node->bForceWrap = TRUE;
			}
			else if (bClip && bOverflow)
			{
				Node->Extent = FVector2D(0.f, 0.f);
				bClipped = TRUE;
				continue;
			}
			PlaceNode(*Node);
			continue;
		}

		FUIStringNode_Text* TextNode = static_cast<FUIStringNode_Text*>(Node);
		const FUICombinedStyleData& Style = TextNode->NodeStyleParameters;
		const TCHAR LineBreak = TCHAR('\n');
		const UBOOL bManualLineBreak = TextNode->RenderedText.InStr(TEXT("\n")) != INDEX_NONE;
		if (!Style.DrawFont || ((!bWrap || !bManualLineBreak) && (!bOverflow || (!bWrap && !bClip))))
		{
			PlaceNode(*Node);
			continue;
		}

		FTextSizingParameters Glyphs(Style.DrawFont, Node->Scaling.X, Node->Scaling.Y, Parameters.ViewportHeight);
		Glyphs.SpacingAdjust = Style.TextSpacingAdjust;
		TArray<FWrappedStringElement> Lines;
		if (bWrap)
		{
			Glyphs.DrawX = Left;
			Glyphs.DrawY = CursorY;
			Glyphs.DrawXL = Right;
			Glyphs.DrawYL = Bottom - CursorY;
			UCanvas::WrapString(Glyphs, CursorX, *TextNode->RenderedText, Lines, &LineBreak);
		}
		else
		{
			Glyphs.DrawXL = Right - CursorX;
			FWrappedStringElement Line(TEXT(""), 0.f, 0.f);
			ClipUIString(Glyphs, TextNode->RenderedText, Style.TextClipAlignment == UIALIGN_Right,
				ClipMode == CLIP_Ellipsis, Line);
			Lines.AddItem(Line);
			bClipped = TRUE;
		}

		FUIStringNode_FormattedNodeParent* Parent = new FUIStringNode_FormattedNodeParent(*TextNode);
		Nodes(Index) = Parent;
		for (INT LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
		{
			const FWrappedStringElement& Line = Lines(LineIndex);
			FUIStringNode_Text* Fragment = new FUIStringNode_Text(Line.Value);
			Fragment->ParentNode = Parent;
			Fragment->NodeDataStore = TextNode->NodeDataStore;
			Fragment->NodeStyleParameters = Style;
			Fragment->RenderedText = Line.Value;
			Fragment->Extent = Line.LineExtent;
			Fragment->Scaling = TextNode->Scaling;
			Fragment->bForceWrap = LineIndex != 0;
			if (Fragment->bForceWrap)
			{
				NextLine();
			}
			PlaceNode(*Fragment);
			Nodes.InsertItem(Fragment, ++Index);
		}
		delete TextNode;
	}
	StringExtent.Y = CursorY + LineHeight - Top;
	Parameters.DrawYL = StringExtent.Y;
}

void UUIString::GetAutoScaleValue(const FVector2D& Bounds, const FVector2D& StringSize, FVector2D& OutScale) const
{
	const FTextAutoScaleValue& AutoScale = StringStyleData.TextAutoScaling;
	switch (AutoScale.AutoScaleMode)
	{
	case UIAUTOSCALE_Normal:
	case UIAUTOSCALE_Justified:
		OutScale.X = Max(Bounds.X / StringSize.X, AutoScale.MinScale);
		OutScale.Y = Max(Bounds.Y / StringSize.Y, AutoScale.MinScale);
		if (AutoScale.AutoScaleMode == UIAUTOSCALE_Justified)
		{
			const FLOAT UniformScale = Clamp(OutScale.X * StringSize.Y > Bounds.Y ? OutScale.Y : OutScale.X, 0.f, 1.f);
			OutScale = FVector2D(UniformScale, UniformScale);
		}
		break;
	case UIAUTOSCALE_ResolutionBased:
	{
		const FLOAT UniformScale = GetOuterUUIScreenObject()->GetResolutionScale(StringStyleData.DrawFont);
		OutScale = FVector2D(UniformScale, UniformScale);
		break;
	}
	default:
		break;
	}
}

UBOOL UUIString::ContainsMarkup() const
{
	for (INT Index = 0; Index < Nodes.Num(); ++Index)
	{
		const TCHAR* Start = FTextChunk::FindFirstMarkupCharacter(*Nodes(Index)->SourceText);
		if (Start && FTextChunk::FindCharacterPos(Start, MARKUP_END_CHAR))
		{
			return TRUE;
		}
	}
	return FALSE;
}

DECLARE_FUNCTION(UUIString::execSetValue)
{
	P_GET_STR(InputString);
	P_GET_UBOOL(bIgnoreMarkup);
	P_FINISH;
	*(UBOOL*)Result = SetValue(InputString, bIgnoreMarkup);
}

DECLARE_FUNCTION(UUIString::execGetValue)
{
	P_GET_UBOOL_OPTX(bReturnProcessedText, TRUE);
	P_FINISH;
	*(FString*)Result = GetValue(bReturnProcessedText);
}

DECLARE_FUNCTION(UUIString::execGetAutoScaleValue)
{
	P_GET_STRUCT(FVector2D, BoundingRegionSize);
	P_GET_STRUCT(FVector2D, StringSize);
	P_GET_STRUCT_REF(FVector2D, OutScale);
	P_FINISH;
	GetAutoScaleValue(BoundingRegionSize, StringSize, OutScale);
}

DECLARE_FUNCTION(UUIString::execContainsMarkup)
{
	P_FINISH;
	*(UBOOL*)Result = ContainsMarkup();
}

namespace
{
const Native* FindUIStringNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUIStringexecContainsMarkup"), static_cast<Native>(&UUIString::execContainsMarkup) },
		{ TEXT("intUUIStringexecGetAutoScaleValue"), static_cast<Native>(&UUIString::execGetAutoScaleValue) },
		{ TEXT("intUUIStringexecGetValue"), static_cast<Native>(&UUIString::execGetValue) },
		{ TEXT("intUUIStringexecSetValue"), static_cast<Native>(&UUIString::execSetValue) },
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

void InitializeRetailUIStringRegistrant(INT& Lookup)
{
	UUIString::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIStringNative);
}
#endif
