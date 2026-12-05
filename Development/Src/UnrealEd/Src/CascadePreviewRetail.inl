#include "RetailEditorFrame.h"
#include "Cascade.h"

namespace
{
const DOUBLE ResetInterval = 0.5;
}

FCascadePreviewViewportClient::FCascadePreviewViewportClient(WxCascade* InCascade)
	: FloorComponent(NULL)
	, Cascade(InCascade)
	, ResetTime(0.0)
{
	const UCascadeOptions& Options = *Cascade->EditorOptions;
	UParticleSystem& System = *Cascade->PartSys;

	DrawHelper.bDrawGrid = Options.bShowGrid;
	DrawHelper.bDrawPivot = FALSE;
	DrawHelper.bDrawWorldBox = FALSE;
	DrawHelper.bDrawKillZ = FALSE;
	DrawHelper.GridColorHi = Options.GridColor_Hi;
	DrawHelper.GridColorLo = Options.GridColor_Low;
	DrawHelper.PerspectiveGridSize = Options.GridPerspectiveSize;
	DrawHelper.DepthPriorityGroup = SDPG_World;

	const FString& FloorPath = System.FloorMesh.Len() ? System.FloorMesh : Options.FloorMesh;
	if (FloorPath.Len())
	{
		if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(NULL, *FloorPath, NULL, LOAD_NoWarn, NULL))
		{
			FloorComponent = ConstructObject<UStaticMeshComponent>(UStaticMeshComponent::StaticClass());
			FloorComponent->StaticMesh = Mesh;
			FloorComponent->HiddenEditor = !Options.bShowFloor;
			FloorComponent->HiddenGame = !Options.bShowFloor;
			FloorComponent->Translation = System.FloorPosition;
			FloorComponent->Rotation = System.FloorRotation;
			FloorComponent->Scale = System.FloorScale;
			FloorComponent->Scale3D = System.FloorScale3D;
			PreviewScene.AddComponent(FloorComponent, FMatrix::Identity);
		}
	}

	PartSysComp = ConstructObject<UCascadeParticleSystemComponent>(UCascadeParticleSystemComponent::StaticClass());
	PartSysComp->CascadePreviewViewportPtr = this;
	PreviewScene.AddComponent(PartSysComp, FMatrix::Identity);
	PartSysComp->SetTemplate(&System);
	PartSysComp->SetEditorLODLevel(System.EditorLODSetting);
	PartSysComp->ActivateSystem();

	PreviewComponent = ConstructObject<UCascadePreviewComponent>(UCascadePreviewComponent::StaticClass());
	PreviewComponent->CascadePtr = Cascade;
	PreviewScene.AddComponent(PreviewComponent, FMatrix::Identity);

	ViewportType = LVT_Perspective;
	ShowFlags = SHOW_DefaultEditor;
	ShowFlags &= ~SHOW_ViewMode_Mask;
	ShowFlags |= System.bLit ? SHOW_ViewMode_Lit : SHOW_ViewMode_Unlit;
	if (!Options.bShowGrid)
	{
		ShowFlags &= ~SHOW_Grid;
	}
	SetRealtime(TRUE);
	ViewRotation = System.ThumbnailAngle;
	PreviewDistance = System.ThumbnailDistance;
	ViewLocation = -ViewRotation.Vector() * PreviewDistance;
	SetViewLocationForOrbiting(FVector(0.f, 0.f, 0.f));
}

FCascadePreviewViewportClient::~FCascadePreviewViewportClient()
{
	PreviewComponent->CascadePtr = NULL;
	PartSysComp->CascadePreviewViewportPtr = NULL;
}

FLinearColor FCascadePreviewViewportClient::GetBackgroundColor()
{
	return FLinearColor(Cascade->EditorOptions->BackgroundColor);
}

void FCascadePreviewViewportClient::Draw(FViewport* View, FCanvas* Canvas)
{
	FEditorLevelViewportClient::Draw(View, Canvas);
	const UCascadeOptions& Options = *Cascade->EditorOptions;
	const UBOOL Labels[] = { Options.bShowParticleCounts, Options.bShowParticleTimes, Options.bShowParticleDistance };
	INT Row = 5;
	if (Labels[0] || Labels[1] || Labels[2])
	{
		for (INT Index = 0; Index < PartSysComp->EmitterInstances.Num(); ++Index)
		{
			const FParticleEmitterInstance* Instance = PartSysComp->EmitterInstances(Index);
			if (Instance && Instance->SpriteTemplate)
			{
				FString Info = Instance->SpriteTemplate->GetEmitterName().ToString();
				if (Labels[0]) { Info += FString::Printf(TEXT("  %d"), Instance->ActiveParticles); }
				if (Labels[1]) { Info += FString::Printf(TEXT("  %.2f"), Instance->EmitterTime); }
				if (Labels[2]) { Info += FString::Printf(TEXT("  %.2f"), ViewLocation.Size()); }
				DrawString(Canvas, 5, Row, *Info, GEngine->SmallFont, FColor(255, 255, 255));
				Row += appCeil(GEngine->SmallFont->GetMaxCharHeight());
			}
		}
	}
}

