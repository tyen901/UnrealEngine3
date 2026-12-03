#include "EnginePrivate.h"

#if UE3_RETAIL_TD
#include "EngineAIClasses.h"
#include "EngineParticleClasses.h"
#include "EngineUtils.h"

extern UBOOL GScreenShotRequest;
extern FString GScreenShotName;
extern UBOOL GIsAllowingParticles;
extern UBOOL GIgnoreAllOcclusionQueries;
extern UBOOL GTickAndRenderUI;
UBOOL ExecRetailViewportStat(const TCHAR* Cmd);

namespace
{
	struct FShowCommand
	{
		const TCHAR* Name;
		EShowFlags Flag;
	};

	const FShowCommand ShowCommands[] =
	{
		{ TEXT("BOUNDS"), SHOW_Bounds },
		{ TEXT("BSP"), SHOW_BSP },
		{ TEXT("BSPSPLIT"), SHOW_BSPSplit },
		{ TEXT("CAMFRUSTUMS"), SHOW_CamFrustums },
		{ TEXT("COLLISION"), SHOW_Collision },
		{ TEXT("CONSTRAINTS"), SHOW_Constraints },
		{ TEXT("COVER"), SHOW_Cover },
		{ TEXT("DECALINFO"), SHOW_DecalInfo },
		{ TEXT("DECALS"), SHOW_Decals },
		{ TEXT("DYNAMICSHADOWS"), SHOW_DynamicShadows },
		{ TEXT("FOG"), SHOW_Fog },
		{ TEXT("FOLIAGE"), SHOW_Foliage },
		{ TEXT("HITPROXIES"), SHOW_HitProxies },
		{ TEXT("LENSFLARES"), SHOW_LensFlares },
		{ TEXT("LEVELCOLORATION"), SHOW_LevelColoration },
		{ TEXT("MESHEDGES"), SHOW_MeshEdges },
		{ TEXT("MISSINGCOLLISION"), SHOW_MissingCollision },
		{ TEXT("NAVNODES"), SHOW_NavigationNodes },
		{ TEXT("NONZEROEXTENT"), SHOW_CollisionNonZeroExtent },
		{ TEXT("PARTICLES"), SHOW_Particles },
		{ TEXT("PATHS"), SHOW_Paths },
		{ TEXT("PORTALS"), SHOW_Portals },
		{ TEXT("POSTPROCESS"), SHOW_PostProcess },
		{ TEXT("RIGIDBODY"), SHOW_CollisionRigidBody },
		{ TEXT("SCENECAPTURE"), SHOW_SceneCaptureUpdates },
		{ TEXT("SHADOWFRUSTUMS"), SHOW_ShadowFrustums },
		{ TEXT("SKELETALMESHES"), SHOW_SkeletalMeshes },
		{ TEXT("SKELMESHES"), SHOW_SkeletalMeshes },
		{ TEXT("SPEEDTREES"), SHOW_SpeedTrees },
		{ TEXT("SPRITES"), SHOW_Sprites },
		{ TEXT("STATICMESHES"), SHOW_StaticMeshes },
		{ TEXT("TERRAIN"), SHOW_Terrain },
		{ TEXT("TERRAINCOLLISION"), SHOW_TerrainCollision },
		{ TEXT("TERRAINPATCHES"), SHOW_TerrainPatches },
		{ TEXT("UNLITTRANSLUCENCY"), SHOW_UnlitTranslucency },
		{ TEXT("ZEROEXTENT"), SHOW_CollisionZeroExtent },
	};

	const EShowFlags EditorShowCommands =
		SHOW_LightRadius | SHOW_AudioRadius | SHOW_PropertyColoration |
		SHOW_Editor | SHOW_LargeVertices | SHOW_HitProxies | SHOW_NavigationNodes |
		SHOW_LightInfluences | SHOW_TerrainPatches | SHOW_ActorTags;

	void ShowNavigation(EShowFlags Flags)
	{
		const UBOOL bShowPaths = (Flags & SHOW_Paths) != 0;
		const UBOOL bShowCover = (Flags & SHOW_Cover) != 0;
		for (FActorIterator It; It; ++It)
		{
			if (ACoverLink* Link = Cast<ACoverLink>(*It))
			{
				UCoverMeshComponent* Mesh = NULL;
				for (INT Index = 0; Index < Link->Components.Num() && !Mesh; ++Index)
				{
					Mesh = Cast<UCoverMeshComponent>(Link->Components(Index));
				}
				const UBOOL bExisting = Mesh != NULL;
				if (!bExisting)
				{
					UClass* MeshClass = FindObject<UClass>(ANY_PACKAGE, *GEngine->DynamicCoverMeshComponentName);
					if (!MeshClass)
					{
						MeshClass = UCoverMeshComponent::StaticClass();
					}
					Mesh = ConstructObject<UCoverMeshComponent>(MeshClass, Link);
				}
				Mesh->SetHiddenGame(!(bShowPaths || bShowCover));
				if (!bExisting)
				{
					Link->AttachComponent(Mesh);
				}
			}
			else if (ANavigationPoint* Point = Cast<ANavigationPoint>(*It))
			{
				Point->TogglePathRendering(bShowPaths);
			}
		}
	}

