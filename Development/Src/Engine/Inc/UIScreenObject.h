#pragma once

#if UE3_RETAIL_TD
#include "EngineUserInterfaceClasses.h"
#include "UIScreenValueExtent.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIComp_Event;
class UUIEvent;
class UUIObject;
class UUIScene;
class UUIState;

enum EUIWidgetFace : BYTE
{
	UIFACE_Left,
	UIFACE_Top,
	UIFACE_Right,
	UIFACE_Bottom,
	UIFACE_MAX
};

enum EPositionEvalType : BYTE
{
	EVALPOS_None,
	EVALPOS_PixelViewport,
	EVALPOS_PixelScene,
	EVALPOS_PixelOwner,
	EVALPOS_PercentageViewport,
	EVALPOS_PercentageOwner,
	EVALPOS_PercentageScene,
	EVALPOS_MAX
};

enum EUIAspectRatioConstraint : BYTE
{
	UIASPECTRATIO_AdjustNone,
	UIASPECTRATIO_AdjustWidth,
	UIASPECTRATIO_AdjustHeight,
	UIASPECTRATIO_MAX
};

struct FUIScreenValue_Bounds
{
	FLOAT Value[UIFACE_MAX];
	EPositionEvalType ScaleType[UIFACE_MAX];
	BYTE bInvalidated[UIFACE_MAX];
	EUIAspectRatioConstraint AspectRatioMode;

	void SetValue(EUIWidgetFace Face, FLOAT NewValue, EPositionEvalType NewScale);
};

struct FPlayerInteractionData
{
	UUIObject* FocusedControl;
	UUIObject* LastFocusedControl;
};

struct FUIFocusPropagationData
{
	UUIObject* FirstFocusTarget;
	UUIObject* LastFocusTarget;
	UUIObject* NextFocusTarget;
	UUIObject* PrevFocusTarget;
	BITFIELD bPendingReceiveFocus:1;
	SCRIPT_ALIGN;
};

class UUIScreenObject : public UUIRoot
{
public:
	FUIScreenValue_Bounds Position;
	FLOAT ZDepth;
	BITFIELD bHidden:1;
	BITFIELD bInitialized:1;
	BITFIELD bNeverFocus:1;
	BITFIELD bSupports3DPrimitives:1;
	TArrayNoInit<UUIObject*> Children;
	TArrayNoInit<UClass*> DefaultStates;
	UClass* InitialState;
	TArrayNoInit<UUIState*> InactiveStates;
	TArrayNoInit<UUIState*> StateStack;
	TArrayNoInit<FPlayerInteractionData> FocusControls;
	TArrayNoInit<FUIFocusPropagationData> FocusPropagation;
	BYTE PlayerInputMask;
	FLOAT Opacity;
	UUIComp_Event* EventProvider;
	FName FocusedCue;
	FName MouseEnterCue;
	FName NavigateUpCue;
	FName NavigateDownCue;
	FName NavigateLeftCue;
	FName NavigateRightCue;
	FScriptDelegate __NotifyActiveSkinChanged__Delegate;
	FScriptDelegate __OnRawInputKey__Delegate;
	FScriptDelegate __OnRawInputAxis__Delegate;
	FScriptDelegate __OnProcessInputKey__Delegate;
	FScriptDelegate __OnProcessInputAxis__Delegate;
	FScriptDelegate __NotifyPositionChanged__Delegate;
	FScriptDelegate __NotifyResolutionChanged__Delegate;
	FScriptDelegate __NotifyActiveStateChanged__Delegate;
	FScriptDelegate __NotifyVisibilityChanged__Delegate;
	FScriptDelegate __OnPreRenderCallBack__Delegate;

