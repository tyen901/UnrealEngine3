#include "EnginePrivate.h"
#include "UIObject.h"
#include "UIScene.h"
#include "EngineUIPrivateClasses.h"

#if UE3_RETAIL_TD
#include "UIScrollFrame.h"
static_assert(offsetof(UUIObject, DockTargets) == 0x1c8);
static_assert(offsetof(UUIObject, RenderBounds) == 0x200);
static_assert(offsetof(UUIObject, Rotation) == 0x230);
static_assert(offsetof(FUIRotation, TransformMatrix) == 0x10);
static_assert(offsetof(FUIRotation, AnchorType) == 0x60);
static_assert(offsetof(FUIDockingSet, TargetFace) == 0x2c);

namespace
{
struct FPositionBasis
{
	FLOAT Origin;
	FLOAT Scale;
};

UBOOL IsHorizontal(EUIWidgetFace Face)
{
	return Face == UIFACE_Left || Face == UIFACE_Right;
}

UBOOL IsPercentage(EPositionEvalType Scale)
{
	return Scale >= EVALPOS_PercentageViewport && Scale <= EVALPOS_PercentageScene;
}

FLOAT GetAxis(const FVector2D& Vector, UBOOL bHorizontal)
{
	return bHorizontal ? Vector.X : Vector.Y;
}

FLOAT GetPositionPixels(UUIScreenObject& Widget, EUIWidgetFace Face, UBOOL bIgnorePadding);
FLOAT GetViewportPositionPixels(UUIScreenObject& Widget, EUIWidgetFace Face, UBOOL bIgnorePadding);

FLOAT GetPixelExtent(UUIScreenObject& Widget, UBOOL bHorizontal, UBOOL bIgnorePadding)
{
	const EUIWidgetFace Near = bHorizontal ? UIFACE_Left : UIFACE_Top;
	const EUIWidgetFace Far = bHorizontal ? UIFACE_Right : UIFACE_Bottom;
	return GetPositionPixels(Widget, Far, bIgnorePadding) - GetPositionPixels(Widget, Near, bIgnorePadding);
}

FVector2D GetCachedSceneSize(const UUIScene* Scene)
{
	return Scene && Scene->SceneClient ? Scene->CurrentViewportSize : FVector2D(1024.0f, 768.0f);
}

FPositionBasis GetPositionBasis(UUIScreenObject& Widget, EUIWidgetFace Face, EPositionEvalType Scale,
	UBOOL bSelfAsOwner, UBOOL bIgnorePadding)
{
	const UBOOL bHorizontal = IsHorizontal(Face);
	UUIScene* Scene = Widget.GetScene();
	if (Scale == EVALPOS_PercentageViewport)
	{
		return FPositionBasis{ 0.0f, GetAxis(GetCachedSceneSize(Scene), bHorizontal) };
	}
	UUIScreenObject* Space = NULL;
	const UBOOL bOwnerScale = Scale == EVALPOS_PixelOwner || Scale == EVALPOS_PercentageOwner;
	if (bOwnerScale)
	{
		Space = bSelfAsOwner ? &Widget : Widget.GetParent();
	}
	if ((bOwnerScale && !Space) || Scale == EVALPOS_PixelScene || Scale == EVALPOS_PercentageScene)
	{
		Space = Scene != &Widget ? Scene : NULL;
		if (Scene && !Space)
		{
			return FPositionBasis{ 0.0f, GetAxis(GetCachedSceneSize(Scene), bHorizontal) };
		}
	}
	FPositionBasis Basis{ 0.0f, 1.0f };
	if (Space)
	{
		const EUIWidgetFace Near = bHorizontal ? UIFACE_Left : UIFACE_Top;
		const EUIWidgetFace Far = bHorizontal ? UIFACE_Right : UIFACE_Bottom;
		const UBOOL bFarFace = Face == Far;
		Basis.Origin = (bFarFace ? Widget : *Space).GetPosition(Near,
			EVALPOS_PixelViewport, TRUE, bIgnorePadding);
		if (IsPercentage(Scale))
		{
			Basis.Scale = bFarFace
				? GetPixelExtent(*Space, bHorizontal, bIgnorePadding)
				: Space->GetPosition(Far, EVALPOS_PixelViewport, TRUE, bIgnorePadding) - Basis.Origin;
		}
	}
	return Basis;
}

UUIObject* GetDockTarget(const FUIDockingSet& Dock, EUIWidgetFace Face)
{
	return Dock.TargetWidget[Face] != Dock.OwnerWidget ? Dock.TargetWidget[Face] : NULL;
}

FLOAT GetDockPaddingScale(UUIObject& Widget, EUIWidgetFace Face, EUIDockPaddingEvalType Type)
{
	const UBOOL bHorizontal = IsHorizontal(Face);
	UUIScreenObject* Space = NULL;
	switch (Type)
	{
	case UIPADDINGEVAL_PercentTarget:
		Space = GetDockTarget(Widget.DockTargets, Face);
		if (!Space)
		{
			Space = Widget.GetScene();
		}
		break;
	case UIPADDINGEVAL_PercentOwner:
		Space = &Widget;
		break;
	case UIPADDINGEVAL_PercentScene:
		Space = Widget.GetScene();
		break;
	case UIPADDINGEVAL_PercentViewport:
		return GetAxis(GetCachedSceneSize(Widget.GetScene()), bHorizontal);
	default:
		break;
	}
	return Space ? GetPixelExtent(*Space, bHorizontal, TRUE) : 1.f;
}

FLOAT GetPositionPixels(UUIScreenObject& Widget, EUIWidgetFace Face, UBOOL bIgnorePadding)
{
	if (UUIObject* Object = Cast<UUIObject>(&Widget))
	{
		if (Widget.IsPositionCurrent(Face, Object))
		{
			return Object->RenderBounds[Face];
		}
		const FUIDockingSet& Dock = Object->DockTargets;
		if (Dock.TargetFace[Face] < UIFACE_MAX)
		{
			UUIScreenObject* Target = GetDockTarget(Dock, Face);
			if (!Target)
			{
				Target = Widget.GetScene();
			}
			if (Target)
			{
				const FLOAT TargetPosition = Target->GetPosition(static_cast<EUIWidgetFace>(Dock.TargetFace[Face]),
					EVALPOS_PixelViewport, FALSE, FALSE);
				return TargetPosition + (bIgnorePadding ? 0.0f : Object->GetDockPaddingPixels(Face));
			}
		}
	}
	const FPositionBasis Basis = GetPositionBasis(Widget, Face, Widget.Position.ScaleType[Face], FALSE, FALSE);
	return Widget.Position.Value[Face] * Basis.Scale + Basis.Origin;
}

FLOAT GetViewportPositionPixels(UUIScreenObject& Widget, EUIWidgetFace Face, UBOOL bIgnorePadding)
{
	return Widget.GetPosition(Face, EVALPOS_PixelViewport, FALSE, bIgnorePadding);
}

FLOAT GetLocalPosition(UUIScreenObject& Widget, EUIWidgetFace Face)
{
	return Widget.GetPosition(Face, EVALPOS_PixelOwner, FALSE, FALSE);
}

FLOAT GetAuthoredAnchorPosition(UUIObject& Widget, EUIWidgetFace Axis)
{
	const EPositionEvalType Scale = static_cast<EPositionEvalType>(Widget.Rotation.AnchorPosition.ScaleType[Axis]);
	const FPositionBasis Input = GetPositionBasis(Widget, Axis, Scale, TRUE, FALSE);
	const FPositionBasis Output = GetPositionBasis(Widget, Axis, EVALPOS_PixelOwner, TRUE, FALSE);
	return Widget.Rotation.AnchorPosition.Value[Axis] * Input.Scale + Input.Origin - Output.Origin;
}
}