	void ExecShow(const TCHAR* Cmd, FOutputDevice& Ar, EShowFlags& ShowFlags)
	{
		if (GWorld->GetNetMode() != NM_Standalone)
		{
			return;
		}
		const UGameEngine* GameEngine = Cast<UGameEngine>(GEngine);
		if (GameEngine && GameEngine->GPendingLevel)
		{
			return;
		}

		static UBOOL bDisplayBones = FALSE;
		static UBOOL bShowPrePhysBones = FALSE;
		const UBOOL bToggleBones = ParseCommand(&Cmd, TEXT("BONES"));
		const UBOOL bTogglePrePhys = !bToggleBones && ParseCommand(&Cmd, TEXT("PREPHYSBONES"));
		if (bToggleBones || bTogglePrePhys)
		{
			bDisplayBones ^= bToggleBones;
			bShowPrePhysBones ^= bTogglePrePhys;
			for (TObjectIterator<USkeletalMeshComponent> It; It; ++It)
			{
				if (It->GetScene() == GWorld->Scene)
				{
					It->bDisplayBones = bDisplayBones;
					It->bShowPrePhysBones = bShowPrePhysBones;
					It->BeginDeferredReattach();
				}
			}
			return;
		}

		for (const FShowCommand& Entry : ShowCommands)
		{
			if (ParseCommand(&Cmd, Entry.Name) && (GIsEditor || !(Entry.Flag & EditorShowCommands)))
			{
				ShowFlags ^= Entry.Flag;
				const EShowFlags CollisionFlags = SHOW_Collision_Any | SHOW_Collision;
				if (Entry.Flag & CollisionFlags)
				{
					ShowFlags &= ~(Entry.Flag ^ CollisionFlags);
					for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
					{
						if (It->HiddenGame && It->ShouldCollide() && It->GetScene() == GWorld->Scene)
						{
							It->SetHiddenGame(FALSE);
						}
					}
				}
				else if (Entry.Flag == SHOW_Paths || (GIsGame && Entry.Flag == SHOW_Cover))
				{
					ShowNavigation(ShowFlags);
				}
				return;
			}
		}

		for (const FShowCommand& Entry : ShowCommands)
		{
			Ar.Logf(TEXT("%s : %s"), Entry.Name, (ShowFlags & Entry.Flag) ? TEXT("TRUE") : TEXT("FALSE"));
		}
	}

	UBOOL CanChangeViewMode(UEngine* Engine)
	{
		for (FLocalPlayerIterator It(Engine); It; ++It)
		{
			if (It->Actor && It->Actor->CheatManager)
			{
				return TRUE;
			}
		}
		return FALSE;
	}

	void ChangeViewMode(const TCHAR* Cmd, EShowFlags& Flags)
	{
		const FShowCommand Modes[] =
		{
			{ TEXT("WIREFRAME"), SHOW_ViewMode_Wireframe },
			{ TEXT("BRUSHWIREFRAME"), SHOW_ViewMode_BrushWireframe },
			{ TEXT("UNLIT"), SHOW_ViewMode_Unlit },
			{ TEXT("LIGHTINGONLY"), SHOW_ViewMode_LightingOnly },
			{ TEXT("LIGHTCOMPLEXITY"), SHOW_ViewMode_LightComplexity },
			{ TEXT("SHADERCOMPLEXITY"), SHOW_ViewMode_ShaderComplexity },
			{ TEXT("TEXTUREDENSITY"), SHOW_ViewMode_TextureDensity }
		};
		for (const FShowCommand& Mode : Modes)
		{
			if (ParseCommand(&Cmd, Mode.Name))
			{
				Flags = (Flags & ~SHOW_ViewMode_Mask) | Mode.Flag;
				return;
			}
		}

		Flags = (Flags & ~SHOW_ViewMode_Mask) | SHOW_ViewMode_Lit;
	}

