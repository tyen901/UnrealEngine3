#include "RetailEditorFrame.h"
#include "RetailEditorFrameMenus.h"
#include "RetailEditorResourceIds.h"
#include "RetailUnrealEdEngine.h"

namespace Retail = UE3::RetailUnrealEd;

namespace
{
struct FMenuEntry
{
	Retail::EResourceId Id;
	const ANSICHAR* Label;
};

struct FMenuValue
{
	FMenuEntry Item;
	INT Value;
};

constexpr FMenuValue AutosaveIntervals[] =
{
	{ { Retail::IDM_AUTOSAVE_001, "AutoSaveInterval1" }, 1 },
	{ { Retail::IDM_AUTOSAVE_002, "AutoSaveInterval2" }, 5 },
	{ { Retail::IDM_AUTOSAVE_003, "AutoSaveInterval3" }, 10 },
	{ { Retail::IDM_AUTOSAVE_004, "AutoSaveInterval4" }, 15 },
	{ { Retail::IDM_AUTOSAVE_005, "AutoSaveInterval5" }, 30 }
};

constexpr FMenuValue RotationSizes[] =
{
	{ { Retail::IDM_ROTATION_GRID_2_DEGREES, "2Degrees" }, 512 },
	{ { Retail::IDM_ROTATION_GRID_5_DEGREES, "5Degrees" }, 1024 },
	{ { Retail::IDM_ROTATION_GRID_22_DEGREES, "22Degrees" }, 4096 },
	{ { Retail::IDM_ROTATION_GRID_45_DEGREES, "45Degrees" }, 8192 },
	{ { Retail::IDM_ROTATION_GRID_90_DEGREES, "90Degrees" }, 16384 }
};

constexpr FMenuValue ScaleSizes[] =
{
	{ { Retail::IDM_SCALE_GRID_001, "1Percent" }, 1 },
	{ { Retail::IDM_SCALE_GRID_002, "2Percent" }, 2 },
	{ { Retail::IDM_SCALE_GRID_005, "5Percent" }, 5 },
	{ { Retail::IDM_SCALE_GRID_010, "10Pct" }, 10 },
	{ { Retail::IDM_SCALE_GRID_025, "25Pct" }, 25 },
	{ { Retail::IDM_SCALE_GRID_050, "50Pct" }, 50 }
};

template <size_t Count>
const FMenuValue* FindMenuValue(const FMenuValue (&Entries)[Count], INT Id)
{
	for (const FMenuValue& Entry : Entries)
	{
		if (Entry.Item.Id == Id)
		{
			return &Entry;
		}
	}
	return NULL;
}

INT DragGridIndex(INT Id)
{
	if (Id >= Retail::IDM_DRAG_GRID_1 && Id <= Retail::IDM_DRAG_GRID_1024)
	{
		return Id - Retail::IDM_DRAG_GRID_1;
	}
	if (Id >= Retail::ID_BackdropPopupGrid1 && Id <= Retail::ID_BackdropPopupGrid1024)
	{
		return Id - Retail::ID_BackdropPopupGrid1;
	}
	return INDEX_NONE;
}

template <size_t Count>
void AppendChecks(wxMenu& Menu, const FMenuEntry (&Entries)[Count])
{
	for (const FMenuEntry& Entry : Entries)
	{
		Menu.AppendCheckItem(Entry.Id, *LocalizeUnrealEd(Entry.Label));
	}
}

template <size_t Count>
void AppendChecks(wxMenu& Menu, const FMenuValue (&Entries)[Count])
{
	for (const FMenuValue& Entry : Entries)
	{
		Menu.AppendCheckItem(Entry.Item.Id, *LocalizeUnrealEd(Entry.Item.Label));
	}
}
}

WxDragGridMenu::WxDragGridMenu()
{
	AppendCheckItem(Retail::IDM_DRAG_GRID_TOGGLE, *LocalizeUnrealEd("UseDragGrid"), *LocalizeUnrealEd("ToolTip_138"));
	AppendSeparator();
	static constexpr FMenuEntry Sizes[] =
	{
		{ Retail::IDM_DRAG_GRID_1, "1" },
		{ Retail::IDM_DRAG_GRID_2, "2" },
		{ Retail::IDM_DRAG_GRID_4, "4" },
		{ Retail::IDM_DRAG_GRID_8, "8" },
		{ Retail::IDM_DRAG_GRID_16, "16" },
		{ Retail::IDM_DRAG_GRID_32, "32" },
		{ Retail::IDM_DRAG_GRID_64, "64" },
		{ Retail::IDM_DRAG_GRID_128, "128" },
		{ Retail::IDM_DRAG_GRID_256, "256" },
		{ Retail::IDM_DRAG_GRID_512, "512" },
		{ Retail::IDM_DRAG_GRID_1024, "1024" }
	};
	AppendChecks(*this, Sizes);
}

WxRotationGridMenu::WxRotationGridMenu()
{
	AppendCheckItem(Retail::IDM_ROTATION_GRID_TOGGLE, *LocalizeUnrealEd("UseRotationGrid"), *LocalizeUnrealEd("ToolTip_139"));
	AppendSeparator();
	AppendChecks(*this, RotationSizes);
}

