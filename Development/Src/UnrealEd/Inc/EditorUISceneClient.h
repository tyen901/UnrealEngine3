#pragma once

#include "EngineUserInterfaceClasses.h"

class FCanvasScene;
class UUISceneManager;
class WxUIEditor;

class UEditorUISceneClient : public UUISceneClient
{
public:
	UUIScene* Scene;
	UUISceneManager* SceneManager;
	WxUIEditor* SceneWindow;
	FCanvasScene* ClientCanvasScene;
	BITFIELD bIsUIPrimitiveSceneInitialized : 1;

	DECLARE_BASE_CLASS(UEditorUISceneClient, UUISceneClient, CLASS_Transient, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UEditorUISceneClient)
	DECLARE_INTRINSIC_CONSTRUCTOR(UEditorUISceneClient)
	enum { IsIntrinsic = 0 };

	void FinishDestroy() override;
	UBOOL ChangeActiveSkin(UUISkin* Skin) override;
	void NotifyActiveSkinChanged() override;
	void SetMousePosition(INT X, INT Y) override;
	UBOOL IsSceneInitialized(const UUIScene* InScene) const override;
	UBOOL IsUIActive(DWORD Flags) const override;
	UBOOL OpenScene(UUIScene* InScene, ULocalPlayer* SceneOwner, UUIScene** OpenedScene) override;
	UBOOL CloseScene(UUIScene* InScene) override;
	void Render(FCanvas* Canvas) override;
	void UpdateCanvasToScreen() override;
	UBOOL GetViewportSize(const UUIScene* InScene, FVector2D& OutSize) const override;
	UBOOL GetViewportOffset(const UUIScene* InScene, FVector2D& OutOffset) const override;
	void RequestPrimitiveReinitialization(UUIScene* InScene) override;
	void Send(ECallbackEventType Event, FViewport* Viewport, UINT Data) override;
	void Send(ECallbackEventType Event, UObject* Object) override;

private:
	void ReleaseScenePrimitives();
};