	virtual void CreatePlayerData(INT PlayerIndex, ULocalPlayer* AddedPlayer);
	virtual void RemovePlayerData(INT PlayerIndex, ULocalPlayer* RemovedPlayer);
	virtual void PreInitialize();
	virtual void Initialize(UUIScene* InOwnerScene, UUIObject* InOwner);
	void eventPostInitialize();
	virtual void Created(UUIScreenObject* CreatorContainer);
	UUIObject* CreateWidget(UUIScreenObject* WidgetOwner, UClass* WidgetClass,
		UObject* WidgetArchetype = NULL, FName WidgetName = NAME_None);
	DECLARE_FUNCTION(execCreateWidget);
	virtual INT InsertChild(UUIObject* NewChild, INT InsertIndex = INDEX_NONE, UBOOL bRenameExisting = FALSE);
	DECLARE_FUNCTION(execInsertChild);
	UBOOL RemoveChild(UUIObject* ExistingChild, TArray<UUIObject*>* ExclusionSet = NULL);
	TArray<UUIObject*> RemoveChildren(const TArray<UUIObject*>& ChildrenToRemove);
	UBOOL ReplaceChild(UUIObject* ExistingChild, UUIObject* NewChild);
	void GetDockedWidgets(TArray<UUIObject*>& OutWidgets, EUIWidgetFace SourceFace, EUIWidgetFace TargetFace);
	virtual void NotifyRemovedChild(UUIScreenObject* WidgetOwner, UUIObject* OldChild,
		const TArray<UUIObject*>* ExclusionSet);
	DECLARE_FUNCTION(execRemoveChild);
	DECLARE_FUNCTION(execRemoveChildren);
	DECLARE_FUNCTION(execReplaceChild);
	DECLARE_FUNCTION(execGetDockedWidgets);
	virtual void InitializeDefaultStates();
	virtual void EnsureDefaultStates();
	UBOOL IsAPrefabArchetype(UObject** OwnerPrefab = NULL) const override;
	UBOOL IsInPrefabInstance() const override;
	virtual void NotifyResolutionChanged(const FVector2D& OldSize, const FVector2D& NewSize);
	void NotifyResolutionChangedDelegate(const FVector2D& OldSize, const FVector2D& NewSize);
	virtual void InvalidatePositionDependencies(EUIWidgetFace Face);
	void InvalidatePosition(EUIWidgetFace Face);
	UBOOL IsPositionCurrent(EUIWidgetFace Face, const UUIObject* Widget = NULL) const;
	FLOAT GetPosition(EUIWidgetFace Face, EPositionEvalType OutputType, UBOOL bZeroOrigin,
		UBOOL bIgnoreDockPadding);
	FVector GetPositionVector(UBOOL bIncludeParentPosition);
	FLOAT GetPositionInViewport(EUIWidgetFace Face);
	FLOAT GetPositionInScene(EUIWidgetFace Face);
	FLOAT GetPositionInOwner(EUIWidgetFace Face);
	void SetPositionScaleType(EUIWidgetFace Face, EPositionEvalType Scale);
	void SetPositionFromScale(EUIWidgetFace Face, FLOAT NewValue, EPositionEvalType InputScale,
		UBOOL bIgnoreViewportOrigin = FALSE);
	FVector Project(const FVector& CanvasPosition);
	FVector DeProject(const FVector& PixelPosition);
	FVector4 CanvasToScreen(const FVector& CanvasPosition);
	FVector4 PixelToScreen(const FVector2D& PixelPosition);
	FVector ScreenToCanvas(const FVector4& ScreenPosition);
	FVector PixelToCanvas(const FVector2D& PixelPosition);
	FMatrix GetCanvasToScreen();
	FMatrix GetInverseCanvasToScreen();
	UBOOL GetViewportOffset(FVector2D& OutOffset);
	FLOAT GetViewportScale();
	UBOOL GetViewportOrigin(FVector2D& OutOrigin);
	UBOOL GetViewportSize(FVector2D& OutSize);
	FVector2D ScreenToPixel(const FVector4& ScreenPosition);
	FLOAT GetViewportHeight() const;
	FLOAT GetViewportWidth() const;
	FLOAT GetResolutionScale(UFont* Font) const;
	void NotifyPositionChanged();
	FLOAT GetBounds(EUIOrientation Orientation, EPositionEvalType OutputType, UBOOL bIgnoreDockPadding);
	virtual void RebuildNavigationLinks();
	virtual void RebuildKeyboardNavigation();
	virtual UBOOL SetEnabled(UBOOL bEnabled, INT PlayerIndex);
	virtual UBOOL ConditionalPropagateEnabledState(INT PlayerIndex, UBOOL bForce);
	UBOOL IsFocused(INT PlayerIndex) const;
	UBOOL IsActive(INT PlayerIndex) const;
	UBOOL IsPressed(INT PlayerIndex) const;
	virtual UBOOL IsHoldingCtrl(INT ControllerId);
	virtual UBOOL IsHoldingAlt(INT ControllerId);
	virtual UBOOL IsHoldingShift(INT ControllerId);
	static UBOOL PlayUISound(FName SoundCueName, INT PlayerIndex);
	UBOOL IsEnabled(INT PlayerIndex, UBOOL bCheckParents);
	virtual UBOOL CanAcceptFocus(INT PlayerIndex);
	virtual UBOOL SetFocus(UUIScreenObject* Sender, INT PlayerIndex);
	virtual UBOOL SetFocusToChild(UUIObject* Child, INT PlayerIndex);
	virtual UBOOL KillFocus(UUIScreenObject* Sender, INT PlayerIndex);
	UBOOL CanPropagateFocusFor(const UUIObject* Child) const;
	virtual void RequestSceneUpdate(UBOOL bDocking, UBOOL bPositions, UBOOL bNavigation, UBOOL bWidgetStyles);
	virtual void RequestFormattingUpdate();
	virtual void RequestPrimitiveUpdate(UBOOL bInitializePrimitives, UBOOL bRecheckPrimitiveUsage);
	virtual void NotifyActiveSkinChanged();
	virtual void Render_Children(FCanvas* Canvas);
	virtual void InitializeScenePrimitives(FSceneInterface* PrimitiveScene);
	virtual void PreRenderScenePrimitives(FSceneInterface* PrimitiveScene);
	virtual void IssuePreRenderCallback();
	virtual void RefreshSceneFormatting() {}
	void Render_Child(FCanvas* Canvas, UUIObject& Child);

