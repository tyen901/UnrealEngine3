#pragma once

#if UE3_RETAIL_TD
#include "UIScreenObject.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class ULocalPlayer;
class UUILayerBase;
class UUISceneClient;
class UUIContextMenu;
class UUIToolTip;
class USceneDataStore;
class UTexture2D;

struct FUIDockingNode
{
	UUIObject* Widget;
	BYTE Face;
};

struct FInputEventSubscription
{
	FName KeyName;
	TArray<UUIScreenObject*> Subscribers;
};

class UUIScene : public UUIScreenObject
{
public:
	FName SceneTag;
	UUISceneClient* SceneClient;
	USceneDataStore* SceneData;
	ULocalPlayer* PlayerOwner;
	UUIToolTip* ActiveToolTip;
	UUIToolTip* StandardToolTip;
	UClass* DefaultToolTipClass;
	UUIContextMenu* ActiveContextMenu;
	UUIContextMenu* StandardContextMenu;
	UClass* DefaultContextMenuClass;
	TArrayNoInit<FUIDockingNode> DockingStack;
	TArrayNoInit<UUIObject*> RenderStack;
	TMap<FName, TArray<FInputEventSubscription>> InputSubscriptions;
	INT LastPlayerIndex;
	BITFIELD bUpdateDockingStack:1;
	BITFIELD bUpdateScenePositions:1;
	BITFIELD bUpdateNavigationLinks:1;
	BITFIELD bUpdatePrimitiveUsage:1;
	BITFIELD bRefreshWidgetStyles:1;
	BITFIELD bRefreshStringFormatting:1;
	BITFIELD bIssuedPreRenderCallback:1;
	BITFIELD bResolvingScenePositions:1;
	BITFIELD bUsesPrimitives:1;
	BITFIELD bDisplayCursor:1;
	BITFIELD bRenderParentScenes:1;
	BITFIELD bAlwaysRenderScene:1;
	BITFIELD bPauseGameWhileActive:1;
	BITFIELD bExemptFromAutoClose:1;
	BITFIELD bCloseOnLevelChange:1;
	BITFIELD bSaveSceneValuesOnClose:1;
	BITFIELD bEnableScenePostProcessing:1;
	BITFIELD bEnableSceneDepthTesting:1;
	BITFIELD bRequiresNetwork:1;
	BITFIELD bRequiresOnlineService:1;
	BITFIELD bMenuLevelRestoresScene:1;
	BITFIELD bFlushPlayerInput:1;
	BITFIELD bDisableWorldRendering:1;
	UTexture2D* ScenePreview;
	BYTE SceneInputMode;
	BYTE SceneRenderMode;
	FVector2D CurrentViewportSize;
	FName SceneOpenedCue;
	FName SceneClosedCue;
	UUILayerBase* SceneLayerRoot;
	FScriptDelegate __GetSceneInputMode__Delegate;
	FScriptDelegate __OnSceneActivated__Delegate;
	FScriptDelegate __OnSceneDeactivated__Delegate;
	FScriptDelegate __OnTopSceneChanged__Delegate;
	FScriptDelegate __ShouldModulateBackgroundAlpha__Delegate;

