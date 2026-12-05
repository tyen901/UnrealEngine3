#pragma once

#include "TrackableWindow.h"
#include "DockingParent.h"
#include "PreviewScene.h"
#include "UnEdComponents.h"
#include "EngineParticleClasses.h"
#include "RetailEditorOptions.h"

class WxCascade;
class WxPropertyWindow;
class FCascadePreviewViewportClient;

#pragma pack(push, 4)
class UCascadePreviewComponent : public UPrimitiveComponent
{
	DECLARE_BASE_CLASS(UCascadePreviewComponent,UPrimitiveComponent,0,CASTCLASS_None,UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UCascadePreviewComponent)
	enum { IsIntrinsic = 0 };
	DECLARE_INTRINSIC_CONSTRUCTOR(UCascadePreviewComponent)

	WxCascade* CascadePtr;
	void Render(const FSceneView* View, FPrimitiveDrawInterface* PDI);
};

class UCascadeParticleSystemComponent : public UParticleSystemComponent
{
	DECLARE_BASE_CLASS(UCascadeParticleSystemComponent,UParticleSystemComponent,0,CASTCLASS_None,UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UCascadeParticleSystemComponent)
	enum { IsIntrinsic = 0 };
	DECLARE_INTRINSIC_CONSTRUCTOR(UCascadeParticleSystemComponent)

	FCascadePreviewViewportClient* CascadePreviewViewportPtr;
	UBOOL SingleLineCheck(FCheckResult& Hit, AActor* SourceActor, const FVector& End, const FVector& Start,
		DWORD TraceFlags, const FVector& Extent) override;
};
#pragma pack(pop)

class WxCascadeViewport : public wxWindow
{
public:
	WxCascadeViewport(wxWindow* Parent, FViewportClient* InClient);
	~WxCascadeViewport();

	void Close();

	FViewport* Viewport;

private:
	void OnSize(wxSizeEvent& Event);
	DECLARE_EVENT_TABLE()
};

class FCascadePreviewViewportClient : public FEditorLevelViewportClient
{
public:
	explicit FCascadePreviewViewportClient(WxCascade* InCascade);
	~FCascadePreviewViewportClient();

	FSceneInterface* GetScene() override { return PreviewScene.GetScene(); }
	FLinearColor GetBackgroundColor() override;
	void Draw(FViewport* View, FCanvas* Canvas) override;
	void Draw(const FSceneView* View, FPrimitiveDrawInterface* PDI) override;
	UBOOL InputKey(FViewport* View, INT ControllerId, FName Key, EInputEvent Event, FLOAT AmountDepressed, UBOOL bGamepad) override;

	UBOOL InputAxis(FViewport* View, INT ControllerId, FName Key, FLOAT Delta, FLOAT DeltaTime, UBOOL bGamepad) override;

	void TickPreview(FLOAT DeltaTime);
	void Restart();

	FPreviewScene PreviewScene;
	FEditorCommonDrawHelper DrawHelper;
	UStaticMeshComponent* FloorComponent;
	UCascadeParticleSystemComponent* PartSysComp;
	UCascadePreviewComponent* PreviewComponent;

private:
	WxCascade* Cascade;
	DOUBLE ResetTime;
	FLOAT PreviewDistance;
};

class FCascadeEmitterEdViewportClient : public FViewportClient
{
public:
	explicit FCascadeEmitterEdViewportClient(WxCascade* InCascade) : Cascade(InCascade) {}
	void Draw(FViewport* Viewport, FCanvas* Canvas) override;
	UBOOL InputKey(FViewport* Viewport, INT ControllerId, FName Key, EInputEvent Event, FLOAT AmountDepressed, UBOOL bGamepad) override;

private:
	WxCascade* Cascade;
};

class WxCascade : public WxTrackableFrame, public FNotifyHook, public FSerializableObject, public FDockingParent, public FTickableObject
{
public:
	WxCascade(wxWindow* InParent, wxWindowID InID, UParticleSystem* InPartSys);
	~WxCascade();

	void Serialize(FArchive& Ar) override;
	void Tick(FLOAT DeltaTime) override;
	UBOOL IsTickable() const override { return TRUE; }
	UBOOL IsTickableWhenPaused() const override { return TRUE; }
	UBOOL IsTickableInEditor() const override { return TRUE; }
	void OnSelected() override { Raise(); }
	const TCHAR* GetDockingParentName() const override { return TEXT("CascadeEditor"); }
	const INT GetDockingParentVersion() const override { return 0; }

	void Select(UParticleEmitter* Emitter, UParticleModule* Module);
	void NotifyPreChange(void* Src, UProperty* PropertyAboutToChange) override;
	void NotifyPostChange(void* Src, UProperty* PropertyThatChanged) override;

	UParticleSystem* PartSys;
	UCascadeOptions* EditorOptions;
	FCascadePreviewViewportClient* PreviewVC;
	UParticleEmitter* SelectedEmitter = NULL;
	UParticleModule* SelectedModule = NULL;

private:
	WxPropertyWindow* PropertyWindow = NULL;
	WxCascadeViewport* PreviewWindow = NULL;
	WxCascadeViewport* EmitterWindow = NULL;
	FCascadeEmitterEdViewportClient* EmitterVC = NULL;
};
