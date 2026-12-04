#pragma once

#if UE3_RETAIL_TD
#include "UILabel.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIToolTip : public UUILabel
{
public:
	BITFIELD bPendingPositionUpdate:1;
	BITFIELD bResolveToolTipPosition:1;
	BITFIELD bFollowCursor:1;
	BITFIELD bAutoHideOnInput:1;
	FLOAT SecondsActive;
	FScriptDelegate __ActivateToolTip__Delegate;
	FScriptDelegate __DeactivateToolTip__Delegate;
	FScriptDelegate __CanShowToolTip__Delegate;

	UUIToolTip* ActivateToolTip(UUIToolTip* Sender);
	virtual void SetToolTipBinding(const FUIDataStoreBinding& Binding);
	virtual void TickToolTip(FLOAT DeltaTime);
	UBOOL DeactivateToolTip();
	UUIToolTip* BeginTracking();
	UBOOL EndTracking();
	void UpdateToolTipPosition();
	void ResolveOverlayPosition();
	DECLARE_FUNCTION(execEndTracking);
	DECLARE_FUNCTION(execBeginTracking);
	DECLARE_FUNCTION(execUpdateToolTipPosition);

	DECLARE_CLASS(UUIToolTip, UUILabel, CLASS_HasComponents | CLASS_HasInstancedProps, Engine)

private:
	FLOAT GetToolTipLeft();
	FLOAT GetToolTipTop();
	FLOAT GetToolTipTopAboveCursor();
	FLOAT GetToolTipTopBelowCursor();
};
#endif