static_assert(sizeof(FUIScreenValue_Extent) == 8);
static_assert(offsetof(FUIScreenValue_Extent, ScaleType) == 4);
static_assert(offsetof(FUIScreenValue_Extent, Orientation) == 5);

FMatrix UUIObject::GetRotationMatrix(UBOOL bIncludeParentRotations) const
{
	return bIncludeParentRotations && Owner
		? Owner->GetRotationMatrix(TRUE) * Rotation.TransformMatrix : Rotation.TransformMatrix;
}

FMatrix UUIRoot::GetPrimitiveTransform(UUIObject* Widget, UBOOL bIncludeAnchorPosition,
	UBOOL /*bIncludeRotation*/, UBOOL /*bIncludeScale*/)
{
	if (!Widget)
	{
		return FMatrix::Identity;
	}

	// Retail's transform always includes cached rotation and root scale; only the anchor flag branches.
	FMatrix Transform = FTranslationMatrix(Widget->RenderOffset)
		* FTranslationMatrix(FVector(0.f, 0.f, Widget->ZDepth)) * Widget->GetRotationMatrix(FALSE);
	if (bIncludeAnchorPosition)
	{
		Transform = Transform * FTranslationMatrix(Widget->GetAnchorPosition(TRUE, FALSE));
	}

	FMatrix RootPlacement = FMatrix::Identity;
	if (!Widget->Owner)
	{
		if (const UUIScene* Scene = Widget->GetScene())
		{
			if (const UUISceneClient* Client = Scene->SceneClient)
			{
				const FLOAT Scale = Client->GetViewportScale(Scene);
				FVector2D RenderOffset(0.f, 0.f);
				Client->GetViewportRenderOffset(Scene, RenderOffset);
				RootPlacement = FScaleMatrix(Scale)
					* FTranslationMatrix(FVector(RenderOffset.X, RenderOffset.Y, 0.f));
			}
		}
	}
	const FLOAT Left = GetLocalPosition(*Widget, UIFACE_Left);
	const FLOAT Top = GetLocalPosition(*Widget, UIFACE_Top);
	return Transform * (FTranslationMatrix(FVector(Left, Top, 0.f))
		* GetPrimitiveTransform(Widget->Owner, bIncludeAnchorPosition, TRUE, TRUE) * RootPlacement);
}

void FUIScreenValue_Bounds::SetValue(EUIWidgetFace Face, FLOAT NewValue, EPositionEvalType NewScale)
{
	Value[Face] = NewValue;
	if (NewScale != EVALPOS_None)
	{
		ScaleType[Face] = NewScale;
	}
}

FMatrix UUIObject::GetLocalRenderTransform()
{
	const FLOAT Left = GetPositionInViewport(UIFACE_Left);
	const FLOAT Top = GetPositionInViewport(UIFACE_Top);
	return FTranslationMatrix(RenderOffset) * FTranslationMatrix(FVector(-Left, -Top, ZDepth))
		* Rotation.TransformMatrix * FTranslationMatrix(FVector(Left, Top, 0.f));
}

FMatrix UUIObject::GetRenderTransform()
{
	FMatrix LocalTransform = GetLocalRenderTransform();
	if (UUIScrollFrame* ScrollFrame = Cast<UUIScrollFrame>(Owner))
	{
		LocalTransform = LocalTransform * FTranslationMatrix(ScrollFrame->GetChildScrollOffset(this));
	}
	return Owner ? LocalTransform * Owner->GetRenderTransform() : LocalTransform;
}

FMatrix UUIScreenObject::GetCanvasToScreen()
{
	const UUIScene* Scene = GetScene();
	const UUISceneClient* Client = Scene ? Scene->SceneClient : NULL;
	return Client ? Client->GetCanvasToScreen(Cast<UUIObject>(this)) : FMatrix::Identity;
}

FMatrix UUIScreenObject::GetInverseCanvasToScreen()
{
	const UUIScene* Scene = GetScene();
	const UUISceneClient* Client = Scene ? Scene->SceneClient : NULL;
	return Client ? Client->GetInverseCanvasToScreen(Cast<UUIObject>(this)) : FMatrix::Identity;
}

FVector4 UUIScreenObject::CanvasToScreen(const FVector& CanvasPosition)
{
	return GetCanvasToScreen().TransformFVector4(
		FVector4(CanvasPosition.X, CanvasPosition.Y, CanvasPosition.Z, 1.f));
}

FVector UUIScreenObject::Project(const FVector& CanvasPosition)
{
	const FVector2D Pixel = ScreenToPixel(CanvasToScreen(CanvasPosition));
	return FVector(Pixel.X, Pixel.Y, 0.f);
}

FVector2D UUIScreenObject::ScreenToPixel(const FVector4& ScreenPosition)
{
	const UUIScene* Scene = GetScene();
	const UUISceneClient* Client = Scene ? Scene->SceneClient : NULL;
	const FViewport* Viewport = Client ? Client->RenderViewport : NULL;
	if (!Viewport)
	{
		return FVector2D(0.f, 0.f);
	}

	FVector2D Offset(0.f, 0.f);
	Client->GetViewportRenderOffset(Scene, Offset);
	const FLOAT InvW = 1.f / ScreenPosition.W;
	const FLOAT InvScale = 1.f / Client->GetViewportScale(Scene);
	return FVector2D(
		((ScreenPosition.X * InvW + 1.f) * 0.5f * Viewport->GetSizeX() - Offset.X + GPixelCenterOffset) * InvScale,
		((0.5f - ScreenPosition.Y * InvW * 0.5f) * Viewport->GetSizeY() - Offset.Y + GPixelCenterOffset) * InvScale);
}