	virtual UUIScreenObject* GetParent();
	virtual const UUIScene* GetScene() const;
	virtual UUIScene* GetScene();

	virtual FName GetWidgetTag() const;
	virtual FString GetWidgetPathName();

	bool IsInitialized() const { return bInitialized != FALSE; }
	bool IsNeverFocused() const { return bNeverFocus != FALSE; }
	UBOOL AcceptsPlayerInput(INT PlayerIndex) const;
	void GetSupportedPlayerIndexes(TArray<INT>& OutIndexes) const;
	virtual UBOOL ProcessInputChar(INT PlayerIndex, TCHAR Character);
	UBOOL ProcessInput(const FInputEventParameters& EventParms);
	virtual UBOOL ProcessStateInput(const FInputEventParameters& EventParms);
	virtual UBOOL ProcessInputKey(const FSubscribedInputEventParameters& EventParms);
	virtual UBOOL ProcessInputAxis(const FSubscribedInputEventParameters& EventParms);
	virtual UBOOL FocusFirstControl(UUIScreenObject* Sender, INT PlayerIndex);
	virtual UBOOL FocusLastControl(UUIScreenObject* Sender, INT PlayerIndex);
	virtual UBOOL NextControl(UUIScreenObject* Sender, INT PlayerIndex);
	virtual UBOOL PrevControl(UUIScreenObject* Sender, INT PlayerIndex);
	virtual UBOOL NavigateFocus(UUIScreenObject* Sender, EUIWidgetFace Direction, INT PlayerIndex);
	UBOOL ResolveInputAlias(const FInputEventParameters& EventParms, FName& InputAliasName) const;
	class ULocalPlayer* GetPlayerOwner(INT PlayerIndex);
	INT GetBestPlayerIndex() const;
	UUIObject* FindChild(FName WidgetName, UBOOL bRecurse) const;
	UUIObject* FindChildUsingID(const FGuid& WidgetID, UBOOL bRecurse) const;
	INT FindChildIndex(FName WidgetName) const;
	UBOOL ContainsChild(const UUIObject* Child, UBOOL bRecurse) const;
	UBOOL ContainsChildOfClass(UClass* SearchClass, UBOOL bRecurse) const;
	TArray<UUIObject*> GetChildren(UBOOL bRecurse, const TArray<UUIObject*>* ExclusionSet) const;
	INT GetObjectCount() const;
	void FindEventsOfClass(UClass* EventClass, TArray<UUIEvent*>& OutEvents,
		UUIState* LimitScope, UBOOL bExactClass) const;
	void ActivateEventByClass(INT PlayerIndex, UClass* EventClass, UObject* EventActivator,
		UBOOL bActivateImmediately, const TArray<INT>* IndicesToActivate,
		TArray<UUIEvent*>* OutActivatedEvents);
	UUIState* GetCurrentState(INT PlayerIndex) const;
	virtual UBOOL ActivateState(UUIState* State, INT PlayerIndex);
	virtual UBOOL DeactivateState(UUIState* State, INT PlayerIndex);
	UBOOL ActivateStateByClass(UClass* StateClass, INT PlayerIndex, UUIState** OutState = NULL);
	UBOOL DeactivateStateByClass(UClass* StateClass, INT PlayerIndex, UUIState** OutState = NULL);
	UUIState* FindActiveState(UClass* StateClass, INT PlayerIndex) const;
	void NotifyStateChange(INT PlayerIndex, UUIState* NewState, UUIState* PreviousState);
	UBOOL HasActiveStateOfClass(UClass* StateClass, INT PlayerIndex, INT* StateIndex) const;
	UUIObject* GetFocusedControl(UBOOL bRecurse, INT PlayerIndex) const;
	UUIObject* GetLastFocusedControl(UBOOL bRecurse, INT PlayerIndex) const;
	void OverrideLastFocusedControl(INT PlayerIndex, UUIObject* ChildToFocus);

