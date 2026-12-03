#include "Editor.h"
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
