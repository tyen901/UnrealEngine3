#include "RetailEditorFrame.h"
#include "RetailEditorFrameMenus.h"
#include "RetailEditorResourceIds.h"
#include "RetailUnrealEdEngine.h"
#include "LevelUtils.h"
#include "UnSelection.h"

namespace Retail = UE3::RetailUnrealEd;

namespace
{
enum EStatusField
{
	FIELD_Exec,
	FIELD_Status,
	FIELD_ActorName,
	FIELD_Auxiliary,
	FIELD_DrawScale,
	FIELD_DrawScaleX,
	FIELD_DrawScaleY,
	FIELD_DrawScaleZ,
	FIELD_DragGrid,
	FIELD_RotationGrid,
	FIELD_ScaleGrid,
	FIELD_Autosave,
	FIELD_Spacer
};

constexpr INT SecondsPerMinute = 60;
constexpr INT DropdownWidth = 13;
constexpr INT AutosaveControlSize = 16;

FLOAT& GetScale(AActor& Actor, INT Axis)
{
	return Axis == 0 ? Actor.DrawScale : Actor.DrawScale3D[Axis - 1];
}

wxBitmap LoadGridImage(const TCHAR* Name)
{
	WxBitmap Bitmap(Name);
	const BYTE MaskColor = 192;
	Bitmap.SetMask(new wxMask(Bitmap, wxColor(MaskColor, MaskColor, MaskColor)));
	return Bitmap;
}

void PositionGrid(wxStatusBar& Bar, EStatusField Field, wxStaticBitmap* Image, INT ImageWidth,
	wxStaticText& Label, INT LabelWidth, wxCheckBox& Toggle, WxMenuButton& Button)
{
	wxRect Rect;
	Bar.GetFieldRect(Field, Rect);
	INT Left = Rect.x + 2;
	if (Image)
	{
		Image->SetSize(Left, Rect.y + 2, ImageWidth, Rect.height - 4);
		Left += ImageWidth + 2;
	}
	Label.SetSize(Left, Rect.y + 2, LabelWidth, Rect.height - 4);
	Left += LabelWidth + 2;
	Toggle.SetSize(Left, Rect.y + 2, -1, Rect.height - 4);
	Left += Toggle.GetSize().GetWidth() + 2;
	Button.SetSize(Left, Rect.y + 1, DropdownWidth, Rect.height - 2);
}
}

class WxScaleTextCtrl : public wxTextCtrl
{
public:
	WxScaleTextCtrl(wxWindow* Parent, wxWindowID Id, const TCHAR* Text, INT InAxis)
		: wxTextCtrl(Parent, Id, Text, wxDefaultPosition, wxSize(-1, -1), wxST_NO_AUTORESIZE),
		  Axis(InAxis), Next(NULL), Prev(NULL)
	{
	}

	void Commit()
	{
		double Number;
		if (!GetValue().ToDouble(&Number))
		{
			return;
		}

		const FLOAT Value = FLOAT(Number);
		UBOOL bChanged = FALSE;
		for (FSelectionIterator It(*GEditor->GetSelectedActors()); It; ++It)
		{
			AActor* Actor = static_cast<AActor*>(*It);
			if (Actor == GWorld->GetBrush())
			{
				continue;
			}

			FLOAT& CurrentScale = GetScale(*Actor, Axis);
			if (Abs(CurrentScale - Value) >= KINDA_SMALL_NUMBER)
			{
				CurrentScale = Value;
				Actor->MarkPackageDirty(TRUE);
				Actor->AActor::ClearComponents();
				Actor->ForceUpdateComponents(FALSE, TRUE);
				Actor->PostEditMove(TRUE);
				bChanged = TRUE;
			}
		}

		if (bChanged)
		{
			GCallbackEvent->Send(CALLBACK_RedrawAllViewports);
		}
		SetSelection(-1, -1);
		if (bChanged)
		{
			GCallbackEvent->Send(CALLBACK_LevelDirtied);
		}
	}

