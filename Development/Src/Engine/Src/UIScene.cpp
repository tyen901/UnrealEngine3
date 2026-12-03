#include "EnginePrivate.h"
#include "UIScene.h"

#if UE3_RETAIL_TD
static_assert(sizeof(FUIDockingNode) == 0x08);
static_assert(sizeof(UUIScene) == 0x248);
static_assert(offsetof(UUIScene, PlayerOwner) == 0x170);
static_assert(offsetof(UUIScene, InputSubscriptions) == 0x1a4);
static_assert(offsetof(UUIScene, LastPlayerIndex) == 0x1e0);
static_assert(offsetof(UUIScene, SceneInputMode) == 0x1ec);

IMPLEMENT_CLASS(UUIScene)

const UUIScene* UUIScene::GetScene() const
{
	return this;
}

UUIScene* UUIScene::GetScene()
{
	return this;
}
#endif