void UUIScreenObject::execProject(FFrame& Stack, RESULT_DECL)
{
	P_GET_VECTOR_REF(CanvasPosition);
	P_FINISH;
	*static_cast<FVector*>(Result) = Project(CanvasPosition);
}

void UUIScreenObject::execScreenToPixel(FFrame& Stack, RESULT_DECL)
{
	P_GET_STRUCT_REF(FVector4, ScreenPosition);
	P_FINISH;
	*static_cast<FVector2D*>(Result) = ScreenToPixel(ScreenPosition);
}

FVector4 UUIScreenObject::PixelToScreen(const FVector2D& PixelPosition)
{
	FVector4 Result(PixelPosition.X, PixelPosition.Y, 0.f, 1.f);
	const UUIScene* Scene = GetScene();
	const UUISceneClient* Client = Scene ? Scene->SceneClient : NULL;
	const FViewport* Viewport = Client ? Client->RenderViewport : NULL;
	if (Viewport)
	{
		Result.X = 2.f * PixelPosition.X / Viewport->GetSizeX() - 1.f;
		Result.Y = 1.f - 2.f * PixelPosition.Y / Viewport->GetSizeY();
	}
	return Result;
}

FVector UUIScreenObject::ScreenToCanvas(const FVector4& ScreenPosition)
{
	const FVector4 Canvas = GetInverseCanvasToScreen().TransformFVector4(ScreenPosition);
	const FLOAT InvW = 1.f / Canvas.W;
	return FVector(Canvas.X * InvW, Canvas.Y * InvW, Canvas.Z * InvW);
}

FVector UUIScreenObject::DeProject(const FVector& PixelPosition)
{
	FVector4 Screen = PixelToScreen(FVector2D(PixelPosition.X, PixelPosition.Y));
	Screen.Z = PixelPosition.Z;
	return ScreenToCanvas(Screen);
}

FVector UUIScreenObject::PixelToCanvas(const FVector2D& PixelPosition)
{
	FVector4 Screen = PixelToScreen(PixelPosition);
	const FVector Near = ScreenToCanvas(Screen);
	Screen.Z = 1.f;
	const FVector Far = ScreenToCanvas(Screen);
	const FVector RayEnd = Near + (Far - Near).SafeNormal() * (FLT_MAX * 0.5f);
	const FVector Point = FLinePlaneIntersection(Near, RayEnd, FVector(0.f, 0.f, 0.f), FVector(0.f, 0.f, 1.f));
	return Point - FVector(GPixelCenterOffset, GPixelCenterOffset, 0.f);
}

FVector UUIObject::PixelToWidget(const FVector2D& PixelPosition)
{
	return PixelToCanvas(PixelPosition);
}

UBOOL UUIScreenObject::GetViewportOffset(FVector2D& OutOffset)
{
	const UUIScene* Scene = GetScene();
	const UUISceneClient* Client = Scene ? Scene->SceneClient : NULL;
	return Client && Client->GetViewportRenderOffset(Scene, OutOffset);
}

FLOAT UUIScreenObject::GetViewportScale()
{
	const UUIScene* Scene = GetScene();
	const UUISceneClient* Client = Scene ? Scene->SceneClient : NULL;
	return Client ? Client->GetViewportScale(Scene) : 1.f;
}

UBOOL UUIScreenObject::GetViewportOrigin(FVector2D& OutOrigin)
{
	const UUIScene* Scene = GetScene();
	const UUISceneClient* Client = Scene ? Scene->SceneClient : NULL;
	return Client && Client->GetViewportOffset(Scene, OutOrigin);
}

UBOOL UUIScreenObject::GetViewportSize(FVector2D& OutSize)
{
	const UUIScene* Scene = GetScene();
	if (!Scene || !Scene->SceneClient)
	{
		return FALSE;
	}
	OutSize = Scene->CurrentViewportSize;
	return TRUE;
}

void UUIScreenObject::execDeProject(FFrame& Stack, RESULT_DECL)
{
	P_GET_VECTOR_REF(PixelPosition);
	P_FINISH;
	*static_cast<FVector*>(Result) = DeProject(PixelPosition);
}

void UUIScreenObject::execCanvasToScreen(FFrame& Stack, RESULT_DECL)
{
	P_GET_VECTOR_REF(CanvasPosition);
	P_FINISH;
	*static_cast<FVector4*>(Result) = CanvasToScreen(CanvasPosition);
}

void UUIScreenObject::execPixelToScreen(FFrame& Stack, RESULT_DECL)
{
	P_GET_STRUCT_REF(FVector2D, PixelPosition);
	P_FINISH;
	*static_cast<FVector4*>(Result) = PixelToScreen(PixelPosition);
}

void UUIScreenObject::execScreenToCanvas(FFrame& Stack, RESULT_DECL)
{
	P_GET_STRUCT_REF(FVector4, ScreenPosition);
	P_FINISH;
	*static_cast<FVector*>(Result) = ScreenToCanvas(ScreenPosition);
}

void UUIScreenObject::execPixelToCanvas(FFrame& Stack, RESULT_DECL)
{
	P_GET_STRUCT_REF(FVector2D, PixelPosition);
	P_FINISH;
	*static_cast<FVector*>(Result) = PixelToCanvas(PixelPosition);
}

void UUIScreenObject::execGetCanvasToScreen(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<FMatrix*>(Result) = GetCanvasToScreen();
}

void UUIScreenObject::execGetInverseCanvasToScreen(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<FMatrix*>(Result) = GetInverseCanvasToScreen();
}

void UUIScreenObject::execGetViewportOffset(FFrame& Stack, RESULT_DECL)
{
	P_GET_STRUCT_REF(FVector2D, OutOffset);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = GetViewportOffset(OutOffset);
}

void UUIScreenObject::execGetViewportOrigin(FFrame& Stack, RESULT_DECL)
{
	P_GET_STRUCT_REF(FVector2D, OutOrigin);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = GetViewportOrigin(OutOrigin);
}

void UUIScreenObject::execGetViewportScale(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetViewportScale();
}

void UUIScreenObject::execGetViewportSize(FFrame& Stack, RESULT_DECL)
{
	P_GET_STRUCT_REF(FVector2D, OutSize);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = GetViewportSize(OutSize);
}

void UUIScreenObject::execGetViewportWidth(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetViewportWidth();
}

void UUIScreenObject::execGetViewportHeight(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetViewportHeight();
}

void UUIScreenObject::execGetAspectRatioAutoScaleFactor(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT_OPTX(UFont, BaseFont, NULL);
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetResolutionScale(BaseFont);
}