	void Link(WxScaleTextCtrl* InNext, WxScaleTextCtrl* InPrev)
	{
		Next = InNext;
		Prev = InPrev;
	}

private:
	INT Axis;
	WxScaleTextCtrl* Next;
	WxScaleTextCtrl* Prev;

	void OnChar(wxKeyEvent& Event)
	{
		switch (Event.GetKeyCode())
		{
		case WXK_UP:
			Commit();
			Prev->SetFocus();
			Next->SetSelection(-1, -1);
			break;
		case WXK_DOWN:
			Commit();
			Next->SetFocus();
			Next->SetSelection(-1, -1);
			break;
		default:
			Event.Skip();
			break;
		}
	}

	void OnKillFocus(wxFocusEvent&)
	{
		Commit();
	}

	DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(WxScaleTextCtrl, wxTextCtrl)
	EVT_CHAR(WxScaleTextCtrl::OnChar)
	EVT_KILL_FOCUS(WxScaleTextCtrl::OnKillFocus)
END_EVENT_TABLE()

BEGIN_EVENT_TABLE(WxStatusBarStandard, WxStatusBar)
	EVT_SIZE(WxStatusBarStandard::OnSize)
	EVT_CHECKBOX(Retail::IDCB_DRAG_GRID_TOGGLE, WxStatusBarStandard::OnDragGridToggleClick)
	EVT_CHECKBOX(Retail::IDCB_ROTATION_GRID_TOGGLE, WxStatusBarStandard::OnRotationGridToggleClick)
	EVT_CHECKBOX(Retail::IDCB_SCALE_GRID_TOGGLE, WxStatusBarStandard::OnScaleGridToggleClick)
	EVT_CHECKBOX(Retail::IDCB_AUTOSAVE_TOGGLE, WxStatusBarStandard::OnAutosaveToggleClick)
	EVT_TEXT_ENTER(Retail::ID_EXEC_COMMAND, WxStatusBarStandard::OnExecComboEnter)
	EVT_TEXT_ENTER(Retail::IDTB_DRAWSCALE, WxStatusBarStandard::OnDrawScale)
	EVT_TEXT_ENTER(Retail::IDTB_DRAWSCALEX, WxStatusBarStandard::OnDrawScaleX)
	EVT_TEXT_ENTER(Retail::IDTB_DRAWSCALEY, WxStatusBarStandard::OnDrawScaleY)
	EVT_TEXT_ENTER(Retail::IDTB_DRAWSCALEZ, WxStatusBarStandard::OnDrawScaleZ)
	EVT_COMBOBOX(Retail::ID_EXEC_COMMAND, WxStatusBarStandard::OnExecComboSelChange)
	EVT_UPDATE_UI(Retail::IDSB_AUTOSAVE, WxStatusBarStandard::OnUpdateUI)
END_EVENT_TABLE()

WxStatusBarStandard::WxStatusBarStandard()
	: ExecCombo(NULL), DragGridCB(NULL), RotationGridCB(NULL), ScaleGridCB(NULL), AutoSaveCB(NULL),
	  DragGridSB(NULL), RotationGridSB(NULL), DragGridST(NULL), RotationGridST(NULL), ScaleGridST(NULL),
	  ActorNameST(NULL), DragGridMB(NULL), RotationGridMB(NULL), ScaleGridMB(NULL), AutoSaveMB(NULL),
	  ScaleControls{}, DragTextWidth(0), RotationTextWidth(0), ScaleTextWidth(0), AutoSaveSB(NULL)
{
}

void WxStatusBarStandard::SetUp()
{
	DragGridB = LoadGridImage(TEXT("DragGrid"));
	RotationGridB = LoadGridImage(TEXT("RotationGrid"));
	ExecCombo = new wxComboBox(this, Retail::ID_EXEC_COMMAND, TEXT(""), wxDefaultPosition, wxDefaultSize, 0, NULL, wxCB_DROPDOWN);
	DragGridST = new wxStaticText(this, Retail::IDST_DRAG_GRID, TEXT("XXXX"), wxDefaultPosition, wxDefaultSize, wxST_NO_AUTORESIZE);
	RotationGridST = new wxStaticText(this, Retail::IDST_ROTATION_GRID, TEXT("XXXXX"), wxDefaultPosition, wxDefaultSize, wxST_NO_AUTORESIZE);
	ScaleGridST = new wxStaticText(this, wxID_ANY, TEXT("XXXXX"), wxDefaultPosition, wxDefaultSize, wxST_NO_AUTORESIZE);
	DragGridCB = new wxCheckBox(this, Retail::IDCB_DRAG_GRID_TOGGLE, TEXT(""));
	RotationGridCB = new wxCheckBox(this, Retail::IDCB_ROTATION_GRID_TOGGLE, TEXT(""));
	ScaleGridCB = new wxCheckBox(this, Retail::IDCB_SCALE_GRID_TOGGLE, TEXT(""));
	AutoSaveCB = new wxCheckBox(this, Retail::IDCB_AUTOSAVE_TOGGLE, TEXT(""));
	DragGridSB = new wxStaticBitmap(this, Retail::IDSB_DRAG_GRID, DragGridB);
	RotationGridSB = new wxStaticBitmap(this, Retail::IDSB_ROTATION_GRID, RotationGridB);

	WxEditorFrame& Frame = *GApp->EditorFrame;
	WxBitmap& DownArrow = Frame.GetDownArrowB();
	DragGridMB = new WxMenuButton(this, Retail::IDPB_DRAG_GRID, &DownArrow, Frame.GetDragGridMenu());
	RotationGridMB = new WxMenuButton(this, Retail::IDPB_ROTATION_GRID, &DownArrow, Frame.GetRotationGridMenu());
	AutoSaveMB = new WxMenuButton(this, Retail::IDPB_AUTOSAVE_INTERVAL, &DownArrow, Frame.GetAutoSaveOptionsMenu());
	ScaleGridMB = new WxMenuButton(this, Retail::IDPB_SCALE_GRID, &DownArrow, Frame.GetScaleGridMenu());
	ActorNameST = new wxStaticText(this, wxID_ANY, TEXT(""));

	const TCHAR* ScaleLabels[] = { TEXT("DrawScaleTextCtrl"), TEXT("DrawScaleXTextCtrl"), TEXT("DrawScaleYTextCtrl"), TEXT("DrawScaleZTextCtrl") };
	const ANSICHAR* ScaleTooltips[] = { "ToolTip_DrawScale", "ToolTip_DrawScale3DX", "ToolTip_DrawScale3DY", "ToolTip_DrawScale3DZ" };
	for (INT Axis = 0; Axis < ARRAY_COUNT(ScaleControls); ++Axis)
	{
		ScaleControls[Axis] = new WxScaleTextCtrl(this, Retail::IDTB_DRAWSCALE + Axis, ScaleLabels[Axis], Axis);
	}
	for (INT Axis = 0; Axis < ARRAY_COUNT(ScaleControls); ++Axis)
	{
		const INT Count = ARRAY_COUNT(ScaleControls);
		ScaleControls[Axis]->Link(ScaleControls[(Axis + 1) % Count], ScaleControls[(Axis + Count - 1) % Count]);
	}

	DragGridCB->SetToolTip(*LocalizeUnrealEd("ToolTip_16"));
	RotationGridCB->SetToolTip(*LocalizeUnrealEd("ToolTip_17"));
	ScaleGridCB->SetToolTip(*LocalizeUnrealEd("ToolTip_SnapScaling"));
	AutoSaveCB->SetToolTip(*LocalizeUnrealEd("ToolTip_Autosave"));
	AutoSaveMB->SetToolTip(*LocalizeUnrealEd("ToolTip_AutosaveMenu"));
	DragGridMB->SetToolTip(*LocalizeUnrealEd("ToolTip_18"));
	RotationGridMB->SetToolTip(*LocalizeUnrealEd("ToolTip_19"));
	for (INT Axis = 0; Axis < ARRAY_COUNT(ScaleControls); ++Axis)
	{
		ScaleControls[Axis]->SetToolTip(*LocalizeUnrealEd(ScaleTooltips[Axis]));
	}
	DragTextWidth = DragGridST->GetRect().GetWidth();
	RotationTextWidth = RotationGridST->GetRect().GetWidth();
	ScaleTextWidth = ScaleGridST->GetRect().GetWidth();

	AutosaveEnabled.Load(TEXT("Autosave_Enabled"));
	AutosaveDisabled.Load(TEXT("Autosave_Disabled"));
	AutosaveSoon.Load(TEXT("Autosave_Soon"));
	AutoSaveSB = new wxStaticBitmap(this, Retail::IDSB_AUTOSAVE, AutosaveEnabled);
	AutoSaveSB->SetSize(wxSize(AutosaveControlSize, AutosaveControlSize));

	const INT DragWidth = DragGridB.GetWidth() + DragTextWidth + DragGridCB->GetRect().GetWidth() + DragGridMB->GetRect().GetWidth() + 9;
	const INT RotationWidth = RotationGridB.GetWidth() + RotationTextWidth + RotationGridCB->GetRect().GetWidth() + RotationGridMB->GetRect().GetWidth() + 11;
	const INT ScaleWidth = ScaleTextWidth + ScaleGridCB->GetRect().GetWidth() + ScaleGridMB->GetRect().GetWidth() + 9;
	const INT ScaleFieldWidth = 60;
	const INT Widths[] = { 350, -1, 200, 180, ScaleFieldWidth, ScaleFieldWidth, ScaleFieldWidth, ScaleFieldWidth,
		DragWidth, RotationWidth, ScaleWidth, 62, 20 };
	SetFieldsCount(ARRAY_COUNT(Widths), Widths);
	UpdateUI();
	RefreshPositionAndSize();
}

void WxStatusBarStandard::RefreshPositionAndSize()
{
	wxSizeEvent Event;
	OnSize(Event);
}

void WxStatusBarStandard::SetStatusText(const wxString& Text, INT Field)
{
	WxStatusBar::SetStatusText(Text, Field == FIELD_Exec ? FIELD_Status : Field);
}

void WxStatusBarStandard::OnSize(wxSizeEvent&)
{
	wxRect Rect;
	GetFieldRect(FIELD_Exec, Rect);
	ExecCombo->SetSize(Rect.x + 2, Rect.y + 2, Rect.width - 4, Rect.height - 4);
	for (INT Axis = 0; Axis < ARRAY_COUNT(ScaleControls); ++Axis)
	{
		if (ScaleControls[Axis])
		{
			GetFieldRect(FIELD_DrawScale + Axis, Rect);
			ScaleControls[Axis]->SetSize(Rect);
		}
	}
	if (DragGridSB)
	{
		PositionGrid(*this, FIELD_DragGrid, DragGridSB, DragGridB.GetWidth(), *DragGridST, DragTextWidth, *DragGridCB, *DragGridMB);
	}
	if (RotationGridSB)
	{
		PositionGrid(*this, FIELD_RotationGrid, RotationGridSB, RotationGridB.GetWidth(), *RotationGridST, RotationTextWidth, *RotationGridCB, *RotationGridMB);
	}
	if (ScaleGridST)
	{
		PositionGrid(*this, FIELD_ScaleGrid, NULL, 0, *ScaleGridST, ScaleTextWidth, *ScaleGridCB, *ScaleGridMB);
	}
	if (ActorNameST)
	{
		GetFieldRect(FIELD_ActorName, Rect);
		const wxSize Size = ActorNameST->GetSize();
		ActorNameST->SetSize(Rect.x + 2, Rect.y + (Rect.height - Size.y) / 2, Size.x, Size.y);
	}

	INT Left = 0;
	if (AutoSaveSB)
	{
		GetFieldRect(FIELD_Autosave, Rect);
		Left = Rect.x + 2;
		AutoSaveSB->SetSize(Left, 1 + Rect.y + (Rect.height - AutosaveControlSize) / 2, AutosaveControlSize, Rect.height - 4);
		Left += AutoSaveSB->GetSize().GetWidth() + 12;
	}
	if (AutoSaveCB)
	{
		AutoSaveCB->SetSize(Left, 1 + Rect.y + (Rect.height - AutosaveControlSize) / 2, AutosaveControlSize, Rect.height - 4);
		Left += AutoSaveCB->GetSize().GetWidth();
	}
	if (AutoSaveMB)
	{
		AutoSaveMB->SetSize(Left, 1 + Rect.y + (Rect.height - AutosaveControlSize) / 2, DropdownWidth, Rect.height - 2);
	}
}

void WxStatusBarStandard::UpdateUI()
{
	if (!DragGridCB)
	{
		return;
	}

	FEditorConstraints& Constraints = GEditor->Constraints;
	DragGridCB->SetValue(Constraints.GridEnabled);
	RotationGridCB->SetValue(Constraints.RotGridEnabled);
	ScaleGridCB->SetValue(Constraints.SnapScaleEnabled);
	DragGridST->SetLabel(*FString::Printf(TEXT("%g"), Constraints.GetGridSize()));
	const INT Degrees = appFloor(FLOAT(Constraints.RotGridSize.Pitch * (360.0 / 65536.0)));
	RotationGridST->SetLabel(*FString::Printf(TEXT("%d"), Degrees));
	ScaleGridST->SetLabel(*FString::Printf(TEXT("%i%c"), Constraints.ScaleGridSize, '%'));

	FLOAT Scale[ARRAY_COUNT(ScaleControls)];
	UBOOL Mixed[ARRAY_COUNT(ScaleControls)] = {};
	UBOOL bHaveActor = FALSE;
	for (FSelectionIterator It(*GEditor->GetSelectedActors()); It; ++It)
	{
		AActor& Actor = *static_cast<AActor*>(*It);
		for (INT Axis = 0; Axis < ARRAY_COUNT(Scale); ++Axis)
		{
			const FLOAT Value = GetScale(Actor, Axis);
			if (!bHaveActor)
			{
				Scale[Axis] = Value;
			}
			else if (!Mixed[Axis] && Abs(Scale[Axis] - Value) >= KINDA_SMALL_NUMBER)
			{
				Mixed[Axis] = TRUE;
			}
		}
		bHaveActor = TRUE;
		if (Mixed[0] && Mixed[1] && Mixed[2] && Mixed[3])
		{
			break;
		}
	}
	for (INT Axis = 0; Axis < ARRAY_COUNT(ScaleControls); ++Axis)
	{
		const FString Label = !bHaveActor ? LocalizeUnrealEd("None") :
			Mixed[Axis] ? LocalizeUnrealEd("Multiple") : FString::Printf(TEXT("%.4f"), Scale[Axis]);
		ScaleControls[Axis]->SetLabel(*Label);
	}
	UpdateActorText();
}

void WxStatusBarStandard::UpdateActorText()
{
	USelection& Selection = *GEditor->GetSelectedActors();
	const INT Count = Selection.Num();
	if (Count == 0)
	{
		ActorNameST->SetLabel(TEXT(""));
		return;
	}
	if (Count == 1)
	{
		AActor* Actor = Selection.GetTop<AActor>();
		ULevelStreaming* Streaming = FLevelUtils::FindStreamingLevel(Actor->GetLevel());
		const FString LevelName = Streaming ? Streaming->PackageName.ToString() : LocalizeUnrealEd("PersistentLevel");
		const FString Label = FString::Printf(TEXT("%s.%s"), *LevelName, *Actor->GetName());
		ActorNameST->SetLabel(*Label);
		ActorNameST->SetToolTip(*Label);
		return;
	}

	FString ClassName;
	wxString Names;
	UBOOL bSameClass = TRUE;
	for (FSelectionIterator It(Selection); It; ++It)
	{
		const AActor& Actor = *static_cast<AActor*>(*It);
		const FString ActorClass = Actor.GetClass()->GetName();
		if (ClassName.Len() == 0)
		{
			ClassName = ActorClass;
		}
		else if (appStricmp(*ClassName, *ActorClass) != 0)
		{
			bSameClass = FALSE;
			break;
		}
		if (!Names.empty())
		{
			Names += TEXT(", ");
		}
		Names += *Actor.GetName();
	}
	const FString Label = bSameClass && ClassName.Len()
		? FString::Printf(LocalizeSecure(LocalizeUnrealEd("ActorsClassSelected"), Count, *ClassName))
		: FString::Printf(LocalizeSecure(LocalizeUnrealEd("ActorsSelected"), Count));
	ActorNameST->SetToolTip(Names);
	ActorNameST->SetLabel(*Label);
}

void WxStatusBarStandard::OnDragGridToggleClick(wxCommandEvent&)
{
	GEditor->Constraints.GridEnabled = !GEditor->Constraints.GridEnabled;
}

void WxStatusBarStandard::OnRotationGridToggleClick(wxCommandEvent&)
{
	GEditor->Constraints.RotGridEnabled = !GEditor->Constraints.RotGridEnabled;
}

void WxStatusBarStandard::OnScaleGridToggleClick(wxCommandEvent&)
{
	GEditor->Constraints.SnapScaleEnabled = !GEditor->Constraints.SnapScaleEnabled;
}

void WxStatusBarStandard::OnAutosaveToggleClick(wxCommandEvent&)
{
	GUnrealEd->AutoSave = !GUnrealEd->AutoSave;
	if (GUnrealEd->AutoSave)
	{
		GUnrealEd->AutosaveCount = 0;
	}
}

void WxStatusBarStandard::OnDrawScale(wxCommandEvent&) { ScaleControls[0]->Commit(); }
void WxStatusBarStandard::OnDrawScaleX(wxCommandEvent&) { ScaleControls[1]->Commit(); }
void WxStatusBarStandard::OnDrawScaleY(wxCommandEvent&) { ScaleControls[2]->Commit(); }
void WxStatusBarStandard::OnDrawScaleZ(wxCommandEvent&) { ScaleControls[3]->Commit(); }

void WxStatusBarStandard::AddToExecCombo(const FString& Command)
{
	if (ExecCombo->FindString(*Command) == wxNOT_FOUND)
	{
		ExecCombo->Append(*Command);
	}
}

void WxStatusBarStandard::OnExecComboEnter(wxCommandEvent&)
{
	const FString Command(ExecCombo->GetValue().c_str());
	GEngine->Exec(*Command, *GLog);
	AddToExecCombo(Command);
}

void WxStatusBarStandard::OnExecComboSelChange(wxCommandEvent&)
{
	const FString Command(ExecCombo->GetString(ExecCombo->GetSelection()).c_str());
	GEngine->Exec(*Command, *GLog);
}

void WxStatusBarStandard::OnUpdateUI(wxUpdateUIEvent&)
{
	static INT LastSeconds = INDEX_NONE;
	const UBOOL bCanAutosave = GUnrealEd->CanAutosave();
	AutoSaveCB->SetValue(GUnrealEd->AutoSave);
	if (!bCanAutosave)
	{
		if (AutoSaveSB->GetBitmap().GetHandle() != AutosaveDisabled.GetHandle())
		{
			AutoSaveSB->SetBitmap(AutosaveDisabled);
			AutoSaveSB->SetToolTip(*LocalizeUnrealEd("Autosave_Disabled"));
		}
		return;
	}
	const UBOOL bSoon = GUnrealEd->AutoSaveSoon();
	const WxBitmap& Bitmap = bSoon ? AutosaveSoon : AutosaveEnabled;
	if (AutoSaveSB->GetBitmap().GetHandle() != Bitmap.GetHandle())
	{
		AutoSaveSB->SetBitmap(Bitmap);
	}
	const INT Seconds = GUnrealEd->GetTimeTillAutosave();
	if (Seconds != LastSeconds)
	{
		LastSeconds = Seconds;
		const FString Tooltip = bSoon
			? FString::Printf(LocalizeSecure(LocalizeUnrealEd("Autosave_Soon"), Seconds % SecondsPerMinute))
			: FString::Printf(LocalizeSecure(LocalizeUnrealEd("Autosave_Enabled"), Seconds / SecondsPerMinute, Seconds % SecondsPerMinute));
		AutoSaveSB->SetToolTip(*Tooltip);
	}
}