	void CycleViewMode(EShowFlags& Flags, UBOOL bNext)
	{
		const EShowFlags Modes[] =
		{
			SHOW_ViewMode_Lit,
			SHOW_ViewMode_LightingOnly,
			SHOW_ViewMode_LightComplexity,
			SHOW_ViewMode_Wireframe,
			SHOW_ViewMode_BrushWireframe,
			SHOW_ViewMode_Unlit,
			SHOW_ViewMode_TextureDensity
		};
		const EShowFlags Current = Flags & SHOW_ViewMode_Mask;
		INT NewMode = 0;
		for (INT Index = 0; Index < ARRAY_COUNT(Modes); ++Index)
		{
			if (Current == (Modes[Index] & SHOW_ViewMode_Mask))
			{
				NewMode = (Index + (bNext ? 1 : ARRAY_COUNT(Modes) - 1)) % ARRAY_COUNT(Modes);
				break;
			}
		}
		Flags = (Flags & ~SHOW_ViewMode_Mask) | Modes[NewMode];
	}
}

UBOOL UGameViewportClient::Exec(const TCHAR* Cmd, FOutputDevice& Ar)
{
	if (ParseCommand(&Cmd, TEXT("SHOW")))
	{
		ExecShow(Cmd, Ar, ShowFlags);
		return TRUE;
	}

	if (ParseCommand(&Cmd, TEXT("VIEWMODE")))
	{
		if (CanChangeViewMode(GetOuterUEngine()))
		{
			ChangeViewMode(Cmd, ShowFlags);
		}
		return TRUE;
	}

	const UBOOL bNextViewMode = ParseCommand(&Cmd, TEXT("NEXTVIEWMODE"));
	if (bNextViewMode || ParseCommand(&Cmd, TEXT("PREVVIEWMODE")))
	{
		if (CanChangeViewMode(GetOuterUEngine()))
		{
			CycleViewMode(ShowFlags, bNextViewMode);
		}
		return TRUE;
	}

	if (ParseCommand(&Cmd, TEXT("STAT")) && ExecRetailViewportStat(Cmd))
	{
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("DUMPDYNAMICSHADOWSTATS")))
	{
		GWorld->bDumpDynamicShadowStats = TRUE;
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("PRECACHE")))
	{
		Precache();
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("SETRES")))
	{
		if (Viewport)
		{
			const INT Width = appAtoi(Cmd);
			const TCHAR* HeightText = appStrchr(Cmd, TEXT('x'));
			if (!HeightText)
			{
				HeightText = appStrchr(Cmd, TEXT('X'));
			}
			const INT Height = HeightText ? appAtoi(HeightText + 1) : 0;
			UBOOL bFullscreen = Viewport->IsFullscreen();
			if (appStrchr(Cmd, TEXT('w')) || appStrchr(Cmd, TEXT('W')))
			{
				bFullscreen = FALSE;
			}
			else if (appStrchr(Cmd, TEXT('f')) || appStrchr(Cmd, TEXT('F')))
			{
				bFullscreen = TRUE;
			}
			if (Width && Height)
			{
				ViewportFrame->Resize(Width, Height, bFullscreen);
			}
		}
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("TILEDSHOT")))
	{
		GIsTiledScreenshot = TRUE;
		GScreenshotResolutionMultiplier = Clamp<INT>(appAtoi(Cmd), 2, 128);
		const TCHAR* Margin = appStrchr(Cmd, TEXT(' '));
		GScreenshotMargin = Margin ? Clamp<INT>(appAtoi(Margin), 0, 320) : 64;
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("SHOT")) || ParseCommand(&Cmd, TEXT("SCREENSHOT")))
	{
		if (Viewport)
		{
			GScreenShotRequest = TRUE;
		}
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("BUGSCREENSHOT")))
	{
		if (Viewport)
		{
			GScreenShotRequest = TRUE;
			GScreenShotName = FString::Printf(TEXT("BugItCL%i-%s"), GBuiltFromChangeList, Cmd);
		}
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("KILLPARTICLES")))
	{
		if (!GIsEditor)
		{
			for (TObjectIterator<UParticleSystemComponent> It; It; ++It)
			{
				It->DeactivateSystem();
				It->KillParticlesForced();
			}
			GIsAllowingParticles = FALSE;
		}
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("FORCESKELLOD")))
	{
		INT ForceLod = 0;
		if (Parse(Cmd, TEXT("LOD="), ForceLod))
		{
			++ForceLod;
		}
		for (TObjectIterator<USkeletalMeshComponent> It; It; ++It)
		{
			if (It->GetScene() == GWorld->Scene && !It->IsTemplate())
			{
				It->ForcedLodModel = ForceLod;
			}
		}
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("TOGGLEOCCLUSION")))
	{
		GIgnoreAllOcclusionQueries = !GIgnoreAllOcclusionQueries;
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("TOGGLEUI")))
	{
		GTickAndRenderUI = !GTickAndRenderUI;
		return TRUE;
	}

	return GWorld->Exec(Cmd, Ar) || ScriptConsoleExec(Cmd, Ar, NULL) || GEngine->Exec(Cmd, Ar);
}
#endif