UBOOL UUIObject::ContainsPoint(const FVector2D& PixelPosition)
{
	const UUIObject* Branch = this;
	for (UUIObject* Parent = Owner; Parent; Branch = Parent, Parent = Parent->Owner)
	{
		UUIScrollFrame* ScrollFrame = Cast<UUIScrollFrame>(Parent);
		if (ScrollFrame && !ScrollFrame->IsScrollbar(Branch))
		{
			FLOAT MinX, MinY, MaxX, MaxY;
			ScrollFrame->GetClipRegion(MinX, MinY, MaxX, MaxY);
			const FVector ParentPoint = ScrollFrame->PixelToWidget(PixelPosition);
			if (ParentPoint.X < MinX || ParentPoint.X > MaxX || ParentPoint.Y < MinY || ParentPoint.Y > MaxY)
			{
				return FALSE;
			}
		}
	}

	const FVector Point = PixelToWidget(PixelPosition);
	return Point.X >= RenderBounds[UIFACE_Left] && Point.X <= RenderBounds[UIFACE_Right]
		&& Point.Y >= RenderBounds[UIFACE_Top] && Point.Y <= RenderBounds[UIFACE_Bottom];
}

FLOAT UUIScreenObject::GetPosition(EUIWidgetFace Face, EPositionEvalType OutputType, UBOOL bZeroOrigin,
	UBOOL bIgnoreDockPadding)
{
	if (OutputType == EVALPOS_None)
	{
		return Position.Value[Face];
	}
	FLOAT PositionInPixels = GetPositionPixels(*this, Face, bIgnoreDockPadding);
	FVector2D Origin(0.f, 0.f);
	if (!bZeroOrigin && GetViewportOrigin(Origin))
	{
		PositionInPixels += GetAxis(Origin, IsHorizontal(Face));
	}
	if (OutputType != EVALPOS_PixelViewport)
	{
		const FPositionBasis Output = GetPositionBasis(*this, Face, OutputType, FALSE, FALSE);
		PositionInPixels = (PositionInPixels - Output.Origin) / Output.Scale;
	}
	return PositionInPixels;
}

FVector UUIScreenObject::GetPositionVector(UBOOL bIncludeParentPosition)
{
	const EPositionEvalType OutputType = bIncludeParentPosition ? EVALPOS_PixelViewport : EVALPOS_PixelOwner;
	const FLOAT X = GetPosition(UIFACE_Left, OutputType, FALSE, FALSE);
	const FLOAT Y = GetPosition(UIFACE_Top, OutputType, FALSE, FALSE);
	return FVector(X, Y, 0.f);
}

void UUIScreenObject::execSetPosition(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(NewValue);
	P_GET_BYTE(Face);
	P_GET_BYTE_OPTX(InputType, EVALPOS_PixelOwner);
	P_GET_UBOOL_OPTX(bZeroOrigin, FALSE);
	P_FINISH;
	SetPositionFromScale(static_cast<EUIWidgetFace>(Face), NewValue, static_cast<EPositionEvalType>(InputType),
		bZeroOrigin);
}

void UUIScreenObject::execGetPosition(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE(Face);
	P_GET_BYTE_OPTX(OutputType, EVALPOS_None);
	P_GET_UBOOL_OPTX(bZeroOrigin, FALSE);
	P_GET_UBOOL_OPTX(bIgnoreDockPadding, FALSE);
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetPosition(static_cast<EUIWidgetFace>(Face),
		static_cast<EPositionEvalType>(OutputType), bZeroOrigin, bIgnoreDockPadding);
}

void UUIScreenObject::execGetBounds(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE(Dimension);
	P_GET_BYTE_OPTX(OutputType, EVALPOS_None);
	P_GET_UBOOL_OPTX(bIgnoreDockPadding, FALSE);
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetBounds(static_cast<EUIOrientation>(Dimension),
		static_cast<EPositionEvalType>(OutputType), bIgnoreDockPadding);
}

void UUIScreenObject::execGetPositionVector(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bIncludeParentPosition, TRUE);
	P_FINISH;
	*static_cast<FVector*>(Result) = GetPositionVector(bIncludeParentPosition);
}

FLOAT UUIScreenObject::GetPositionInViewport(EUIWidgetFace Face)
{
	return GetPosition(Face, EVALPOS_PixelViewport, FALSE, FALSE);
}

namespace
{
FVector2D GetSceneViewportExtent(const UUIScreenObject& Widget)
{
	const UUIScene* Scene = Widget.GetScene();
	if (Scene && Scene->SceneClient && Scene->SceneClient->IsSceneInitialized(Scene))
	{
		return Scene->CurrentViewportSize;
	}
	UGameViewportClient* ViewportClient = GEngine->GameViewport;
	if (ViewportClient && ViewportClient->Viewport)
	{
		return FVector2D(static_cast<FLOAT>(ViewportClient->Viewport->GetSizeX()),
			static_cast<FLOAT>(ViewportClient->Viewport->GetSizeY()));
	}
	return FVector2D(1024.f, 768.f);
}
}

FLOAT UUIScreenObject::GetViewportHeight() const
{
	return GetSceneViewportExtent(*this).Y;
}

FLOAT UUIScreenObject::GetViewportWidth() const
{
	return GetSceneViewportExtent(*this).X;
}

FLOAT UUIScreenObject::GetResolutionScale(UFont* Font) const
{
	const UUIScene* Scene = HasAnyFlags(RF_ClassDefaultObject) ? NULL : GetScene();
	const FVector2D BaseResolution(1024.f, 768.f);
	const FVector2D Size = Scene && Scene->SceneClient ? Scene->CurrentViewportSize : BaseResolution;
	FVector2D AuthoredSize = BaseResolution;
	if (Font)
	{
		constexpr FLOAT AuthoredAspect = 1.333333f;
		AuthoredSize.Y = Font->GetAuthoredViewportHeight(Size.Y);
		AuthoredSize.X = AuthoredSize.Y * AuthoredAspect;
	}
	return Min(Size.X / AuthoredSize.X, Size.Y / AuthoredSize.Y);
}

FLOAT UUIScreenObject::GetPositionInScene(EUIWidgetFace Face)
{
	return GetPosition(Face, EVALPOS_PixelViewport, TRUE, FALSE);
}

