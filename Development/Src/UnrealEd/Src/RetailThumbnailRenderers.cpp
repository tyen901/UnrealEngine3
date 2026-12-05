#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "RetailThumbnailRenderers.h"
#include "EngineLensFlareClasses.h"
#include "EnginePrefabClasses.h"
#include "EnginePhysicsClasses.h"
#include "EngineSoundClasses.h"
#include "UnFracturedStaticMesh.h"
#include "UIScene.h"
#include "EngineParticleClasses.h"
#include "RetailThumbnailManager.h"
#include "Editor.h"
#include "RetailUnrealEdEngine.h"

#define IMPLEMENT_THUMBNAIL_RENDERER(Name, Size) \
	IMPLEMENT_CLASS(U##Name); \
	static_assert(sizeof(U##Name) == Size); \
	namespace UE3::RetailUnrealEd { UClass* StaticClass##Name() { return U##Name::StaticClass(); } }

IMPLEMENT_THUMBNAIL_RENDERER(ThumbnailRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(TextureThumbnailRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(LensFlareThumbnailRenderer,0x44)
static_assert(offsetof(ULensFlareThumbnailRenderer, NoImage) == 0x3c);
static_assert(offsetof(ULensFlareThumbnailRenderer, OutOfDate) == 0x40);
IMPLEMENT_THUMBNAIL_RENDERER(DefaultSizedThumbnailRenderer,0x44)
IMPLEMENT_THUMBNAIL_RENDERER(MaterialInstanceThumbnailRenderer,0x44)
IMPLEMENT_THUMBNAIL_RENDERER(MaterialInstanceLabelRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(IconThumbnailRenderer,0x4c)
IMPLEMENT_THUMBNAIL_RENDERER(ThumbnailLabelRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(GenericThumbnailLabelRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(AnimSetLabelRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(AnimTreeLabelRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(PostProcessLabelRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(SkeletalMeshLabelRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(ArchetypeThumbnailRenderer,0x4c)
IMPLEMENT_THUMBNAIL_RENDERER(FontThumbnailRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(TextureCubeThumbnailRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(PrefabThumbnailRenderer,0x4c)
IMPLEMENT_THUMBNAIL_RENDERER(UISceneThumbnailRenderer,0x4c)
IMPLEMENT_THUMBNAIL_RENDERER(PhysicsAssetLabelRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(SoundLabelRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(StaticMeshLabelRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(FracturedStaticMeshLabelRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(MemCountThumbnailLabelRenderer,0x40)
IMPLEMENT_THUMBNAIL_RENDERER(ParticleSystemThumbnailRenderer,0x44)
IMPLEMENT_THUMBNAIL_RENDERER(StaticMeshThumbnailRenderer,0x44)
IMPLEMENT_THUMBNAIL_RENDERER(SkeletalMeshThumbnailRenderer,0x44)
#undef IMPLEMENT_THUMBNAIL_RENDERER

void UTextureThumbnailRenderer::GetThumbnailSize(UObject* Object, EThumbnailPrimType, FLOAT Zoom, DWORD& Width, DWORD& Height)
{
	if (UTexture* Texture = Cast<UTexture>(Object))
	{
		Width = appTrunc(Zoom * (FLOAT)Texture->GetSurfaceWidth());
		Height = appTrunc(Zoom * (FLOAT)Texture->GetSurfaceHeight());
	}
	else
	{
		Width = Height = 0;
	}
}

void UTextureThumbnailRenderer::Draw(UObject* Object, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget*, FCanvas* Canvas, EThumbnailBackgroundType)
{
	if (UTexture* Texture = Cast<UTexture>(Object))
		DrawTile(Canvas, X, Y, Width, Height, 0.f, 0.f, 1.f, 1.f, FLinearColor::White, Texture->Resource, FALSE);
}

void ULensFlareThumbnailRenderer::GetThumbnailSize(UObject* Object, EThumbnailPrimType, FLOAT Zoom, DWORD& Width, DWORD& Height)
{
	const ULensFlare* LensFlare = Cast<ULensFlare>(Object);
	constexpr FLOAT LensFlareThumbnailSize = 512.0f;
	Width = Height = LensFlare && (LensFlare->ThumbnailImage || NoImage) ? appTrunc(LensFlareThumbnailSize * Zoom) : 0;
}

void ULensFlareThumbnailRenderer::Draw(UObject* Object, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget*, FCanvas* Canvas, EThumbnailBackgroundType)
{
	if (!GUnrealEd->GetThumbnailManager())
	{
		return;
	}

	if (const ULensFlare* LensFlare = Cast<ULensFlare>(Object))
	{
		if (LensFlare->ThumbnailImage)
		{
			DrawTile(Canvas, X, Y, Width, Height, 0.f, 0.f, 1.f, 1.f, FLinearColor::White,
				LensFlare->ThumbnailImage->Resource, FALSE);
			if (LensFlare->ThumbnailImageOutOfDate)
			{
				DrawTile(Canvas, X, Y, Width / 2, Height / 2, 0.f, 0.f, 1.f, 1.f, FLinearColor::White,
					OutOfDate->Resource, TRUE);
			}
		}
		else if (NoImage)
		{
			DrawTile(Canvas, X, Y, Width, Height, 0.f, 0.f, 1.f, 1.f, FLinearColor::White,
				NoImage->Resource, FALSE);
		}
	}
}

void UDefaultSizedThumbnailRenderer::GetThumbnailSize(UObject*, EThumbnailPrimType, FLOAT Zoom, DWORD& Width, DWORD& Height)
{
	Width = appTrunc(DefaultSizeX * Zoom);
	Height = appTrunc(DefaultSizeY * Zoom);
}

UTexture2D* UIconThumbnailRenderer::GetIcon()
{
	if (!Icon)
	{
		Icon = LoadObject<UTexture2D>(NULL, *IconName, NULL, LOAD_None, NULL);
		if (!Icon)
			Icon = GWorld->GetWorldInfo()->DefaultTexture;
	}
	return Icon;
}

void UIconThumbnailRenderer::GetThumbnailSize(UObject*, EThumbnailPrimType, FLOAT Zoom, DWORD& Width, DWORD& Height)
{
	UTexture2D* Texture = GetIcon();
	Width = appTrunc(Texture->SizeX * Zoom);
	Height = appTrunc(Texture->SizeY * Zoom);
}

void UIconThumbnailRenderer::Draw(UObject*, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget*, FCanvas* Canvas, EThumbnailBackgroundType)
{
	DrawTile(Canvas, X, Y, Width, Height, 0.f, 0.f, 1.f, 1.f, FLinearColor::White, GetIcon()->Resource, FALSE);
}

static constexpr INT LabelInset = 2;

namespace
{
void GetLabelListSize(const TArray<FString>& Labels, UFont* Font, FCanvas* Canvas, DWORD& Width, DWORD& Height)
{
	check(Canvas && Font);
	Width = 0;
	Height = LabelInset;
	for (INT Index = 0; Index < Labels.Num(); ++Index)
	{
		if (!Labels(Index).Len()) continue;
		INT XL, YL;
		StringSize(Font, XL, YL, *Labels(Index));
		Width = Max<DWORD>(Width, XL);
		Height += YL;
	}
}

}

void UThumbnailLabelRenderer::GetThumbnailLabelSize(UObject* Object,UFont* Font,FRenderTarget*,FCanvas* Canvas,DWORD& Width,DWORD& Height)
{
	TArray<FString> Labels;
	BuildLabelList(Object, Labels);
	GetLabelListSize(Labels, Font, Canvas, Width, Height);
}

void UThumbnailLabelRenderer::DrawThumbnailLabels(UObject* Object,UFont* Font,INT X,INT Y,FRenderTarget*,FCanvas* Canvas,const FColor&)
{
	TArray<FString> Labels;
	BuildLabelList(Object, Labels);
	check(Canvas && Font);
	if (!Labels.Num()) return;
	INT XL, YL;
	StringSize(Font, XL, YL, TEXT("X"));
	Y += LabelInset;
	for (INT Index = 0; Index < Labels.Num(); ++Index)
	{
		if (!Labels(Index).Len()) continue;
		DrawString(Canvas, X, Y, *Labels(Index), Font, FLinearColor::White);
		Y += YL;
	}
}

void UGenericThumbnailLabelRenderer::BuildLabelList(UObject* Object, TArray<FString>& Labels)
{
	Labels.AddItem(Object->GetName());
	Labels.AddItem(Object->GetDesc());
}

void UMaterialInstanceLabelRenderer::BuildLabelList(UObject* Object, TArray<FString>& Labels)
{
	Labels.AddItem(Object->GetName());
	UMaterialInterface* Interface = Cast<UMaterialInterface>(Object);
	if (!Interface)
		return;

	if (UMaterialInstance* Instance = Cast<UMaterialInstance>(Interface))
	{
		const FName ParentName = Instance->Parent ? Instance->Parent->GetFName() : FName(NAME_None);
		Labels.AddItem(FString::Printf(*LocalizeUnrealEd(TEXT("Parent_F")),
			*ParentName.ToString(), *ParentName.ToString()));
	}

	if (const FMaterialResource* Resource = Interface->GetMaterialResource())
	{
		TArray<FString> Descriptions;
		TArray<INT> InstructionCounts;
		Resource->GetRepresentativeInstructionCounts(Descriptions, InstructionCounts);
		if (InstructionCounts.Num())
			Labels.AddItem(FString::Printf(TEXT("%u instructions"), InstructionCounts(0)));
		Labels.AddItem(FString::Printf(TEXT("%u textures"), Resource->GetSamplerUsage()));
		const INT DependencyLength = Resource->GetMaxTextureDependencyLength();
		if (DependencyLength > 1)
			Labels.AddItem(FString::Printf(TEXT("M.T.D.L.: %u"), DependencyLength - 1));
	}
}

void UAnimSetLabelRenderer::BuildLabelList(UObject* Object, TArray<FString>& Labels)
{
	Labels.AddItem(Object->GetName());
	if (UAnimSet* Set = Cast<UAnimSet>(Object))
		Labels.AddItem(FString::Printf(TEXT("%d Sequences"), Set->Sequences.Num()));
}

void UAnimTreeLabelRenderer::BuildLabelList(UObject* Object, TArray<FString>& Labels)
{
	Labels.AddItem(Object->GetName());
	if (UAnimTree* Tree = Cast<UAnimTree>(Object))
	{
		TArray<UAnimNode*> Nodes;
		TArray<USkelControlBase*> Controls;
		Tree->GetNodes(Nodes, TRUE);
		Tree->GetSkelControls(Controls);
		Labels.AddItem(FString::Printf(TEXT("%d Nodes, %d Controls"), Nodes.Num(), Controls.Num()));
	}
}

void UPostProcessLabelRenderer::BuildLabelList(UObject* Object, TArray<FString>& Labels)
{
	Labels.AddItem(Object->GetName());
	if (UPostProcessChain* Chain = Cast<UPostProcessChain>(Object))
		Labels.AddItem(FString::Printf(TEXT("%d Nodes"), Chain->Effects.Num()));
}

void USkeletalMeshLabelRenderer::BuildLabelList(UObject* Object, TArray<FString>& Labels)
{
	Labels.AddItem(Object->GetName());
	USkeletalMesh* Mesh = Cast<USkeletalMesh>(Object);
	if (!Mesh || !Mesh->LODModels.Num()) return;
	FStaticLODModel& LOD = Mesh->LODModels(0);
	Labels.AddItem(FString::Printf(TEXT("%d Triangles, %d Bones"), LOD.GetTotalFaces(), Mesh->RefSkeleton.Num()));
	Labels.AddItem(FString::Printf(TEXT("%d Chunk%s, %d Section%s"),
		LOD.Chunks.Num(), LOD.Chunks.Num()>1 ? TEXT("s") : TEXT(""),
		LOD.Sections.Num(), LOD.Sections.Num()>1 ? TEXT("s") : TEXT("")));
}

UBOOL UArchetypeThumbnailRenderer::SupportsThumbnailRendering(UObject* Object, UBOOL bCheckObjectState)
{
	if (!Object)
		return FALSE;
	if (!bCheckObjectState)
		return TRUE;
	if (!Object->HasAnyFlags(RF_ArchetypeObject) || Object->IsAPrefabArchetype())
		return FALSE;
	for (UObject* Outer = Object->GetOuter(); Outer; Outer = Outer->GetOuter())
	{
		if (Outer->HasAnyFlags(RF_ArchetypeObject))
			return FALSE;
	}
	return TRUE;
}

void UFontThumbnailRenderer::GetThumbnailSize(UObject* Object, EThumbnailPrimType PrimType, FLOAT Zoom, DWORD& Width, DWORD& Height)
{
	UFont* Font = Cast<UFont>(Object);
	Super::GetThumbnailSize(Font && Font->Textures.Num() ? Font->Textures(0) : NULL, PrimType, Zoom, Width, Height);
}

void UFontThumbnailRenderer::Draw(UObject* Object, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget*, FCanvas* Canvas, EThumbnailBackgroundType)
{
	UFont* Font = Cast<UFont>(Object);
	if (Font && Font->Textures.Num() && Font->Textures(0))
		DrawTile(Canvas, X, Y, Width, Height, 0.f, 0.f, 1.f, 1.f, FLinearColor::White, Font->Textures(0)->Resource, TRUE);
}

namespace
{
const FIntPoint CubeThumbnailFaces[] =
{
	FIntPoint(2, 1), FIntPoint(0, 1), FIntPoint(1, 0),
	FIntPoint(1, 2), FIntPoint(1, 1), FIntPoint(3, 1)
};
constexpr DWORD CubeThumbnailColumns = 4;
constexpr DWORD CubeThumbnailRows = 3;
}

void UTextureCubeThumbnailRenderer::GetThumbnailSize(UObject* Object, EThumbnailPrimType, FLOAT Zoom, DWORD& Width, DWORD& Height)
{
	Width = Height = 0;
	if (UTextureCube* Cube = Cast<UTextureCube>(Object))
	{
		for (INT Face = 0; Face != ARRAY_COUNT(CubeThumbnailFaces); ++Face)
		{
			if (UTexture2D* Texture = Cube->GetFace(Face))
			{
				Super::GetThumbnailSize(Texture, TPT_Plane, Zoom, Width, Height);
				Width *= CubeThumbnailColumns;
				Height *= CubeThumbnailRows;
				return;
			}
		}
	}
}

void UTextureCubeThumbnailRenderer::Draw(UObject* Object, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget*, FCanvas* Canvas, EThumbnailBackgroundType)
{
	if (UTextureCube* Cube = Cast<UTextureCube>(Object))
	{
		const INT FaceWidth = Width / CubeThumbnailColumns;
		const INT FaceHeight = Height / CubeThumbnailRows;
		for (INT Face = 0; Face != ARRAY_COUNT(CubeThumbnailFaces); ++Face)
		{
			if (UTexture2D* Texture = Cube->GetFace(Face))
			{
				const FIntPoint& Offset = CubeThumbnailFaces[Face];
				Super::Draw(Texture, TPT_Plane, X + Offset.X * FaceWidth, Y + Offset.Y * FaceHeight,
					FaceWidth, FaceHeight, NULL, Canvas, TBT_None);
			}
		}
	}
}

void UPrefabThumbnailRenderer::Draw(UObject* Object, EThumbnailPrimType PrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget* Target, FCanvas* Canvas, EThumbnailBackgroundType Background)
{
	if (UPrefab* Prefab = Cast<UPrefab>(Object))
	{
		if (UTexture2D* Preview = Prefab->PrefabPreview)
			DrawTile(Canvas, X, Y, Width, Height, 0.f, 0.f, 1.f, 1.f, FLinearColor::White, Preview->Resource, FALSE);
		else
			Super::Draw(Object, PrimType, X, Y, Width, Height, Target, Canvas, Background);
	}
}

void UUISceneThumbnailRenderer::Draw(UObject* Object, EThumbnailPrimType PrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget* Target, FCanvas* Canvas, EThumbnailBackgroundType Background)
{
	if (UUIScene* Scene = Cast<UUIScene>(Object))
	{
		if (UTexture2D* Preview = Scene->ScenePreview)
			DrawTile(Canvas, X, Y, Width, Height, 0.f, 0.f, 1.f, 1.f, FLinearColor::White, Preview->Resource, FALSE);
		else
			Super::Draw(Object, PrimType, X, Y, Width, Height, Target, Canvas, Background);
	}
}

void UPhysicsAssetLabelRenderer::BuildLabelList(UObject* Object, TArray<FString>& Labels)
{
	Labels.AddItem(Object->GetName());
	if (const UPhysicsAsset* Asset = Cast<UPhysicsAsset>(Object))
		Labels.AddItem(FString::Printf(TEXT("%d Bodies, %d Constraints"), Asset->BodySetup.Num(), Asset->ConstraintSetup.Num()));
}

void USoundLabelRenderer::BuildLabelList(UObject* Object, TArray<FString>& Labels)
{
	Labels.AddItem(Object->GetName());
	if (USoundNodeWave* Wave = Cast<USoundNodeWave>(Object))
		Labels.AddItem(Wave->GetDesc());
	else if (USoundCue* Cue = Cast<USoundCue>(Object))
		Labels.AddItem(Cue->GetDesc());
}

void UStaticMeshLabelRenderer::BuildLabelList(UObject* Object, TArray<FString>& Labels)
{
	Labels.AddItem(Object->GetName());
	const UStaticMesh* Mesh = Cast<UStaticMesh>(Object);
	if (!Mesh)
		return;

	const INT LODCount = Mesh->LODModels.Num();
	if (LODCount == 1)
	{
		const FStaticMeshRenderData& LOD = Mesh->LODModels(0);
		Labels.AddItem(FString::Printf(TEXT("%d Tris, %d Verts"), LOD.IndexBuffer.Indices.Num() / 3, LOD.NumVertices));
	}
	else
	{
		Labels.AddItem(FString::Printf(TEXT("%d LODs"), LODCount));
		for (INT Index = 0; Index < LODCount; ++Index)
		{
			const FStaticMeshRenderData& LOD = Mesh->LODModels(Index);
			Labels.AddItem(FString::Printf(TEXT("LOD %d: %d Tris, %d Verts"), Index, LOD.IndexBuffer.Indices.Num() / 3, LOD.NumVertices));
		}
	}

	if (!Mesh->BodySetup)
		Labels.AddItem(TEXT("NO COLLISION MODEL!"));
	else if (Mesh->BodySetup->AggGeom.ConvexElems.Num() > 20)
		Labels.AddItem(FString::Printf(TEXT("%d COLLISION PRIMS!"), Mesh->BodySetup->AggGeom.ConvexElems.Num()));
}

void UFracturedStaticMeshLabelRenderer::BuildLabelList(UObject* Object, TArray<FString>& Labels)
{
	Super::BuildLabelList(Object, Labels);
	if (UFracturedStaticMesh* Mesh = Cast<UFracturedStaticMesh>(Object))
	{
		Labels.AddItem(FString::Printf(Mesh->GetCoreFragmentIndex() == INDEX_NONE ? TEXT("%d Fragments") :
			TEXT("%d Fragments - Has Core"), Mesh->GetNumFragments()));
	}
}

void UMemCountThumbnailLabelRenderer::BuildLabelList(UObject* Object, TArray<FString>& Labels)
{
	if (AggregatedLabelRenderer)
		AggregatedLabelRenderer->BuildLabelList(Object, Labels);
	else
		Labels.AddItem(Object->GetName());

	FLOAT Size = Object->GetResourceSize();
	if (Size > 0.f)
	{
		constexpr FLOAT BytesPerUnit = 1024.f;
		Size /= BytesPerUnit;
		const TCHAR* Unit = TEXT("KByte");
		if (Size > BytesPerUnit)
		{
			Size /= BytesPerUnit;
			Unit = TEXT("MByte");
		}
		Labels.AddItem(FString::Printf(TEXT("%.2f %s"), Size, Unit));
	}
}

void UMemCountThumbnailLabelRenderer::GetThumbnailLabelSize(UObject* Object, UFont* Font, FRenderTarget*, FCanvas* Canvas, DWORD& Width, DWORD& Height)
{
	TArray<FString> Labels;
	if (AggregatedLabelRenderer)
		AggregatedLabelRenderer->BuildLabelList(Object, Labels);
	else
		Labels.AddItem(Object->GetName());
	Labels.AddItem(TEXT("1024.102 M"));
	GetLabelListSize(Labels, Font, Canvas, Width, Height);
}

namespace
{
const FRotator ThumbnailLightOrientation(-8192, 8192, 0);
constexpr FLOAT ThumbnailSkyBrightness = 0.25f;
constexpr FLOAT ThumbnailLightBrightness = 1.f;
constexpr FLOAT ThumbnailHalfFOV = 75.f * static_cast<FLOAT>(PI) / 360.f;
constexpr FLOAT ParticleWarmupStep = 0.02f;
constexpr FLOAT ParticleThumbnailExtent = 1024.f;

FMatrix ToThumbnailView(const FMatrix& View)
{
	return View * FMatrix(FPlane(0, 0, 1, 0), FPlane(1, 0, 0, 0), FPlane(0, 1, 0, 0), FPlane(0, 0, 0, 1));
}

void DrawThumbnailScene(FPreviewScene& Scene, const UPostProcessChain* PostProcess, const FMatrix& View,
	INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget* Target, FCanvas* Canvas)
{
	FSceneViewFamilyContext Family(Target, Scene.GetScene(), (SHOW_DefaultEditor & ~SHOW_ViewMode_Mask) | SHOW_ViewMode_Lit,
		GWorld->GetTimeSeconds(), GWorld->GetDeltaSeconds(), GWorld->GetRealTimeSeconds());
	Family.Views.AddItem(new FSceneView(&Family, NULL, -1, NULL, NULL, NULL, PostProcess, NULL, NULL,
		X, Y, Width, Height, ToThumbnailView(View), FPerspectiveMatrix(ThumbnailHalfFOV, 1.f, 1.f, GNearClippingPlane),
		FLinearColor::Black, FLinearColor(0.f, 0.f, 0.f, 0.f), FLinearColor::White,
		TArray<FPrimitiveSceneInfo*>()));
	BeginRenderingViewFamily(Canvas, &Family);
}
}

void UMaterialInstanceThumbnailRenderer::Draw(UObject* Object, EThumbnailPrimType PrimType,
	INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget* Target, FCanvas* Canvas,
	EThumbnailBackgroundType Background)
{
	UMaterialInterface* Material = Cast<UMaterialInterface>(Object);
	if (!Material)
		return;

	UThumbnailManager* Manager = GUnrealEd->GetThumbnailManager();
	UStaticMesh* Mesh = NULL;
	FLOAT Zoom = 1.f;
	switch (PrimType)
	{
	case TPT_Sphere: Mesh = Manager->TexPropSphere; Zoom = 1.75f; break;
	case TPT_Cube: Mesh = Manager->TexPropCube; Zoom = 1.45f; break;
	case TPT_Plane: Mesh = Manager->TexPropPlane; Zoom = 2.f; break;
	case TPT_Cylinder: Mesh = Manager->TexPropCylinder; Zoom = 1.8f; break;
	default: return;
	}
	if (!Mesh)
		return;

	FPreviewScene Scene(ThumbnailLightOrientation, ThumbnailSkyBrightness, ThumbnailLightBrightness, FALSE, FALSE);
	if (Background != TBT_None && Manager->TexPropCube)
	{
		UMaterialInterface* BackMaterial = Manager->ThumbnailBackground;
		if (Background == TBT_SolidBackground && Manager->ThumbnailBackgroundSolidMatInst)
		{
			Manager->ThumbnailBackgroundSolidMatInst->SetVectorParameterValue(FName(TEXT("Color")), FLinearColor::Black);
			BackMaterial = Manager->ThumbnailBackgroundSolidMatInst;
		}
		if (BackMaterial)
		{
			if (!Manager->BackgroundComponent)
				Manager->BackgroundComponent = ConstructObject<UStaticMeshComponent>(UStaticMeshComponent::StaticClass());
			UStaticMeshComponent* Component = Manager->BackgroundComponent;
			Component->StaticMesh = Manager->TexPropCube;
			Component->Materials.Empty();
			Component->Materials.AddItem(BackMaterial);
			Component->CastShadow = FALSE;
			Scene.AddComponent(Component, FScaleMatrix(FVector(7.f)));
		}
	}

	if (!Manager->SMPreviewComponent)
		Manager->SMPreviewComponent = ConstructObject<UStaticMeshComponent>(UStaticMeshComponent::StaticClass());
	UStaticMeshComponent* Component = Manager->SMPreviewComponent;
	Component->StaticMesh = Mesh;
	Component->Materials.Empty();
	Component->Materials.AddItem(Material);
	Component->CastShadow = FALSE;
	const UBOOL bPlane = PrimType == TPT_Plane;
	const FMatrix Transform = bPlane ? FMatrix(FRotationMatrix(FRotator(0, 32767, 0))) :
		FMatrix(FTranslationMatrix(FVector(-100.f * (Zoom - 1.f), 0.f, 0.f)));
	Scene.AddComponent(Component, Transform);

	UMaterial* RootMaterial = Material->GetMaterial();
	const UBOOL bFog = RootMaterial && RootMaterial->bUsedWithFogVolumes;
	if (bFog)
	{
		Scene.GetScene()->RemoveFogVolume(Component);
		Scene.GetScene()->AddFogVolume(Component);
	}

	FMatrix Projection = FPerspectiveMatrix(ThumbnailHalfFOV, 1.f, 1.f, GNearClippingPlane);
	if (bPlane)
	{
		const FLOAT OrthoScale = Mesh->Bounds.BoxExtent.GetMax();
		Projection = FOrthoMatrix(OrthoScale, OrthoScale, 0.5f / HALF_WORLD_MAX, HALF_WORLD_MAX);
	}
	const FLinearColor Clear = RootMaterial && RootMaterial->BlendMode == BLEND_Modulate
		? FLinearColor::White : FLinearColor::Black;
	FSceneViewFamilyContext Family(Target, Scene.GetScene(), (SHOW_DefaultEditor & ~SHOW_ViewMode_Mask) | SHOW_ViewMode_Lit,
		GWorld->GetTimeSeconds(), GWorld->GetDeltaSeconds(), GWorld->GetRealTimeSeconds());
	Family.Views.AddItem(new FSceneView(&Family, NULL, -1, NULL, NULL, NULL, GEngine->ThumbnailMaterialPostProcess,
		NULL, NULL, X, Y, Width, Height, ToThumbnailView(FTranslationMatrix(FVector(350.f, 0.f, 0.f))),
		Projection, Clear, FLinearColor(0.f, 0.f, 0.f, 0.f), FLinearColor::White,
		TArray<FPrimitiveSceneInfo*>()));
	BeginRenderingViewFamily(Canvas, &Family);

	if (bFog)
		Scene.GetScene()->RemoveFogVolume(Component);
}

void UParticleSystemThumbnailRenderer::GetThumbnailSize(UObject* Object, EThumbnailPrimType, FLOAT Zoom, DWORD& Width, DWORD& Height)
{
	UParticleSystem* System = Cast<UParticleSystem>(Object);
	Width = Height = System && (System->bUseRealtimeThumbnail || System->ThumbnailImage || NoImage)
		? appTrunc(ParticleThumbnailExtent * Zoom) : 0;
}

void UParticleSystemThumbnailRenderer::Draw(UObject* Object, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height,
	FRenderTarget* Target, FCanvas* Canvas, EThumbnailBackgroundType)
{
	UThumbnailManager* Manager = GUnrealEd->GetThumbnailManager();
	UParticleSystem* System = Cast<UParticleSystem>(Object);
	if (!Manager || !System)
		return;

	if (System->bUseRealtimeThumbnail && Manager->bPSysRealTime)
	{
		FPreviewScene Scene(ThumbnailLightOrientation, ThumbnailSkyBrightness, ThumbnailLightBrightness, FALSE, FALSE);
		if (!System->PreviewComponent)
		{
			System->PreviewComponent = ConstructObject<UParticleSystemComponent>(UParticleSystemComponent::StaticClass());
			System->PreviewComponent->Template = System;
			System->PreviewComponent->LocalToWorld.SetIdentity();
		}
		UParticleSystemComponent* Component = System->PreviewComponent;
		Scene.AddComponent(Component, FMatrix::Identity);
		Component->InitializeSystem();
		Component->ActivateSystem(FALSE);
		if (Component->WarmupTime == 0.f)
		{
			Component->ResetBurstLists();
			for (FLOAT Elapsed = 0.f; Elapsed < System->ThumbnailWarmup; Elapsed += ParticleWarmupStep)
				Component->Tick(ParticleWarmupStep);
		}
		const FMatrix View = FTranslationMatrix(System->ThumbnailAngle.Vector() * System->ThumbnailDistance)
			* FInverseRotationMatrix(System->ThumbnailAngle);
		DrawThumbnailScene(Scene, GEngine->ThumbnailParticleSystemPostProcess, View, X, Y, Width, Height, Target, Canvas);
	}
	else if (System->ThumbnailImage)
	{
		DrawTile(Canvas, X, Y, Width, Height, 0.f, 0.f, 1.f, 1.f, FLinearColor::White, System->ThumbnailImage->Resource, FALSE);
		if (System->ThumbnailImageOutOfDate && OutOfDate)
			DrawTile(Canvas, X, Y, Width / 2, Height / 2, 0.f, 0.f, 1.f, 1.f, FLinearColor::White, OutOfDate->Resource, TRUE);
	}
	else if (NoImage)
	{
		DrawTile(Canvas, X, Y, Width, Height, 0.f, 0.f, 1.f, 1.f, FLinearColor::White, NoImage->Resource, FALSE);
	}
}

void USkeletalMeshThumbnailRenderer::Draw(UObject* Object, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height,
	FRenderTarget* Target, FCanvas* Canvas, EThumbnailBackgroundType)
{
	USkeletalMesh* Mesh = Cast<USkeletalMesh>(Object);
	if (!Mesh)
		return;

	FPreviewScene Scene(ThumbnailLightOrientation, ThumbnailSkyBrightness, ThumbnailLightBrightness, FALSE, FALSE);
	UThumbnailManager* Manager = GUnrealEd->GetThumbnailManager();
	if (!Manager->SKPreviewComponent)
		Manager->SKPreviewComponent = ConstructObject<USkeletalMeshComponent>(USkeletalMeshComponent::StaticClass());
	USkeletalMeshComponent* Component = Manager->SKPreviewComponent;
	Component->SkeletalMesh = Mesh;
	Component->Materials.Empty();
	Scene.AddComponent(Component, FMatrix::Identity);

	const FBoxSphereBounds& Bounds = Component->Bounds;
	const FLOAT Distance = Bounds.SphereRadius / ThumbnailHalfFOV;
	const UBOOL bSideView = Bounds.BoxExtent.X > Bounds.BoxExtent.Y;
	const FVector Offset = bSideView ? FVector(0.f, Distance, 0.f) : FVector(-Distance, 0.f, 0.f);
	const FMatrix View = FTranslationMatrix(Offset - Bounds.Origin) * FInverseRotationMatrix(FRotator(0, bSideView ? 16384 : 32768, 0));
	DrawThumbnailScene(Scene, GEngine->ThumbnailSkeletalMeshPostProcess, View, X, Y, Width, Height, Target, Canvas);
}

void UStaticMeshThumbnailRenderer::Draw(UObject* Object, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height,
	FRenderTarget* Target, FCanvas* Canvas, EThumbnailBackgroundType)
{
	UStaticMesh* Mesh = Cast<UStaticMesh>(Object);
	if (!Mesh)
		return;

	FPreviewScene Scene(ThumbnailLightOrientation, ThumbnailSkyBrightness, ThumbnailLightBrightness, FALSE, FALSE);
	UThumbnailManager* Manager = GUnrealEd->GetThumbnailManager();
	if (!Manager->SMPreviewComponent)
		Manager->SMPreviewComponent = ConstructObject<UStaticMeshComponent>(UStaticMeshComponent::StaticClass());
	UStaticMeshComponent* Component = Manager->SMPreviewComponent;
	Component->StaticMesh = Mesh;
	Component->Materials.Empty();
	const FMatrix MeshRotation = FRotationMatrix(FRotator(0, Mesh->ThumbnailAngle.Yaw, 0))
		* FRotationMatrix(FRotator(0, 0, Mesh->ThumbnailAngle.Pitch));
	Scene.AddComponent(Component, FTranslationMatrix(-Mesh->Bounds.Origin) * MeshRotation);

	const FLOAT Distance = Mesh->Bounds.SphereRadius / ThumbnailHalfFOV + Mesh->ThumbnailDistance;
	const FMatrix View = FTranslationMatrix(FVector(0.f, Distance, 0.f)) * FInverseRotationMatrix(FRotator(0, 16384, 0));
	DrawThumbnailScene(Scene, GEngine->ThumbnailSkeletalMeshPostProcess, View, X, Y, Width, Height, Target, Canvas);
}
