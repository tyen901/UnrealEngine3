#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "RetailThumbnailRenderers.h"
#include "EngineLensFlareClasses.h"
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
IMPLEMENT_THUMBNAIL_RENDERER(IconThumbnailRenderer,0x4c)
IMPLEMENT_THUMBNAIL_RENDERER(ThumbnailLabelRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(GenericThumbnailLabelRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(AnimSetLabelRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(AnimTreeLabelRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(PostProcessLabelRenderer,0x3c)
IMPLEMENT_THUMBNAIL_RENDERER(SkeletalMeshLabelRenderer,0x3c)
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

void UThumbnailLabelRenderer::GetThumbnailLabelSize(UObject* Object,UFont* Font,FRenderTarget*,FCanvas* Canvas,DWORD& Width,DWORD& Height)
{
	TArray<FString> Labels;
	BuildLabelList(Object, Labels);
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
