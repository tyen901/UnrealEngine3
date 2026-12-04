#pragma once

#if UE3_RETAIL_TD
#include "UIScreenObject.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class IUIDataStoreSubscriber;
class IUIStyleResolver;
struct FUIDockingNode;
class UUIAnimationSeq;
class UUIDataStore;
class UUIStyle;
class UUISkin;
class UUIToolTip;
struct FUIProviderFieldValue;

struct FUIStyleReference
{
	FName DefaultStyleTag;
	UClass* RequiredStyleClass;
	FGuid AssignedStyleID;
	UUIStyle* ResolvedStyle;

	UUIStyle* GetResolvedStyle(UUISkin* Skin, UBOOL& bChanged);
	FName GetDefaultStyleTag(const UUISkin* Skin) const;
	UBOOL IsDefaultStyle(const UUIStyle* Style) const;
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

	UBOOL ResolveMarkup(const TScriptInterface<IUIDataStoreSubscriber>& InSubscriber);
	UBOOL ClearDataBinding();
	UBOOL GetBindingValue(FUIProviderFieldValue& OutValue) const;
	UBOOL SetBindingValue(const FUIProviderFieldValue& Value) const;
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
	FMatrix GetLocalRenderTransform();
	FMatrix GetRenderTransform();
	FVector PixelToWidget(const FVector2D& PixelPosition);
	virtual UBOOL ContainsPoint(const FVector2D& PixelPosition);
	UUIToolTip* GetToolTip();
	virtual void MouseMoved(const FVector2D& PixelPosition) {}
	virtual void PostRender_Widget(FCanvas* Canvas) {}
	virtual void UpdateWidgetPrimitives(FSceneInterface*) {}
	virtual void TickAnimations(FLOAT DeltaTime);
	virtual void NotifyValueChanged(INT PlayerIndex, INT NotifyFlags = 0);
	virtual UBOOL SetDockTarget(EUIWidgetFace SourceFace, UUIScreenObject* Target, EUIWidgetFace TargetFace);
	FLOAT GetDockPaddingPixels(EUIWidgetFace SourceFace);
	virtual UBOOL SetDockPadding(EUIWidgetFace SourceFace, FLOAT Value, EUIDockPaddingEvalType InputType,
		UBOOL bModifyPaddingScaleType);
	UBOOL SetDockParameters(EUIWidgetFace SourceFace, UUIScreenObject* Target, EUIWidgetFace TargetFace,
		FLOAT Padding, EUIDockPaddingEvalType InputType = UIPADDINGEVAL_Pixels, UBOOL bModifyPaddingScaleType = FALSE);
	virtual UBOOL AddDockingNodes(TArray<FUIDockingNode>& Stack);
	virtual UBOOL AddDockingNode(TArray<FUIDockingNode>& Stack, EUIWidgetFace Face);
	virtual void ResolveFacePosition(EUIWidgetFace Face);
	enum
	{
		FIRST_DEFAULT_DATABINDING_INDEX = 100,
		TOOLTIP_BINDING_INDEX = FIRST_DEFAULT_DATABINDING_INDEX,
		CONTEXTMENU_BINDING_INDEX
	};

	void SetDefaultDataStoreBinding(const FString& MarkupText, INT BindingIndex);
	FString GetDefaultDataStoreBinding(INT BindingIndex) const;
	UBOOL RefreshDefaultDataStoreBinding(INT BindingIndex);
	void GetDefaultBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores) const;
	void GetDataStoreBindings(TArray<FUIDataStoreBinding*>& OutBindings, FName PropertyName = NAME_None);
	void UpdateRenderBoundsVertices(UBOOL bRecurse);
	UBOOL SetAutoSizedExtent(EUIOrientation Orientation, FLOAT Extent);

	void Initialize(UUIScene* InOwnerScene, UUIObject* InOwner) override;
	void Created(UUIScreenObject* CreatorContainer) override;
	virtual UBOOL AllowsWidgetOuterChange() const { return TRUE; }
	UUIScreenObject* GetParent() override;
	const UUIScene* GetScene() const override;
	UUIScene* GetScene() override;
	FName GetWidgetTag() const override;
	FString GetWidgetPathName() override;
	UBOOL ActivateState(UUIState* State, INT PlayerIndex) override;
	UBOOL DeactivateState(UUIState* State, INT PlayerIndex) override;

	UBOOL HasManagedStyle() const;
	UBOOL ResolveStyles(UBOOL bClearExistingValue, FName StyleResolverTag, UProperty* SourceProperty);
	virtual void SetStyleDirtiness(UBOOL bDirty, UUIState* State);
	virtual void Render_Widget(FCanvas* Canvas) {}
	virtual void OnStyleResolved(UUIStyle* Style, const FName& StylePropertyName,
		INT StyleIndex, UBOOL bChanged);

	DECLARE_ABSTRACT_CLASS(UUIObject, UUIScreenObject, 0, Engine)

protected:
	virtual void InitializeWidgetComponents();
	virtual FString GetDefaultDataStoreBindingMarkup(const FString& BindingName) const;

private:
	void InitializeWidgetID();
	void UpdateWidgetRenderTransform();
};

class UUIPrefab : public UUIObject
{
public:
	INT PrefabVersion;
	INT InternalPrefabVersion;
	UTexture2D* PrefabPreview;
	INT ModificationCounter;

	void Modify(UBOOL bAlwaysMarkDirty = TRUE) override;
	UBOOL AllowsWidgetOuterChange() const override { return FALSE; }

	DECLARE_CLASS(UUIPrefab, UUIObject, 0, Engine)
};

#endif
