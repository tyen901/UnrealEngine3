#include "EnginePrivate.h"
#include "UIScreenObject.h"

#if UE3_RETAIL_TD
static_assert(sizeof(FUIScreenValue_Bounds) == 0x1c);
static_assert(sizeof(FPlayerInteractionData) == 0x08);
static_assert(sizeof(FUIFocusPropagationData) == 0x14);
static_assert(sizeof(UUIScreenObject) == 0x160);
static_assert(offsetof(UUIScreenObject, Position) == 0x3c);
static_assert(offsetof(UUIScreenObject, Children) == 0x60);
static_assert(offsetof(UUIScreenObject, InitialState) == 0x78);
static_assert(offsetof(UUIScreenObject, StateStack) == 0x88);
static_assert(offsetof(UUIScreenObject, FocusControls) == 0x94);
static_assert(offsetof(UUIScreenObject, FocusPropagation) == 0xa0);
static_assert(offsetof(UUIScreenObject, PlayerInputMask) == 0xac);
static_assert(offsetof(UUIScreenObject, EventProvider) == 0xb4);
static_assert(offsetof(UUIScreenObject, FocusedCue) == 0xb8);
static_assert(offsetof(UUIScreenObject, __NotifyActiveSkinChanged__Delegate) == 0xe8);
static_assert(offsetof(UUIScreenObject, __OnPreRenderCallBack__Delegate) == 0x154);

IMPLEMENT_CLASS(UUIScreenObject)

const UUIScene* UUIScreenObject::GetScene() const
{
	return NULL;
}
UUIScene* UUIScreenObject::GetScene()
{
	return NULL;
}
#endif
