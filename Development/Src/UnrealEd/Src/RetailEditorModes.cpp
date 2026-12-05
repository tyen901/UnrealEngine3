#include "Editor.h"
#include "../Inc/RetailEditorModes.h"

namespace UE3::RetailUnrealEd
{
static_assert(sizeof(FEditorModeTools) == 0x60);
static_assert(offsetof(FEditorModeTools, Modes) == 0x04);
static_assert(offsetof(FEditorModeTools, PivotLocation) == 0x18);
static_assert(offsetof(FEditorModeTools, SnappedLocation) == 0x24);
static_assert(offsetof(FEditorModeTools, CoordSystem) == 0x3c);

FEditorModeTools::FEditorModeTools()
	: PivotShown(FALSE)
	, Snapping(FALSE)
	, CoordSystem(COORD_World)
	, CurrentMode(NULL)
	, WidgetMode(WM_Translate)
	, OverrideWidgetMode(WM_None)
	, bShowWidget(TRUE)
	, bMouseLock(FALSE)
{
}

FEditorModeTools::~FEditorModeTools()
{
	GCallbackEvent->UnregisterAll(this);
	for (INT Index = 0; Index < Modes.Num(); ++Index)
	{
		delete Modes(Index);
	}
}

FEditorModeTools& GEditorModeTools()
{
	static FEditorModeTools* Modes = new FEditorModeTools;
	return *Modes;
}

FEdMode* FEditorModeTools::FindMode(EEditorMode Mode) const
{
	for (INT Index = 0; Index < Modes.Num(); ++Index)
	{
		if (Modes(Index)->GetID() == Mode)
		{
			return Modes(Index);
		}
	}
	return NULL;
}

EEditorMode FEditorModeTools::GetCurrentModeID() const
{
	return CurrentMode ? CurrentMode->GetID() : EM_None;
}

void FEditorModeTools::Serialize(FArchive& Ar)
{
	for (INT Index = 0; Index < Modes.Num(); ++Index)
	{
		FEdMode* Mode = Modes(Index);
		Mode->Serialize(Ar);
		Ar << Mode->Component;
	}
}

void FEditorModeTools::SaveConfig()
{
	GConfig->SetBool(TEXT("FEditorModeTools"), TEXT("ShowWidget"), bShowWidget, GEditorIni);
	GConfig->SetBool(TEXT("FEditorModeTools"), TEXT("MouseLock"), bMouseLock, GEditorIni);
	GConfig->SetInt(TEXT("FEditorModeTools"), TEXT("CoordSystem"), CoordSystem, GEditorIni);
}
}