WxAutoSaveOptionsMenu::WxAutoSaveOptionsMenu()
{
	AppendChecks(*this, AutosaveIntervals);
}

void WxAutoSaveOptionsMenu::SelectInterval(INT Minutes)
{
	for (const FMenuValue& Interval : AutosaveIntervals)
	{
		Check(Interval.Item.Id, false);
	}
	for (const FMenuValue& Interval : AutosaveIntervals)
	{
		if (Interval.Value == Minutes)
		{
			Check(Interval.Item.Id, true);
			break;
		}
	}
}

WxScaleGridMenu::WxScaleGridMenu()
{
	AppendCheckItem(Retail::IDM_DRAG_GRID_SNAPSCALE, *LocalizeUnrealEd("SnapScaling"), *LocalizeUnrealEd("ToolTip_SnapScaling"));
	AppendSeparator();
	AppendChecks(*this, ScaleSizes);
}

void WxEditorFrame::MenuDragGrid(wxCommandEvent& Event)
{
	const INT Id = Event.GetId();
	if (Id == Retail::IDM_DRAG_GRID_TOGGLE)
	{
		GUnrealEd->Exec(*FString::Printf(TEXT("MODE GRID=%d"), !GUnrealEd->Constraints.GridEnabled ? 1 : 0), *GLog);
	}
	else
	{
		const INT Index = DragGridIndex(Id);
		if (Index != INDEX_NONE)
		{
			GEditor->Constraints.SetGridSz(Index);
		}
	}
}

void WxEditorFrame::UI_MenuDragGrid(wxUpdateUIEvent& Event)
{
	const INT Id = Event.GetId();
	if (Id == Retail::IDM_DRAG_GRID_TOGGLE)
	{
		Event.Check(GUnrealEd->Constraints.GridEnabled);
	}
	else if (Id == Retail::IDM_DRAG_GRID_SNAPSCALE)
	{
		Event.Check(GUnrealEd->Constraints.SnapScaleEnabled);
	}
	else
	{
		const INT Index = DragGridIndex(Id);
		if (Index != INDEX_NONE)
		{
			Event.SetText(*FString::Printf(TEXT("%g"), GEditor->Constraints.GridSizes[Index]));
			Event.Check(GUnrealEd->Constraints.CurrentGridSz == Index);
		}
	}
}

void WxEditorFrame::MenuRotationGrid(wxCommandEvent& Event)
{
	const INT Id = Event.GetId();
	if (Id == Retail::IDM_ROTATION_GRID_TOGGLE)
	{
		GUnrealEd->Exec(*FString::Printf(TEXT("MODE ROTGRID=%d"), !GUnrealEd->Constraints.RotGridEnabled ? 1 : 0), *GLog);
	}
	else if (const FMenuValue* Entry = FindMenuValue(RotationSizes, Id))
	{
		const INT Angle = Entry->Value;
		GUnrealEd->Exec(*FString::Printf(TEXT("MAP ROTGRID PITCH=%d YAW=%d ROLL=%d"), Angle, Angle, Angle), *GLog);
	}
}

void WxEditorFrame::UI_MenuRotationGrid(wxUpdateUIEvent& Event)
{
	const INT Id = Event.GetId();
	if (Id == Retail::IDM_ROTATION_GRID_TOGGLE)
	{
		Event.Check(GUnrealEd->Constraints.RotGridEnabled);
	}
	else if (const FMenuValue* Entry = FindMenuValue(RotationSizes, Id))
	{
		Event.Check(GUnrealEd->Constraints.RotGridSize.Pitch == Entry->Value);
	}
}

void WxEditorFrame::MenuAutoSaveOptions(wxCommandEvent& Event)
{
	const FMenuValue* Entry = FindMenuValue(AutosaveIntervals, Event.GetId());
	GUnrealEd->AutosaveTimeMinutes = Entry ? Entry->Value : 0;
	AutoSaveOptionsMenu->SelectInterval(GUnrealEd->AutosaveTimeMinutes);
}

void WxEditorFrame::MenuScaleGrid(wxCommandEvent& Event)
{
	const INT Id = Event.GetId();
	if (Id == Retail::IDM_DRAG_GRID_SNAPSCALE)
	{
		GUnrealEd->Constraints.SnapScaleEnabled = !GUnrealEd->Constraints.SnapScaleEnabled;
	}
	else
	{
		const FMenuValue* Entry = FindMenuValue(ScaleSizes, Id);
		GEditor->Constraints.ScaleGridSize = Entry ? Entry->Value : 0;
	}
	UpdateUI();
}

void WxEditorFrame::UI_MenuScaleGrid(wxUpdateUIEvent& Event)
{
	const INT Id = Event.GetId();
	if (Id == Retail::IDM_DRAG_GRID_SNAPSCALE)
	{
		Event.Check(GUnrealEd->Constraints.SnapScaleEnabled);
	}
	else if (const FMenuValue* Entry = FindMenuValue(ScaleSizes, Id))
	{
		Event.Check(GUnrealEd->Constraints.ScaleGridSize == Entry->Value);
	}
}
