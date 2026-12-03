#pragma once

#if UE3_RETAIL_TD

class UUIScreenObject;

enum EUIOrientation : BYTE
{
	UIORIENT_Horizontal,
	UIORIENT_Vertical,
	UIORIENT_MAX
};

enum EUIExtentEvalType : BYTE
{
	UIEXTENTEVAL_Pixels,
	UIEXTENTEVAL_PercentSelf,
	UIEXTENTEVAL_PercentOwner,
	UIEXTENTEVAL_PercentScene,
	UIEXTENTEVAL_PercentViewport,
	UIEXTENTEVAL_MAX
};

struct FUIScreenValue_Extent
{
	FLOAT Value;
	EUIExtentEvalType ScaleType;
	EUIOrientation Orientation;

	FLOAT GetValue(UUIScreenObject* Owner, EUIExtentEvalType OutputType = UIEXTENTEVAL_Pixels) const;

private:
	FLOAT GetScale(UUIScreenObject* Owner, EUIExtentEvalType Type) const;
};

#endif