FLOAT UUIScreenObject::GetBounds(EUIOrientation Orientation, EPositionEvalType OutputType, UBOOL bIgnoreDockPadding)
{
	const UBOOL bHorizontal = Orientation == UIORIENT_Horizontal;
	FUIScreenValue_Extent Extent = { GetPixelExtent(*this, bHorizontal, bIgnoreDockPadding),
		UIEXTENTEVAL_Pixels, Orientation };
	switch (OutputType)
	{
	case EVALPOS_PercentageViewport:
		return Extent.GetValue(this, UIEXTENTEVAL_PercentViewport);
	case EVALPOS_PercentageOwner:
		return Extent.GetValue(this, UIEXTENTEVAL_PercentOwner);
	case EVALPOS_PercentageScene:
		return Extent.GetValue(this, UIEXTENTEVAL_PercentScene);
	default:
		return Extent.Value;
	}
}

FLOAT FUIScreenValue_Extent::GetScale(UUIScreenObject* Owner, EUIExtentEvalType Type) const
{
	if (Type == UIEXTENTEVAL_PercentViewport)
	{
		return GetAxis(GetCachedSceneSize(Owner->GetScene()), Orientation == UIORIENT_Horizontal);
	}

	UUIScreenObject* Basis = Type == UIEXTENTEVAL_PercentSelf ? Owner : Owner->GetParent();
	if (Basis == NULL || Type == UIEXTENTEVAL_PercentScene)
	{
		Basis = Owner->GetScene();
	}
	return Basis->GetBounds(Orientation, EVALPOS_PixelViewport, FALSE);
}

FLOAT FUIScreenValue_Extent::GetValue(UUIScreenObject* Owner, EUIExtentEvalType OutputType) const
{
	FLOAT Result = Value;
	if (Owner && ScaleType != OutputType && Result != 0.f)
	{
		if (ScaleType != UIEXTENTEVAL_Pixels)
		{
			Result *= GetScale(Owner, ScaleType);
		}
		if (OutputType != UIEXTENTEVAL_Pixels)
		{
			Result /= GetScale(Owner, OutputType);
		}
	}
	return Result;
}

namespace
{
FLOAT ConvertToAuthoredPosition(UUIScreenObject& Widget, EUIWidgetFace Face, FLOAT NewValue,
	EPositionEvalType InputScale, UBOOL bIgnoreViewportOrigin)
{
	const EPositionEvalType DestinationScale = Widget.Position.ScaleType[Face];
	if (InputScale != EVALPOS_None && InputScale != DestinationScale)
	{
		if (InputScale != EVALPOS_PixelViewport)
		{
			const FPositionBasis Input = GetPositionBasis(Widget, Face, InputScale, FALSE, FALSE);
			NewValue = NewValue * Input.Scale + Input.Origin;
		}
		if (DestinationScale != EVALPOS_PixelViewport)
		{
			const FPositionBasis Destination = GetPositionBasis(Widget, Face, DestinationScale, FALSE, FALSE);
			NewValue = (NewValue - Destination.Origin) / Destination.Scale;
		}
	}
	else if (InputScale == EVALPOS_PixelViewport && !bIgnoreViewportOrigin)
	{
		UUIScene* Scene = Widget.GetScene();
		FVector2D Offset;
		if (Scene && Scene->SceneClient && Scene->SceneClient->GetViewportOffset(Scene, Offset))
		{
			NewValue -= GetAxis(Offset, IsHorizontal(Face));
		}
	}

	return NewValue;
}
}

void UUIScreenObject::NotifyPositionChanged()
{
	UBOOL bHadResolvedPosition = FALSE;
	if (const UUIObject* Widget = Cast<UUIObject>(this))
	{
		for (INT Face = 0; Face < UIFACE_MAX; ++Face)
		{
			bHadResolvedPosition |= Widget->DockTargets.bResolved[Face] != 0;
		}
	}
	else if (const UUIScene* Scene = Cast<UUIScene>(this))
	{
		bHadResolvedPosition = !Scene->bUpdateScenePositions;
	}
	if (bHadResolvedPosition)
	{
		RequestSceneUpdate(FALSE, TRUE, FALSE, FALSE);
	}
	if (__NotifyPositionChanged__Delegate.IsCallable(this))
	{
		UUIScreenObject* Sender = this;
		ProcessDelegate(ENGINE_NotifyPositionChanged, &__NotifyPositionChanged__Delegate, &Sender);
	}
}

UBOOL UUIObject::SetDockTarget(EUIWidgetFace SourceFace, UUIScreenObject* Target, EUIWidgetFace TargetFace)
{
	if (!CanChangeDocking() || SourceFace >= UIFACE_MAX || Target == this)
	{
		return FALSE;
	}

	UUIObject* TargetWidget = Target ? Cast<UUIObject>(Target) : NULL;
	if (TargetWidget && TargetFace < UIFACE_MAX && TargetWidget->DockTargets.TargetWidget[TargetFace] == this
		&& TargetWidget->DockTargets.TargetFace[TargetFace] == SourceFace)
	{
		return FALSE;
	}
	UUIObject* StoredTarget = Target && !TargetWidget ? DockTargets.OwnerWidget : TargetWidget;
	if (DockTargets.TargetWidget[SourceFace] != StoredTarget || DockTargets.TargetFace[SourceFace] != TargetFace)
	{
		Modify(FALSE);
		DockTargets.TargetWidget[SourceFace] = StoredTarget;
		DockTargets.TargetFace[SourceFace] = TargetFace;
		RequestSceneUpdate(TRUE, TRUE, FALSE, FALSE);
	}
	return TRUE;
}

FLOAT UUIObject::GetDockPaddingPixels(EUIWidgetFace SourceFace)
{
	const FUIScreenValue_DockPadding& Padding = DockTargets.DockPadding;
	const FLOAT Scale = DockTargets.OwnerWidget
		? GetDockPaddingScale(*DockTargets.OwnerWidget, SourceFace, Padding.PaddingScaleType[SourceFace]) : 1.f;
	return Padding.PaddingValue[SourceFace] * Scale;
}

UBOOL UUIObject::SetDockPadding(EUIWidgetFace SourceFace, FLOAT Value, EUIDockPaddingEvalType InputType,
	UBOOL bModifyPaddingScaleType)
{
	if (!CanChangeDocking() || SourceFace >= UIFACE_MAX || InputType >= UIPADDINGEVAL_MAX || !DockTargets.OwnerWidget)
	{
		return FALSE;
	}

	Modify(FALSE);
	FUIScreenValue_DockPadding& Padding = DockTargets.DockPadding;
	if (bModifyPaddingScaleType)
	{
		Padding.PaddingScaleType[SourceFace] = InputType;
	}
	const EUIDockPaddingEvalType StoredType = Padding.PaddingScaleType[SourceFace];
	if (StoredType != InputType)
	{
		Value *= GetDockPaddingScale(*this, SourceFace, InputType);
		if (StoredType != UIPADDINGEVAL_Pixels)
		{
			Value /= GetDockPaddingScale(*this, SourceFace, StoredType);
		}
	}
	if (Padding.PaddingValue[SourceFace] != Value)
	{
		RequestSceneUpdate(FALSE, TRUE, FALSE, FALSE);
	}
	Padding.PaddingValue[SourceFace] = Value;
	RequestSceneUpdate(TRUE, TRUE, FALSE, FALSE);
	return TRUE;
}

