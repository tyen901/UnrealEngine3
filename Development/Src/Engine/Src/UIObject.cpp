#include "EnginePrivate.h"
#include "UIObject.h"
#include "UIScene.h"

#if UE3_RETAIL_TD
static_assert(sizeof(FUIStyleReference) == 0x20);
static_assert(sizeof(FUINavigationData) == 0x24);
static_assert(sizeof(FUIDockingSet) == 0x38);
static_assert(sizeof(FUIRotation) == 0x70);
static_assert(sizeof(FUIDataStoreBinding) == 0x30);
static_assert(sizeof(UUIObject) == 0x3e0);
static_assert(offsetof(UUIObject, OwnerScene) == 0x17c);
static_assert(offsetof(UUIObject, ToolTip) + offsetof(FUIDataStoreBinding, MarkupString) == 0x2bc);
static_assert(offsetof(UUIObject, ContextMenuData) + offsetof(FUIDataStoreBinding, MarkupString) == 0x2ec);
static_assert(offsetof(UUIObject, AnimStack) == 0x320);
static_assert(offsetof(UUIObject, StyleSubscribers) == 0x32c);

IMPLEMENT_CLASS(UUIObject)

UUIScreenObject* UUIObject::GetParent()
{
	if (Owner)
	{
		return Owner;
	}
	return OwnerScene;
}

UBOOL UUIObject::CanAcceptFocus(INT PlayerIndex)
{
	const INT PRIVATE_NotFocusable = 0x04;
	return !(PrivateFlags & PRIVATE_NotFocusable) && Super::CanAcceptFocus(PlayerIndex);
}

const UUIScene* UUIObject::GetScene() const
{
	return OwnerScene;
}

UUIScene* UUIObject::GetScene()
{
	return OwnerScene;
}
#endif
