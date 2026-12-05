/*
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

#if UE3_RETAIL_TD
#include "Engine.h"
#include "EngineSequenceClassesProfile.h"
#include "EngineMaterialClasses.h"
#else
#include "UnrealEd.h"
#endif
#include "UnLinkedObjDrawUtils.h"

#if WITH_EDITOR || UE3_RETAIL_TD
namespace
{
constexpr INT FrameHandleSize = 16;
constexpr FLOAT FillTileSize = 64.f;
}

void USequenceFrame::DrawFrameBox(FCanvas* Canvas, UBOOL bSelected)
{
	if (bFilled)
	{
		const FLOAT USize = bTileFill ? SizeX / FillTileSize : 1.f;
		const FLOAT VSize = bTileFill ? SizeY / FillTileSize : 1.f;
		if (FillMaterial)
		{
			DrawTile(Canvas, ObjPosX, ObjPosY, SizeX, SizeY, 0.f, 0.f, USize, VSize, FillMaterial->GetRenderProxy(FALSE));
		}
		else if (FillTexture)
		{
			DrawTile(Canvas, ObjPosX, ObjPosY, SizeX, SizeY, 0.f, 0.f, USize, VSize, FillColor, FillTexture->Resource);
		}
		else
		{
			DrawTile(Canvas, ObjPosX, ObjPosY, SizeX, SizeY, 0.f, 0.f, 1.f, 1.f, FillColor);
		}
	}

	const FColor FrameColor = bSelected ? FColor(255, 255, 0) : BorderColor;
	const INT Right = ObjPosX + SizeX;
	const INT Bottom = ObjPosY + SizeY;
	const INT Width = Min(Max(BorderWidth, 0), Min(SizeX, SizeY) / 2 - 3);
	for (INT Index = 0; Index < Width; ++Index)
	{
		DrawLine2D(Canvas, FVector2D(ObjPosX, ObjPosY + Index), FVector2D(Right, ObjPosY + Index), FrameColor);
		DrawLine2D(Canvas, FVector2D(Right - Index, ObjPosY), FVector2D(Right - Index, Bottom), FrameColor);
		DrawLine2D(Canvas, FVector2D(Right, Bottom - Index), FVector2D(ObjPosX, Bottom - Index), FrameColor);
		DrawLine2D(Canvas, FVector2D(ObjPosX + Index, Bottom), FVector2D(ObjPosX + Index, ObjPosY - 1), FrameColor);
	}

	const UBOOL bHitTesting = Canvas->IsHitTesting();
	if (bHitTesting)
	{
		Canvas->SetHitProxy(new HLinkedObjProxySpecial(this, 1));
	}
	const FVector2D UV(0.f, 0.f);
	DrawTriangle2D(Canvas, FVector2D(Right, Bottom), UV, FVector2D(Right, Bottom - FrameHandleSize), UV,
		FVector2D(Right - FrameHandleSize, Bottom), UV, FColor(0, 0, 0, bSelected ? 255 : 32));
	if (bHitTesting)
	{
		Canvas->SetHitProxy(NULL);
	}
}

void USequenceFrame::DrawSeqObj(FCanvas* Canvas, UBOOL bSelected, UBOOL, INT, INT, FLOAT)
{
	if (bDrawBox)
	{
		DrawFrameBox(Canvas, bSelected);
	}

	INT CharIndex = 0;
	while (CharIndex < ObjComment.Len() && ObjComment[CharIndex] == TCHAR(' '))
	{
		++CharIndex;
	}
	if (CharIndex == ObjComment.Len())
	{
		ObjComment = TEXT("Comment");
	}

#if UE3_RETAIL_NATIVE_LOOKUP
	UFont* Font = GEngine->SmallFont;
#else
	UFont* Font = FLinkedObjDrawUtils::GetFont();
#endif
	FTextSizingParameters TextSize(Font, 1.f, 1.f);
	UCanvas::CanvasStringSize(TextSize, *ObjComment);

	const FLOAT Zoom = FLinkedObjDrawUtils::GetUniformScaleFromMatrix(Canvas->GetTransform());
	const FLOAT TextHeight = TextSize.DrawYL;
	const FLOAT ScaledWidth = SizeX * Zoom;
	const INT X = appTrunc(ObjPosX * Zoom + 2.f);
	const INT Y = appTrunc(ObjPosY * Zoom - TextHeight - 2.f);

	if (FLinkedObjDrawUtils::AABBLiesWithinViewport(Canvas, ObjPosX, ObjPosY - TextHeight - 2.f, ScaledWidth, TextHeight))
	{
		Canvas->PushRelativeTransform(FScaleMatrix(1.f / Zoom));
		DrawString(Canvas, X, Y, *ObjComment, Font, FColor(64, 64, 192));
		if (Canvas->IsHitTesting())
		{
			Canvas->SetHitProxy(new HLinkedObjProxy(this));
			DrawTile(Canvas, X - 2, Y, ScaledWidth, TextHeight, 0.f, 0.f, 1.f, 1.f, FLinearColor(1.f, 0.f, 0.f));
			Canvas->SetHitProxy(NULL);
		}
		Canvas->PopTransform();
	}

	DrawWidth = SizeX;
	DrawHeight = SizeY;
}

#if UE3_RETAIL_NATIVE_LOOKUP
void USequenceFrameWrapped::DrawSeqObj(FCanvas* Canvas, UBOOL bSelected, UBOOL, INT, INT, FLOAT)
{
	if (bDrawBox)
	{
		DrawFrameBox(Canvas, bSelected);
	}

	TArray<FString> Words;
	ObjComment.ParseIntoArrayWS(&Words);
	if (!Words.Num())
	{
		Words.AddItem(FString(TEXT("Comment")));
	}

	const UBOOL bHitTesting = Canvas->IsHitTesting();
	if (bHitTesting)
	{
		Canvas->SetHitProxy(new HLinkedObjProxy(this));
	}

	constexpr INT TextInset = 10;
	constexpr INT LineHeight = 20;
	const FLOAT WrapWidth = SizeX - 2 * TextInset;
	UFont* Font = GEngine->SmallFont;
	FTextSizingParameters Measure(Font, 1.f, 1.f);
	INT WordIndex = 0;
	INT Y = ObjPosY + TextInset;
	while (WordIndex < Words.Num())
	{
		FString Line = Words(WordIndex++);
		UCanvas::CanvasStringSize(Measure, *Line);
		while (WordIndex < Words.Num() && Measure.DrawXL < WrapWidth)
		{
			const FString Candidate = Line + TEXT(" ") + Words(WordIndex);
			UCanvas::CanvasStringSize(Measure, *Candidate);
			if (Measure.DrawXL >= WrapWidth)
			{
				break;
			}
			Line = Candidate;
			++WordIndex;
		}
		DrawString(Canvas, ObjPosX + TextInset, Y, *Line, Font, FColor(255, 255, 255));
		Y += LineHeight;
	}

	if (bHitTesting)
	{
		Canvas->SetHitProxy(NULL);
	}
}
#else
void USequenceFrameWrapped::DrawSeqObj(FCanvas* Canvas, UBOOL bSelected, UBOOL bMouseOver, INT MouseOverConnType, INT MouseOverConnIndex, FLOAT MouseOverTime)
{
	// Draw box
	if(bDrawBox)
	{
		DrawFrameBox(Canvas, bSelected);
	}

	FString CommentText = ObjComment;

	// Ensure there is at least one word!
	if(CommentText.Len() == 0)
	{
		CommentText = TEXT("Comment");
	}

	const UBOOL bHitTesting = Canvas->IsHitTesting();
	if(bHitTesting)
	{
		Canvas->SetHitProxy( new HLinkedObjProxy(this) );
	}

	FLOAT W = SizeX - 10, H = SizeY - 10;

	FLinkedObjDrawUtils::DisplayComment( Canvas, TRUE, ObjPosX+10, ObjPosY+10, 1.0f, W, H, FLinkedObjDrawUtils::GetFont(), *CommentText, FColor(255,255,255) );

	if(bHitTesting)
	{
		Canvas->SetHitProxy( NULL );
	}
}
#endif
#endif
