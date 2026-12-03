#pragma once

#if UE3_RETAIL_TD
#include "UIScreenObject.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class IUIDataStoreSubscriber;
class IUIStyleResolver;
class UUIAnimationSeq;
class UUIDataStore;
class UUIStyle;

struct FUIStyleReference
{
	FName DefaultStyleTag;
	UClass* RequiredStyleClass;
	FGuid AssignedStyleID;
	UUIStyle* ResolvedStyle;
};

struct FUINavigationData
{
	UUIObject* NavigationTarget[4];
	UUIObject* ForcedNavigationTarget[4];
	BYTE bNullOverride[4];
};

enum EUIDockPaddingEvalType : BYTE
{
	UIPADDINGEVAL_Pixels,
	UIPADDINGEVAL_PercentTarget,
	UIPADDINGEVAL_PercentOwner,
	UIPADDINGEVAL_PercentScene,
	UIPADDINGEVAL_PercentViewport,
	UIPADDINGEVAL_MAX
};

struct FUIScreenValue_DockPadding
{
	FLOAT PaddingValue[4];
	EUIDockPaddingEvalType PaddingScaleType[4];
};

struct FUIDockingSet
{
	UUIObject* OwnerWidget;
	UUIObject* TargetWidget[4];
	FUIScreenValue_DockPadding DockPadding;
	BITFIELD bLockWidthWhenDocked:1;
	BITFIELD bLockHeightWhenDocked:1;
	BYTE TargetFace[4];
	BYTE bResolved[4];
	BYTE bLinking[4];
};

struct FUIAnchorPosition
{
	FLOAT Value[2];
	BYTE ScaleType[2];
	FLOAT ZDepth;
};

enum ERotationAnchor : BYTE
{
	RA_Absolute,
	RA_Center,
	RA_PivotLeft,
	RA_PivotRight,
	RA_PivotTop,
	RA_PivotBottom,
	RA_UpperLeft,
	RA_UpperRight,
	RA_LowerLeft,
	RA_LowerRight,
	RA_MAX
};

struct FUIRotation
{
	FRotator Rotation;
	FMatrix TransformMatrix;
	FUIAnchorPosition AnchorPosition;
	ERotationAnchor AnchorType;
};

struct FUIDataStoreBinding
{
	TScriptInterface<IUIDataStoreSubscriber> Subscriber;
	BYTE RequiredFieldType;
	FStringNoInit MarkupString;
	INT BindingIndex;
	FName DataStoreName;
	FName DataStoreField;
	UUIDataStore* ResolvedDataStore;
};

struct FUIAnimSeqRef
{
	UUIAnimationSeq* SeqRef;
	FLOAT PlaybackRate;
	FLOAT AnimTime;
	BITFIELD bIsPlaying:1;
	BITFIELD bIsLooping:1;
	INT LoopCount;
	FVector InitialRenderOffset;
	FRotator InitialRotation;
};

class UUIObject : public UUIScreenObject
{
public:
	FGuid WidgetID;
	FName WidgetTag;
	UUIObject* Owner;
	UUIScene* OwnerScene;
	FUIStyleReference PrimaryStyle;
	FUINavigationData NavigationTargets;
	INT TabIndex;
	FUIDockingSet DockTargets;
	FLOAT RenderBounds[4];
	FVector2D RenderBoundsVertices[4];
	FUIRotation Rotation;
	FVector RenderOffset;
	INT PrivateFlags;
	FUIDataStoreBinding ToolTip;
	FUIDataStoreBinding ContextMenuData;
	UUIObject* AnimationParent;
	FVector AnimationPosition;
	TArrayNoInit<FUIAnimSeqRef> AnimStack;
	TArrayNoInit<TScriptInterface<IUIStyleResolver>> StyleSubscribers;
	BITFIELD bEnableActiveCursorUpdates:1;
	BITFIELD bSupportsPrimaryStyle:1;
	BITFIELD bDebugShowBounds:1;
	FColor DebugBoundsColor;
	FScriptDelegate __OnCreate__Delegate;
	FScriptDelegate __OnValueChanged__Delegate;
	FScriptDelegate __OnRefreshSubscriberValue__Delegate;
	FScriptDelegate __OnPressed__Delegate;
	FScriptDelegate __OnPressRepeat__Delegate;
	FScriptDelegate __OnPressRelease__Delegate;
	FScriptDelegate __OnClicked__Delegate;
	FScriptDelegate __OnDoubleClick__Delegate;
	FScriptDelegate __OnQueryToolTip__Delegate;
	FScriptDelegate __OnOpenContextMenu__Delegate;
	FScriptDelegate __OnCloseContextMenu__Delegate;
	FScriptDelegate __OnContextMenuItemSelected__Delegate;
	FScriptDelegate __OnUIAnimEnd__Delegate;

	void NotifyResolutionChanged(const FVector2D& OldSize, const FVector2D& NewSize) override;
	void InvalidatePositionDependencies(EUIWidgetFace Face) override;
	UBOOL CanAcceptFocus(INT PlayerIndex) override;

	UUIScreenObject* GetParent() override;
	const UUIScene* GetScene() const override;
	UUIScene* GetScene() override;

	DECLARE_ABSTRACT_CLASS(UUIObject, UUIScreenObject, 0, Engine)

private:
	void SetPositionFromScale(EUIWidgetFace Face, FLOAT NewValue, EPositionEvalType InputScale);
	void UpdateWidgetRenderTransform();
};
#endif