	DECLARE_FUNCTION(execSetPosition);
	DECLARE_FUNCTION(execGetPosition);
	DECLARE_FUNCTION(execGetBounds);
	DECLARE_FUNCTION(execGetPositionVector);
	DECLARE_FUNCTION(execRebuildNavigationLinks);
	DECLARE_FUNCTION(execProject);
	DECLARE_FUNCTION(execCreatePlayerData);
	DECLARE_FUNCTION(execRemovePlayerData);
	DECLARE_FUNCTION(execInitializePlayerTracking);
	DECLARE_FUNCTION(execPlayUISound);
	DECLARE_FUNCTION(execInitialize);
	DECLARE_FUNCTION(execRequestFormattingUpdate);
	DECLARE_FUNCTION(execRequestPrimitiveReview);
	DECLARE_FUNCTION(execConditionalPropagateEnabledState);
	DECLARE_FUNCTION(execIsHoldingCtrl);
	DECLARE_FUNCTION(execIsHoldingAlt);
	DECLARE_FUNCTION(execIsHoldingShift);
	DECLARE_FUNCTION(execCanPropagateFocusFor);
	DECLARE_FUNCTION(execSetFocusToChild);
	DECLARE_FUNCTION(execNavigateFocus);
	DECLARE_FUNCTION(execIsEnabled);
	DECLARE_FUNCTION(execGetSupportedPlayerCount);
	DECLARE_FUNCTION(execGetWidgetPathName);
	DECLARE_FUNCTION(execFocusFirstControl);
	DECLARE_FUNCTION(execFocusLastControl);
	DECLARE_FUNCTION(execNextControl);
	DECLARE_FUNCTION(execPrevControl);
	DECLARE_FUNCTION(execSetFocus);
	DECLARE_FUNCTION(execKillFocus);
	DECLARE_FUNCTION(execIsFocused);
	DECLARE_FUNCTION(execIsActive);
	DECLARE_FUNCTION(execIsPressed);
	DECLARE_FUNCTION(execDeProject);
	DECLARE_FUNCTION(execCanvasToScreen);
	DECLARE_FUNCTION(execPixelToScreen);
	DECLARE_FUNCTION(execScreenToCanvas);
	DECLARE_FUNCTION(execPixelToCanvas);
	DECLARE_FUNCTION(execGetCanvasToScreen);
	DECLARE_FUNCTION(execGetInverseCanvasToScreen);
	DECLARE_FUNCTION(execGetViewportOffset);
	DECLARE_FUNCTION(execGetViewportOrigin);
	DECLARE_FUNCTION(execGetViewportScale);
	DECLARE_FUNCTION(execGetViewportSize);
	DECLARE_FUNCTION(execGetViewportWidth);
	DECLARE_FUNCTION(execGetViewportHeight);
	DECLARE_FUNCTION(execGetAspectRatioAutoScaleFactor);
	DECLARE_FUNCTION(execScreenToPixel);
	DECLARE_FUNCTION(execIsInitialized);
	DECLARE_FUNCTION(execIsNeverFocused);
	DECLARE_FUNCTION(execAcceptsPlayerInput);
	DECLARE_FUNCTION(execGetPlayerOwner);
	DECLARE_FUNCTION(execGetBestPlayerIndex);
	DECLARE_FUNCTION(execFindChild);
	DECLARE_FUNCTION(execFindChildUsingID);
	DECLARE_FUNCTION(execFindChildIndex);
	DECLARE_FUNCTION(execContainsChild);
	DECLARE_FUNCTION(execContainsChildOfClass);
	DECLARE_FUNCTION(execGetChildren);
	DECLARE_FUNCTION(execGetObjectCount);
	DECLARE_FUNCTION(execFindEventsOfClass);
	DECLARE_FUNCTION(execActivateEventByClass);
	DECLARE_FUNCTION(execGetCurrentState);
	DECLARE_FUNCTION(execHasActiveStateOfClass);
	DECLARE_FUNCTION(execDeactivateStateByClass);
	DECLARE_FUNCTION(execActivateStateByClass);
	DECLARE_FUNCTION(execActivateState);
	DECLARE_FUNCTION(execDeactivateState);
	DECLARE_FUNCTION(execSetEnabled);
	DECLARE_FUNCTION(execCanAcceptFocus);
	DECLARE_FUNCTION(execRequestSceneUpdate);
	DECLARE_FUNCTION(execGetActivePlayerCount);
	DECLARE_FUNCTION(execGetFocusedControl);
	DECLARE_FUNCTION(execGetLastFocusedControl);
	DECLARE_FUNCTION(execOverrideLastFocusedControl);

