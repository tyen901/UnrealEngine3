#pragma once

#include "UIString.h"

class UUIPreviewString : public UUIString
{
public:
	UUIState* CurrentMenuState;
	FVector2D PreviewViewportSize;

	void SetCurrentMenuState(UUIState* State);
	UUIState* GetCurrentMenuState() const override;
	UBOOL GetViewportSize(FVector2D& OutSize) const override;

	DECLARE_BASE_CLASS(UUIPreviewString, UUIString, CLASS_Transient, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UUIPreviewString)
	DECLARE_INTRINSIC_CONSTRUCTOR(UUIPreviewString)
	enum { IsIntrinsic = 0 };
};
