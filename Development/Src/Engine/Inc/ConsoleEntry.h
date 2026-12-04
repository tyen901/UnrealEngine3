#pragma once

#if UE3_RETAIL_TD
#include "UIObject.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUILabel;
class UUIImage;
class UUIEditBox;

class UConsoleEntry : public UUIObject
{
public:
	UUILabel* ConsolePromptLabel;
	UUIImage* ConsolePromptBackground;
	UUIEditBox* InputBox;
	UUIImage* LowerConsoleBorder;
	UUIImage* UpperConsoleBorder;
	INT CursorPosition;
	BITFIELD bRenderCursor:1;

	void Initialize(UUIScene* InOwnerScene, UUIObject* InOwner) override;
	void PostRender_Widget(FCanvas* Canvas) override;

	DECLARE_CLASS(UConsoleEntry, UUIObject, 0, Engine)
	NO_DEFAULT_CONSTRUCTOR(UConsoleEntry)
};
#endif
