#include "EnginePrivate.h"
#include "RetailThumbnailRenderers.h"
#include "RetailThumbnailManager.h"

static_assert(sizeof(FThumbnailRenderingInfo) == 0x40);
static_assert(sizeof(UThumbnailManager) == 0xc8);
static_assert(offsetof(UThumbnailManager, RenderableThumbnailTypes) == 0x3c);
static_assert(offsetof(UThumbnailManager, NotSupported) == 0x60);
static_assert(offsetof(UThumbnailManager, ThumbnailBackgroundSolidMatInst) == 0xc4);

void UThumbnailManager::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	bMapNeedsUpdate = TRUE;
}

void UThumbnailManager::FinishDestroy()
{
	if (RenderInfoMap)
	{
		RenderInfoMap->Empty();
		delete RenderInfoMap;
	}
	if (ArchetypeRenderInfoMap)
	{
		delete ArchetypeRenderInfoMap;
		ArchetypeRenderInfoMap = NULL;
	}
	Super::FinishDestroy();
}


IMPLEMENT_CLASS(UThumbnailManager);
namespace UE3::RetailUnrealEd
{
UClass* StaticClassThumbnailManager() { return UThumbnailManager::StaticClass(); }
}

void UThumbnailManager::Initialize()
{
	if (bIsInitialized) return;

	auto InitializeRenderTypes = [](TArray<FThumbnailRenderingInfo>& Types, FClassToRenderInfoMap*& Map)
	{
		if (!Map) Map = new FClassToRenderInfoMap;
		for (INT Index = 0; Index < Types.Num(); ++Index)
		{
			FThumbnailRenderingInfo& Info = Types(Index);
			if (Info.ClassNeedingThumbnailName.Len())
				Info.ClassNeedingThumbnail = LoadObject<UClass>(NULL, *Info.ClassNeedingThumbnailName, NULL, LOAD_None, NULL);
			if (Info.RendererClassName.Len())
			{
				if (UClass* Class = LoadObject<UClass>(NULL, *Info.RendererClassName, NULL, LOAD_None, NULL))
				{
					Info.Renderer = ConstructObject<UThumbnailRenderer>(Class);
					if (Class->IsChildOf(UIconThumbnailRenderer::StaticClass()))
						static_cast<UIconThumbnailRenderer*>(Info.Renderer)->IconName = Info.IconName;
				}
			}
			if (Info.LabelRendererClassName.Len())
			{
				if (UClass* Class = LoadObject<UClass>(NULL, *Info.LabelRendererClassName, NULL, LOAD_None, NULL))
					Info.LabelRenderer = ConstructObject<UThumbnailLabelRenderer>(Class);
			}
			if (Info.Renderer) Map->Set(Info.ClassNeedingThumbnail, &Info);
		}
	};
	InitializeRenderTypes(RenderableThumbnailTypes, RenderInfoMap);
	InitializeRenderTypes(ArchetypeRenderableThumbnailTypes, ArchetypeRenderInfoMap);
	bIsInitialized = TRUE;
}