UBOOL UUIObject::SetDockParameters(EUIWidgetFace SourceFace, UUIScreenObject* Target, EUIWidgetFace TargetFace,
	FLOAT Padding, EUIDockPaddingEvalType InputType, UBOOL bModifyPaddingScaleType)
{
	return SetDockTarget(SourceFace, Target, TargetFace)
		&& SetDockPadding(SourceFace, Padding, InputType, bModifyPaddingScaleType);
}

UBOOL UUIObject::SetAutoSizedExtent(EUIOrientation Orientation, FLOAT Extent)
{
	const UBOOL bHorizontal = Orientation == UIORIENT_Horizontal;
	const EUIWidgetFace Near = bHorizontal ? UIFACE_Left : UIFACE_Top;
	const EUIWidgetFace Far = bHorizontal ? UIFACE_Right : UIFACE_Bottom;
	const UBOOL bFarDocked = DockTargets.TargetFace[Far] < UIFACE_MAX;
	if (bFarDocked && DockTargets.TargetFace[Near] < UIFACE_MAX)
	{
		return FALSE;
	}

	const EUIWidgetFace Face = bFarDocked ? Near : Far;
	const FLOAT RenderPosition = bFarDocked ? RenderBounds[Far] - Extent : RenderBounds[Near] + Extent;
	const EPositionEvalType InputScale = bFarDocked ? EVALPOS_PixelViewport : EVALPOS_PixelOwner;
	const FLOAT InputValue = bFarDocked ? RenderPosition : Extent;
	constexpr FLOAT PositionChangeTolerance = 1.0e-5f;
	const UBOOL bChanged = Abs(Position.Value[Face] - InputValue) > PositionChangeTolerance;
	const FLOAT NewValue = ConvertToAuthoredPosition(*this, Face, InputValue, InputScale, TRUE);
	Position.SetValue(Face, NewValue, EVALPOS_None);
	RenderBounds[Face] = RenderPosition;
	Position.bInvalidated[Face] = FALSE;
	DockTargets.bResolved[Face] = TRUE;
	return bChanged;
}

FLOAT UUIScreenObject::GetPositionInOwner(EUIWidgetFace Face)
{
	return GetLocalPosition(*this, Face);
}

void UUIScreenObject::SetPositionScaleType(EUIWidgetFace Face, EPositionEvalType Scale)
{
	if (Position.ScaleType[Face] != Scale)
	{
		const FLOAT ExistingPosition = GetPositionPixels(*this, Face, FALSE);
		Position.ScaleType[Face] = Scale;
		Position.SetValue(Face, ConvertToAuthoredPosition(*this, Face, ExistingPosition, EVALPOS_PixelViewport, TRUE), Scale);
	}
}

void UUIScreenObject::SetPositionFromScale(EUIWidgetFace Face, FLOAT NewValue, EPositionEvalType InputScale,
	UBOOL bIgnoreViewportOrigin)
{
	NewValue = ConvertToAuthoredPosition(*this, Face, NewValue, InputScale, bIgnoreViewportOrigin);

	const FLOAT PositionChangeTolerance = 1.0e-5f;
	const UBOOL bChanged = Abs(Position.Value[Face] - NewValue) > PositionChangeTolerance;
	if (bChanged)
	{
		InvalidatePosition(Face);
	}
	Position.SetValue(Face, NewValue, EVALPOS_None);
	if (bChanged)
	{
		NotifyPositionChanged();
	}
}

FVector UUIObject::GetAnchorPosition(UBOOL bRelativeToWidget, UBOOL bPixelSpace)
{
	FVector Anchor(0.0f, 0.0f, 0.0f);
	switch (Rotation.AnchorType)
	{
	case RA_Absolute:
		Anchor.X = GetAuthoredAnchorPosition(*this, UIFACE_Left);
		Anchor.Y = GetAuthoredAnchorPosition(*this, UIFACE_Top);
		break;
	case RA_Center:
		Anchor.X = GetPixelExtent(*this, TRUE, FALSE) * 0.5f;
		Anchor.Y = GetPixelExtent(*this, FALSE, FALSE) * 0.5f;
		break;
	case RA_PivotLeft:
		Anchor.X = Anchor.Y = GetPixelExtent(*this, FALSE, FALSE) * 0.5f;
		break;
	case RA_PivotRight:
		Anchor.Y = GetPixelExtent(*this, FALSE, FALSE) * 0.5f;
		Anchor.X = GetLocalPosition(*this, UIFACE_Right) - Anchor.Y;
		break;
	case RA_PivotTop:
		Anchor.X = Anchor.Y = GetPixelExtent(*this, TRUE, FALSE) * 0.5f;
		break;
	case RA_PivotBottom:
		Anchor.X = GetPixelExtent(*this, TRUE, FALSE) * 0.5f;
		Anchor.Y = GetLocalPosition(*this, UIFACE_Bottom) - Anchor.X;
		break;
	case RA_UpperRight:
		Anchor.X = GetPixelExtent(*this, TRUE, FALSE);
		break;
	case RA_LowerLeft:
		Anchor.Y = GetPixelExtent(*this, FALSE, FALSE);
		break;
	case RA_LowerRight:
		Anchor.X = GetPixelExtent(*this, TRUE, FALSE);
		Anchor.Y = GetPixelExtent(*this, FALSE, FALSE);
		break;
	case RA_UpperLeft:
	default:
		break;
	}
	if (bRelativeToWidget && !bPixelSpace)
	{
		return Anchor;
	}
	FVector2D ViewportOrigin(0.f, 0.f);
	if (const UUIScene* Scene = GetScene())
	{
		if (const UUISceneClient* Client = Scene->SceneClient)
		{
			if (!Client->GetViewportOffset(Scene, ViewportOrigin))
			{
				ViewportOrigin = FVector2D(0.f, 0.f);
			}
		}
	}
	const FLOAT Left = GetPositionInScene(UIFACE_Left) + ViewportOrigin.X;
	const FLOAT Top = GetPositionInScene(UIFACE_Top) + ViewportOrigin.Y;
	const FVector Origin(Left, Top, 0.f);
	const FVector AbsoluteAnchor = Origin + Anchor;
	if (!bPixelSpace)
	{
		return AbsoluteAnchor;
	}
	if (!bRelativeToWidget)
	{
		return Project(AbsoluteAnchor);
	}
	const FVector ProjectedOrigin = Project(Origin);
	return Project(AbsoluteAnchor) - ProjectedOrigin;
}