void FCascadePreviewViewportClient::Draw(const FSceneView* View, FPrimitiveDrawInterface* PDI)
{
	DrawHelper.Draw(View, PDI);
	PreviewComponent->Render(View, PDI);
}

UBOOL FCascadePreviewViewportClient::InputKey(FViewport* View, INT, FName Key,
	EInputEvent Event, FLOAT, UBOOL)
{
	View->ShowCursor(!View->HasMouseCapture());
	View->LockMouseToWindow(View->HasMouseCapture());
	if (Event == IE_Pressed && Key == KEY_SpaceBar && Cascade->EditorOptions->bUseSpaceBarReset)
	{
		Restart();
		return TRUE;
	}
	return TRUE;
}

UBOOL FCascadePreviewViewportClient::InputAxis(FViewport* View, INT, FName Key, FLOAT Delta, FLOAT, UBOOL)
{
	if (Key != KEY_MouseX && Key != KEY_MouseY)
	{
		return FALSE;
	}
	const FLOAT DragX = Key == KEY_MouseX ? Delta : 0.f;
	const FLOAT DragY = Key == KEY_MouseY ? Delta : 0.f;
	if (View->KeyState(KEY_L))
	{
		const FLOAT LightRotSpeed = 40.f;
		FRotator Light = PreviewScene.GetLightDirection();
		Light.Yaw -= DragX * LightRotSpeed;
		Light.Pitch -= DragY * LightRotSpeed;
		PreviewScene.SetLightDirection(Light);
	}
	else
	{
		const UBOOL Left = View->KeyState(KEY_LeftMouseButton);
		const UBOOL Right = View->KeyState(KEY_RightMouseButton);
		if (Left != Right)
		{
			const FLOAT OrbitSpeed = 20.f;
			ViewRotation.Yaw += DragX * OrbitSpeed;
			ViewRotation.Pitch += DragY * OrbitSpeed;
			ViewRotation.Clamp();
		}
		else if (Left && Right)
		{
			PreviewDistance = Clamp(PreviewDistance + DragY, 0.f, 100000.f);
		}
		ViewLocation = -ViewRotation.Vector() * PreviewDistance;
	}
	View->Invalidate();
	return TRUE;
}

void FCascadePreviewViewportClient::TickPreview(FLOAT DeltaTime)
{
	PartSysComp->Tick(DeltaTime);
	if (PartSysComp->HasCompleted())
	{
		const DOUBLE Now = appSeconds();
		if (ResetTime == 0.0)
		{
			ResetTime = Now + ResetInterval;
		}
		else if (Now >= ResetTime)
		{
			Restart();
		}
	}
	else
	{
		ResetTime = 0.0;
	}
}

void FCascadePreviewViewportClient::Restart()
{
	ResetTime = 0.0;
	PartSysComp->ResetParticles(TRUE);
	PartSysComp->SetEditorLODLevel(Cascade->PartSys->EditorLODSetting);
	PartSysComp->ActivateSystem();
}

void UCascadePreviewComponent::Render(const FSceneView* View, FPrimitiveDrawInterface* PDI)
{
	if (!CascadePtr)
	{
		return;
	}
	UCascadeParticleSystemComponent& Component = *CascadePtr->PreviewVC->PartSysComp;
	for (INT Index = 0; Index < Component.EmitterInstances.Num(); ++Index)
	{
		FParticleEmitterInstance* Instance = Component.EmitterInstances(Index);
		if (Instance && Instance->SpriteTemplate)
		{
			UParticleLODLevel* LODLevel = Instance->SpriteTemplate->GetCurrentLODLevel(Instance);
			if (LODLevel)
			{
				for (INT ModuleIndex = 0; ModuleIndex < LODLevel->Modules.Num(); ++ModuleIndex)
				{
					UParticleModule* Module = LODLevel->Modules(ModuleIndex);
					if (Module && Module->bSupported3DDrawMode && Module->b3DDrawMode)
					{
						Module->Render3DPreview(Instance, View, PDI);
					}
				}
			}
		}
	}
}