	DECLARE_ABSTRACT_CLASS(UUIScreenObject, UUIRoot, 0, Engine)

protected:
	void RenderChildren(FCanvas* Canvas, UBOOL bCullTransparentChildren);
	virtual UBOOL GainFocus(UUIObject* Child, INT PlayerIndex);
	virtual UBOOL LoseFocus(UUIObject* Child, INT PlayerIndex);
	virtual void NotifyAddedChild(UUIScreenObject* WidgetOwner, UUIObject* NewChild);
	UBOOL PropagateEnabledStateToChildren(INT PlayerIndex);
	INT GetSupportedPlayerCount() const;
	void NotifyChildrenResolutionChanged(const FVector2D& OldSize, const FVector2D& NewSize);
	virtual void InitializePlayerTracking();

private:
	UBOOL SupportsState(UClass* StateClass) const;
	void SetFocusedControl(UUIObject* Child, INT PlayerIndex);
	UUIState* CreateState(UUIState* StateTemplate);
	void ActivateInitialState(INT PlayerIndex);

	void PropagateEventByClass(INT PlayerIndex, UClass* EventClass, UObject* EventActivator,
		UBOOL bActivateImmediately, const TArray<INT>* IndicesToActivate,
		TArray<UUIEvent*>* OutActivatedEvents);

	void AppendChildren(TArray<UUIObject*>& OutChildren, UBOOL bRecurse,
		const TArray<UUIObject*>* ExclusionSet) const;

	UUIObject* GetFocusControl(UBOOL bRecurse, INT PlayerIndex,
		UUIObject* FPlayerInteractionData::*FocusField) const;
};
#endif