void UUIObject::SetAnchorPosition(const FVector& NewAnchor, EPositionEvalType InputScale)
{
	const EUIWidgetFace Axes[] = {UIFACE_Left, UIFACE_Top};
	for (INT Axis = 0; Axis < ARRAY_COUNT(Axes); ++Axis)
	{
		const EPositionEvalType StoredScale = static_cast<EPositionEvalType>(Rotation.AnchorPosition.ScaleType[Axis]);
		const FPositionBasis Input = GetPositionBasis(*this, Axes[Axis], InputScale, TRUE, FALSE);
		const FPositionBasis Output = GetPositionBasis(*this, Axes[Axis], StoredScale, TRUE, FALSE);
		Rotation.AnchorPosition.Value[Axis] = Output.Scale != 0.f
			? (NewAnchor[Axis] * Input.Scale + Input.Origin - Output.Origin) / Output.Scale : 0.f;
	}
	Rotation.AnchorPosition.ZDepth = NewAnchor.Z;
	UpdateWidgetRenderTransform();
}

void UUIObject::GetPositionExtents(FLOAT& MinX, FLOAT& MaxX, FLOAT& MinY, FLOAT& MaxY, UBOOL bIncludeRotation)
{
	MinX = GetPositionInViewport(UIFACE_Left);
	MaxX = GetPositionInViewport(UIFACE_Right);
	MinY = GetPositionInViewport(UIFACE_Top);
	MaxY = GetPositionInViewport(UIFACE_Bottom);
	if (bIncludeRotation && HasTransform(TRUE))
	{
		UpdateRenderBoundsVertices(FALSE);
		MinX = MaxX = RenderBoundsVertices[0].X;
		MinY = MaxY = RenderBoundsVertices[0].Y;
		for (INT Index = 1; Index < ARRAY_COUNT(RenderBoundsVertices); ++Index)
		{
			MinX = Min(MinX, RenderBoundsVertices[Index].X);
			MaxX = Max(MaxX, RenderBoundsVertices[Index].X);
			MinY = Min(MinY, RenderBoundsVertices[Index].Y);
			MaxY = Max(MaxY, RenderBoundsVertices[Index].Y);
		}
	}
}

void UUIObject::UpdateWidgetRenderTransform()
{
	const FVector Anchor = GetAnchorPosition(TRUE, FALSE);
	Rotation.TransformMatrix = FTranslationMatrix(FVector(-Anchor.X, -Anchor.Y, Rotation.AnchorPosition.ZDepth))
		* FRotationMatrix(Rotation.Rotation) * FTranslationMatrix(Anchor);
	RebuildKeyboardNavigation();
}

void UUIObject::UpdateRenderBoundsVertices(UBOOL bRecurse)
{
	UBOOL bTransformed = FALSE;
	for (const UUIObject* Widget = this; Widget; Widget = Widget->Owner)
	{
		if (!(Widget->Rotation.TransformMatrix == FMatrix::Identity) || Widget->ZDepth != 0.f)
		{
			bTransformed = TRUE;
			break;
		}
	}

	if (bTransformed)
	{
		const FLOAT Left = GetPositionInViewport(UIFACE_Left);
		const FLOAT Top = GetPositionInViewport(UIFACE_Top);
		const FLOAT Right = GetPositionInViewport(UIFACE_Right);
		const FLOAT Bottom = GetPositionInViewport(UIFACE_Bottom);
		const FVector4 Corners[] =
		{
			FVector4(Left, Top, 0.f, 1.f),
			FVector4(Right, Top, 0.f, 1.f),
			FVector4(Right, Bottom, 0.f, 1.f),
			FVector4(Left, Bottom, 0.f, 1.f),
		};

		UUIScene* Scene = GetScene();
		UUISceneClient* Client = Scene ? Scene->SceneClient : NULL;
		FViewport* Viewport = Client ? Client->RenderViewport : NULL;
		if (Viewport)
		{
			const FMatrix Transform = Client->GetCanvasToScreen(this);
			for (INT CornerIndex = 0; CornerIndex < ARRAY_COUNT(Corners); ++CornerIndex)
			{
				RenderBoundsVertices[CornerIndex] = ScreenToPixel(Transform.TransformFVector4(Corners[CornerIndex]));
			}
		}
		else
		{
			for (INT CornerIndex = 0; CornerIndex < ARRAY_COUNT(Corners); ++CornerIndex)
			{
				RenderBoundsVertices[CornerIndex] = FVector2D(0.f, 0.f);
			}
		}
	}

	if (bRecurse)
	{
		for (INT Index = 0; Index < Children.Num(); ++Index)
		{
			Children(Index)->UpdateRenderBoundsVertices(TRUE);
		}
	}
}

void UUIObject::NotifyResolutionChanged(const FVector2D& OldSize, const FVector2D& NewSize)
{
	for (INT Index = 0; Index < UIFACE_MAX; ++Index)
	{
		if (IsPercentage(Position.ScaleType[Index]))
		{
			InvalidatePosition(static_cast<EUIWidgetFace>(Index));
		}
	}

	UUIScene* Scene = GetScene();
	for (INT Axis = UIFACE_Left; Axis <= UIFACE_Top; ++Axis)
	{
		const EUIWidgetFace Near = static_cast<EUIWidgetFace>(Axis);
		const EUIWidgetFace Far = static_cast<EUIWidgetFace>(Axis + UIFACE_Right);
		const UBOOL bHorizontal = Axis == UIFACE_Left;
		const UBOOL bFixedDockedExtent = bHorizontal ? DockTargets.bLockWidthWhenDocked : DockTargets.bLockHeightWhenDocked;
		if (bFixedDockedExtent && IsPercentage(Position.ScaleType[Near])
			&& DockTargets.TargetFace[Near] >= UIFACE_MAX && DockTargets.TargetFace[Far] < UIFACE_MAX)
		{
			Scene->CurrentViewportSize = OldSize;
			const FLOAT OldExtent = GetPixelExtent(*this, bHorizontal, FALSE);
			const FLOAT FarPosition = GetPositionPixels(*this, Far, FALSE);
			Scene->CurrentViewportSize = NewSize;
			SetPositionFromScale(Near, FarPosition - OldExtent, EVALPOS_PixelViewport);
		}
	}

	if (Position.AspectRatioMode == UIASPECTRATIO_AdjustWidth && IsPercentage(Position.ScaleType[UIFACE_Right]))
	{
		Scene->CurrentViewportSize = OldSize;
		const FLOAT OldWidth = GetPixelExtent(*this, TRUE, FALSE);
		Scene->CurrentViewportSize = NewSize;
		SetPositionFromScale(UIFACE_Right, OldWidth / (OldSize.Y / NewSize.Y), EVALPOS_PixelOwner);
	}
	else if (Position.AspectRatioMode == UIASPECTRATIO_AdjustHeight && IsPercentage(Position.ScaleType[UIFACE_Bottom]))
	{
		Scene->CurrentViewportSize = OldSize;
		const FLOAT OldHeight = GetPixelExtent(*this, FALSE, FALSE);
		Scene->CurrentViewportSize = NewSize;
		SetPositionFromScale(UIFACE_Bottom, OldHeight / (OldSize.X / NewSize.X), EVALPOS_PixelOwner);
	}

	UpdateWidgetRenderTransform();
	NotifyChildrenResolutionChanged(OldSize, NewSize);
}