	void CreatePlayerData(INT PlayerIndex, ULocalPlayer* AddedPlayer) override;
	void RemovePlayerData(INT PlayerIndex, ULocalPlayer* RemovedPlayer) override;
	void InitializePlayerTracking() override;
	void NotifyRemovedChild(UUIScreenObject* WidgetOwner, UUIObject* OldChild,
		const TArray<UUIObject*>* ExclusionSet) override;
	void Initialize(UUIScene* InOwnerScene, UUIObject* InOwner) override;
	void PrepareForActivation();
	virtual void ActivateScene(UBOOL bInitialActivation);
	virtual void DeactivateScene();
	virtual void NotifyTopSceneChanged(UUIScene* NewTopScene);
	void LoadSceneDataValues();
	void SaveSceneDataValues(UBOOL bUnbindSubscribers);
	void UnbindSubscribers();
	UUIContextMenu* GetDefaultContextMenu();
	UUIContextMenu* GetActiveContextMenu() const;
	UBOOL SetActiveContextMenu(UUIContextMenu* ContextMenu, INT PlayerIndex);
	void RequestPrimitiveUpdate(UBOOL bInitializePrimitives, UBOOL bRecheckPrimitiveUsage) override;
	BYTE GetSceneInputMode();
	void TickSequence(FLOAT DeltaTime);
	void TickActiveToolTip(FLOAT DeltaTime);
	UUIToolTip* GetDefaultToolTip();
	UUIToolTip* GetActiveToolTip() const;
	UBOOL SetActiveToolTip(UUIToolTip* ToolTip);
	virtual AWorldInfo* GetWorldInfo();
	void SetSceneInputMode(BYTE NewInputMode);
	virtual void TickScene(FLOAT DeltaTime);
	virtual void UpdateScene();
	void IssuePreRenderCallback() override;
	void RefreshPrimitiveUsage();
	void RefreshSceneFormatting() override;
	void RefreshSceneStyles();
	void BuildDockingStack();
	void ResolveScenePositions();
	UBOOL InputChar(INT ControllerId, TCHAR Character);
	virtual UBOOL ShouldModulateBackgroundAlpha(FLOAT& AlphaModulationPercent);
	virtual void Render_Scene(FCanvas* Canvas);
	virtual void RenderSceneOverlays(FCanvas* Canvas);
	enum ESceneRenderMode
	{
		SPLITRENDER_Fullscreen = 0,
		SPLITRENDER_PlayerOwner = 1
	};

	void RequestSceneUpdate(UBOOL bDocking, UBOOL bPositions, UBOOL bNavigation, UBOOL bWidgetStyles) override;
	void RequestFormattingUpdate() override;
	void NotifyResolutionChanged(const FVector2D& OldSize, const FVector2D& NewSize) override;
	void InvalidatePositionDependencies(EUIWidgetFace Face) override;

	const UUIScene* GetScene() const override;
	UUIScene* GetScene() override;
	FName GetWidgetTag() const override;
	FString GetWidgetPathName() override;
	UBOOL IsSceneActive(UBOOL bTopmostScene) const;
	DECLARE_FUNCTION(execIsSceneActive);
	DECLARE_FUNCTION(execForceImmediateSceneUpdate);
	DECLARE_FUNCTION(execRebuildDockingStack);
	DECLARE_FUNCTION(execResolveScenePositions);
	DECLARE_FUNCTION(execLoadSceneDataValues);
	DECLARE_FUNCTION(execSaveSceneDataValues);
	DECLARE_FUNCTION(execUnbindSubscribers);
	DECLARE_FUNCTION(execResolveDataStore);
	DECLARE_FUNCTION(execGetPreviousScene);
	DECLARE_FUNCTION(execSetSceneInputMode);
	DECLARE_FUNCTION(execGetWorldInfo);
	DECLARE_FUNCTION(execGetDefaultToolTip);
	DECLARE_FUNCTION(execGetDefaultContextMenu);
	DECLARE_FUNCTION(execGetActiveToolTip);
	DECLARE_FUNCTION(execSetActiveToolTip);
	DECLARE_FUNCTION(execGetActiveContextMenu);
	DECLARE_FUNCTION(execSetActiveContextMenu);

	UUIDataStore* FindDataStore(FName DataStoreTag, ULocalPlayer* OwnerPlayer = NULL);
	USceneDataStore* GetSceneDataStore();
	UUIScene* GetParentScene(UBOOL bRestrictToSameOwner) const;
	DECLARE_FUNCTION(execGetSceneDataStore);

	UBOOL SubscribeInputEvent(FName KeyName, UUIScreenObject* Subscriber, INT PlayerIndex);
	UBOOL UnsubscribeInputEvent(FName KeyName, UUIScreenObject* Subscriber, INT PlayerIndex);
	FInputEventSubscription* FindInputEventSubscription(FName KeyName, INT PlayerIndex);
	virtual UBOOL InputKey(INT ControllerId, FName Key, EInputEvent Event, FLOAT AmountDepressed, UBOOL bGamepad);
	UBOOL InputAxis(INT ControllerId, FName Key, FLOAT Delta, FLOAT DeltaTime, UBOOL bGamepad);

	DECLARE_CLASS(UUIScene, UUIScreenObject, 0, Engine)

private:
	friend class UGameUISceneClient;
	UBOOL ResolveInputPlayer(INT ControllerId, EScreenInputMode& OutInputMode, INT& OutPlayerIndex);
	void DismissToolTipOnInput();
};
#endif
