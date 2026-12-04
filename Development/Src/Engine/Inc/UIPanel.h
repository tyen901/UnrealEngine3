#pragma once

#if UE3_RETAIL_TD
#include "UITabControl.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIPanel : public UUIContainer
{
public:
	UUIComp_DrawImage* BackgroundImageComponent;
	BITFIELD bEnforceClipping : 1;

	void Render_Widget(FCanvas* Canvas) override;
	void Render_Children(FCanvas* Canvas) override;

#if WITH_EDITOR
	void PreEditChange(FEditPropertyChain& PropertyAboutToChange) override;
	void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
#endif

	DECLARE_CLASS(UUIPanel, UUIContainer, CLASS_HasComponents | CLASS_HasInstancedProps, Engine)

protected:
	void InitializeWidgetComponents() override;
};
#endif