void UUIObject::InvalidatePositionDependencies(EUIWidgetFace Face)
{
	const UBOOL bHorizontal = Face == UIFACE_Left || Face == UIFACE_Right;
	const EUIWidgetFace NearFace = bHorizontal ? UIFACE_Left : UIFACE_Top;
	const EUIWidgetFace FarFace = bHorizontal ? UIFACE_Right : UIFACE_Bottom;
	const UBOOL bNear = Face == NearFace;
	if (bNear && IsPositionCurrent(FarFace)
		&& (Position.ScaleType[FarFace] == EVALPOS_PixelOwner
			|| Position.ScaleType[FarFace] == EVALPOS_PercentageOwner))
	{
		Position.bInvalidated[FarFace] = TRUE;
	}
	if (!bNear && (bHorizontal ? DockTargets.bLockWidthWhenDocked : DockTargets.bLockHeightWhenDocked)
		&& IsPositionCurrent(NearFace))
	{
		Position.bInvalidated[NearFace] = TRUE;
	}
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		if (UUIObject* Child = Children(Index))
		{
			const EPositionEvalType ChildNearScale = Child->Position.ScaleType[NearFace];
			if (Child->IsPositionCurrent(NearFace)
				&& (ChildNearScale == EVALPOS_PercentageOwner || (bNear && ChildNearScale == EVALPOS_PixelOwner)))
			{
				Child->InvalidatePosition(NearFace);
			}
			if (Child->IsPositionCurrent(FarFace) && Child->Position.ScaleType[FarFace] == EVALPOS_PercentageOwner)
			{
				Child->InvalidatePosition(FarFace);
			}
		}
	}
}


namespace UE3::RetailEngine
{
void ResolveDockingFace(UUIObject& Widget, EUIWidgetFace Face)
{
	FUIDockingSet& Dock = Widget.DockTargets;
	for (;;)
	{
		if (Dock.bResolved[Face] && !Widget.Position.bInvalidated[Face])
		{
			return;
		}

		const UBOOL bHorizontal = IsHorizontal(Face);
		const EUIWidgetFace Near = bHorizontal ? UIFACE_Left : UIFACE_Top;
		const EUIWidgetFace Far = bHorizontal ? UIFACE_Right : UIFACE_Bottom;
		const EUIWidgetFace Opposite = Face == Near ? Far : Near;
		UBOOL bOppositeInvalidated = FALSE;
		FLOAT NewPosition;
		if (Dock.TargetFace[Face] < UIFACE_MAX)
		{
			const EUIWidgetFace TargetFace = static_cast<EUIWidgetFace>(Dock.TargetFace[Face]);
			UUIScreenObject* Target = GetDockTarget(Dock, Face);
			if (!Target)
			{
				Target = Widget.GetScene();
			}
			NewPosition = GetViewportPositionPixels(*Target, TargetFace, FALSE);
			if (IsHorizontal(TargetFace) == bHorizontal)
			{
				NewPosition += Widget.GetDockPaddingPixels(Face);
			}

			FVector2D ViewportOffset(0.f, 0.f);
			UUIScene* Scene = Widget.GetScene();
			if (Scene && Scene->SceneClient)
			{
				Scene->SceneClient->GetViewportOffset(Scene, ViewportOffset);
			}
			const FLOAT LocalPosition = NewPosition - GetAxis(ViewportOffset, bHorizontal);
			const UBOOL bKeepExtent = Dock.TargetFace[Opposite] >= UIFACE_MAX &&
				(bHorizontal ? Dock.bLockWidthWhenDocked : Dock.bLockHeightWhenDocked);
			if (!bKeepExtent)
			{
				Widget.Position.SetValue(Face, LocalPosition, EVALPOS_PixelViewport);
			}
			else
			{
				const FLOAT PositionChangeTolerance = 1.0e-5f;
				if (Face == Near)
				{
					const FLOAT Extent = GetPositionPixels(Widget, Far, FALSE) - GetPositionPixels(Widget, Near, FALSE);
					if (Abs(Extent - GetPositionPixels(Widget, Far, FALSE)) > PositionChangeTolerance ||
						Widget.Position.ScaleType[Far] != EVALPOS_PixelOwner)
					{
						Widget.Position.bInvalidated[Far] = TRUE;
						Widget.InvalidatePositionDependencies(Far);
						bOppositeInvalidated = TRUE;
					}
					Widget.Position.SetValue(Far, Extent, EVALPOS_PixelOwner);
				}
				else
				{
					const FLOAT OppositePosition = GetPositionPixels(Widget, Near, FALSE);
					const FLOAT NewNearPosition = Widget.RenderBounds[Far] != 0.f || Widget.RenderBounds[Near] != 0.f
						? LocalPosition - (Widget.RenderBounds[Far] - Widget.RenderBounds[Near])
						: OppositePosition;
					if (Abs(NewNearPosition - OppositePosition) > PositionChangeTolerance ||
						Widget.Position.ScaleType[Near] != EVALPOS_PixelViewport)
					{
						Widget.InvalidatePosition(Near);
						bOppositeInvalidated = TRUE;
					}
					Widget.Position.SetValue(Near, NewNearPosition, EVALPOS_PixelViewport);
				}
			}
		}
		else
		{
			NewPosition = GetViewportPositionPixels(Widget, Face, FALSE);
		}

		Widget.RenderBounds[Face] = NewPosition;
		Dock.bResolved[Face] = TRUE;
		Widget.Position.bInvalidated[Face] = FALSE;
		if (!bOppositeInvalidated || !Dock.bResolved[Opposite])
		{
			return;
		}
		Dock.bResolved[Opposite] = FALSE;
		Face = Opposite;
	}
}
}
#endif
