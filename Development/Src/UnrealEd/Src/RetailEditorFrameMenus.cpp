#include "XWindow.h"
#include "Editor.h"
#include "RetailEditorFrameMenus.h"
#include "RetailEditorResourceIds.h"

using namespace UE3::RetailUnrealEd;

namespace
{
struct FAutosaveInterval
{
	EResourceId Id;
	INT Minutes;
	const ANSICHAR* Label;
};

constexpr FAutosaveInterval AutosaveIntervals[] =
{
	{ IDM_AUTOSAVE_001, 1, "AutoSaveInterval1" },
	{ IDM_AUTOSAVE_002, 5, "AutoSaveInterval2" },
	{ IDM_AUTOSAVE_003, 10, "AutoSaveInterval3" },
	{ IDM_AUTOSAVE_004, 15, "AutoSaveInterval4" },
	{ IDM_AUTOSAVE_005, 30, "AutoSaveInterval5" }
};

struct FMenuEntry
{
	EResourceId Id;
	const ANSICHAR* Label;
};

template <size_t Count>
void AppendChecks(wxMenu& Menu, const FMenuEntry (&Entries)[Count])
{
	for (const FMenuEntry& Entry : Entries)
	{
		Menu.AppendCheckItem(Entry.Id, *LocalizeUnrealEd(Entry.Label));
	}
}
}

WxDragGridMenu::WxDragGridMenu()
{
	AppendCheckItem(IDM_DRAG_GRID_TOGGLE, *LocalizeUnrealEd("UseDragGrid"), *LocalizeUnrealEd("ToolTip_138"));
	AppendSeparator();
	static constexpr FMenuEntry Sizes[] =
	{
		{ IDM_DRAG_GRID_1, "1" },
		{ IDM_DRAG_GRID_2, "2" },
		{ IDM_DRAG_GRID_4, "4" },
		{ IDM_DRAG_GRID_8, "8" },
		{ IDM_DRAG_GRID_16, "16" },
		{ IDM_DRAG_GRID_32, "32" },
		{ IDM_DRAG_GRID_64, "64" },
		{ IDM_DRAG_GRID_128, "128" },
		{ IDM_DRAG_GRID_256, "256" },
		{ IDM_DRAG_GRID_512, "512" },
		{ IDM_DRAG_GRID_1024, "1024" }
	};
	AppendChecks(*this, Sizes);
}

WxRotationGridMenu::WxRotationGridMenu()
{
	AppendCheckItem(IDM_ROTATION_GRID_TOGGLE, *LocalizeUnrealEd("UseRotationGrid"), *LocalizeUnrealEd("ToolTip_139"));
	AppendSeparator();
	static constexpr FMenuEntry Angles[] =
	{
		{ IDM_ROTATION_GRID_2_DEGREES, "2Degrees" },
		{ IDM_ROTATION_GRID_5_DEGREES, "5Degrees" },
		{ IDM_ROTATION_GRID_22_DEGREES, "22Degrees" },
		{ IDM_ROTATION_GRID_45_DEGREES, "45Degrees" },
		{ IDM_ROTATION_GRID_90_DEGREES, "90Degrees" }
	};
	AppendChecks(*this, Angles);
}

WxAutoSaveOptionsMenu::WxAutoSaveOptionsMenu()
{
	for (const FAutosaveInterval& Interval : AutosaveIntervals)
	{
		AppendCheckItem(Interval.Id, *LocalizeUnrealEd(Interval.Label));
	}
}

void WxAutoSaveOptionsMenu::SelectInterval(INT Minutes)
{
	for (const FAutosaveInterval& Interval : AutosaveIntervals)
	{
		Check(Interval.Id, false);
	}
	for (const FAutosaveInterval& Interval : AutosaveIntervals)
	{
		if (Interval.Minutes == Minutes)
		{
			Check(Interval.Id, true);
			break;
		}
	}
}

WxScaleGridMenu::WxScaleGridMenu()
{
	AppendCheckItem(IDM_DRAG_GRID_SNAPSCALE, *LocalizeUnrealEd("SnapScaling"), *LocalizeUnrealEd("ToolTip_SnapScaling"));
	AppendSeparator();
	static constexpr FMenuEntry Sizes[] =
	{
		{ IDM_SCALE_GRID_001, "1Percent" },
		{ IDM_SCALE_GRID_002, "2Percent" },
		{ IDM_SCALE_GRID_005, "5Percent" },
		{ IDM_SCALE_GRID_010, "10Pct" },
		{ IDM_SCALE_GRID_025, "25Pct" },
		{ IDM_SCALE_GRID_050, "50Pct" }
	};
	AppendChecks(*this, Sizes);
}
