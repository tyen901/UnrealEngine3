#pragma once

#if UE3_RETAIL_TD
#include "UIList.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIContextMenu;

struct FContextMenuItem
{
	UUIContextMenu* OwnerMenu;
	FContextMenuItem* ParentItem;
	BYTE ItemType;
	FStringNoInit ItemText;
	INT ItemId;
};

class UUIContextMenu : public UUIList
{
public:
	UUIObject* InvokingWidget;
	TArrayNoInit<FContextMenuItem> MenuItems;
	BITFIELD bResolvePosition:1;

	void RequestSceneUpdate(UBOOL bDocking, UBOOL bPositions, UBOOL bNavigation, UBOOL bWidgetStyles) override;
	UBOOL IsActiveContextMenu() const;
	UBOOL Open(INT PlayerIndex);
	UBOOL Close(INT PlayerIndex);
	virtual void ResolveContextMenuPosition();
	void SubmitSelection(INT PlayerIndex) override;
	UBOOL ProcessInputKey(const FSubscribedInputEventParameters& EventParms) override;
	DECLARE_FUNCTION(execIsActiveContextMenu);
	DECLARE_FUNCTION(execClose);
	DECLARE_FUNCTION(execOpen);

protected:
	UBOOL LoseFocus(UUIObject* Child, INT PlayerIndex) override;

public:
	DECLARE_CLASS(UUIContextMenu, UUIList, CLASS_HasComponents | CLASS_HasInstancedProps, Engine)
};
#endif
