/*=============================================================================
    UnUIKismet.cpp: UI sequence editor helpers.
=============================================================================*/

#include "RetailEditorFrame.h"
#include "EngineSequenceClassesProfile.h"
#include "ScopedTransaction.h"
#include "ScopedObjectStateChange.h"
#include "UIEvent.h"
#include "UISequence.h"
#include "UIState.h"
#include "UnLinkedObjEditor.h"
#include "UnUIKismet.h"

#if UE3_RETAIL_TD
class USequenceObjectHelper : public UObject
{
	DECLARE_BASE_CLASS(USequenceObjectHelper, UObject, 0, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(USequenceObjectHelper)
	DECLARE_INTRINSIC_CONSTRUCTOR(USequenceObjectHelper)
	enum { IsIntrinsic = 0 };

	virtual void OnDoubleClick(wxWindow* Parent, USequenceObject& Object) const {}
	virtual void ShowContextMenu(FLinkedObjEdNotifyInterface& Editor) const {}
	virtual wxTreeItemId AddToTreeControl(FLinkedObjEdNotifyInterface& Editor, wxTreeCtrl& Tree,
		wxTreeItemId& Parent) const { return wxTreeItemId(); }
};

class UUISequenceHelper : public USequenceObjectHelper
{
	DECLARE_BASE_CLASS(UUISequenceHelper, USequenceObjectHelper, 0, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UUISequenceHelper)
	DECLARE_INTRINSIC_CONSTRUCTOR(UUISequenceHelper)
	enum { IsIntrinsic = 0 };

	void ShowContextMenu(FLinkedObjEdNotifyInterface& Editor) const override
	{
		Editor.OpenNewObjectMenu();
	}
};

class UUISequenceObjectHelper : public USequenceObjectHelper
{
	DECLARE_BASE_CLASS(UUISequenceObjectHelper, USequenceObjectHelper, 0, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UUISequenceObjectHelper)
	DECLARE_INTRINSIC_CONSTRUCTOR(UUISequenceObjectHelper)
	enum { IsIntrinsic = 0 };

	void ShowContextMenu(FLinkedObjEdNotifyInterface& Editor) const override
	{
		Editor.OpenObjectOptionsMenu();
	}
};

class UUIEvent_MetaObjectHelper : public USequenceObjectHelper
{
	DECLARE_BASE_CLASS(UUIEvent_MetaObjectHelper, USequenceObjectHelper, 0, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UUIEvent_MetaObjectHelper)
	DECLARE_INTRINSIC_CONSTRUCTOR(UUIEvent_MetaObjectHelper)
	enum { IsIntrinsic = 0 };

	void OnDoubleClick(wxWindow* Parent, USequenceObject& Object) const override;
};

IMPLEMENT_CLASS(USequenceObjectHelper)
IMPLEMENT_CLASS(UUISequenceHelper)
IMPLEMENT_CLASS(UUISequenceObjectHelper)
IMPLEMENT_CLASS(UUIEvent_MetaObjectHelper)

static_assert(sizeof(USequenceObjectHelper) == 0x3c);
static_assert(sizeof(UUISequenceHelper) == 0x3c);
static_assert(sizeof(UUISequenceObjectHelper) == 0x3c);
static_assert(sizeof(UUIEvent_MetaObjectHelper) == 0x3c);

namespace
{
struct FKeyEvents
{
	FName Key;
	ESupportedInputEvents Events;
};

void AddKeyEvent(TArray<FInputKeyAction>& Entries, FName Key, EInputEvent Event)
{
	FInputKeyAction Entry(EC_EventParm);
	Entry.InputKeyName = Key;
	Entry.InputKeyState = Event;
	Entries.AddItem(Entry);
}

void PopulateKeyEvents(TArray<FInputKeyAction>& Entries)
{
	const FKeyEvents Keys[] = {
#define DEFINE_KEY(Name, Events) { KEY_##Name, Events },
#include "UnKeys.h"
	};
	const FName Ranges[][2] = {
		{ KEY_MouseX, KEY_XboxTypeS_RightY },
		{ KEY_XboxTypeS_LeftThumbstick, KEY_XboxTypeS_DPad_Left },
		{ KEY_Gamepad_LeftStick_Up, KEY_Character },
		{ KEY_SIXAXIS_AccelX, KEY_SIXAXIS_Gyro },
	};
	INT Range = 0;
	UBOOL bInRange = FALSE;
	for (const FKeyEvents& Key : Keys)
	{
		if (Range == ARRAY_COUNT(Ranges))
		{
			break;
		}
		bInRange = bInRange || Key.Key == Ranges[Range][0];
		if (!bInRange)
		{
			continue;
		}
		switch (Key.Events)
		{
		case SIE_Keyboard:
			AddKeyEvent(Entries, Key.Key, IE_Pressed);
			AddKeyEvent(Entries, Key.Key, IE_Released);
			AddKeyEvent(Entries, Key.Key, IE_Repeat);
			break;
		case SIE_MouseButton:
			AddKeyEvent(Entries, Key.Key, IE_Pressed);
			AddKeyEvent(Entries, Key.Key, IE_Released);
			AddKeyEvent(Entries, Key.Key, IE_DoubleClick);
			break;
		case SIE_PressedOnly:
			AddKeyEvent(Entries, Key.Key, IE_Pressed);
			break;
		case SIE_Axis:
			AddKeyEvent(Entries, Key.Key, IE_Axis);
			break;
		default:
			break;
		}
		if (Key.Key == Ranges[Range][1])
		{
			++Range;
			bInRange = FALSE;
		}
	}
}

class WxDlgUIEvent_MetaObject : public wxDialog
{
public:
	WxDlgUIEvent_MetaObject(wxWindow* Parent, const UUIState& State)
		: wxDialog(Parent, wxID_ANY, *LocalizeUnrealEd(TEXT("DlgUIEvent_MetaObject_Title")),
			wxDefaultPosition, wxSize(750, 400), wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER)
	{
		PopulateKeyEvents(AvailableActions);
		BoundActions.Append(State.StateInputActions);

		wxBoxSizer* Columns = new wxBoxSizer(wxHORIZONTAL);
		wxStaticBoxSizer* AvailableBox = new wxStaticBoxSizer(wxVERTICAL, this,
			*LocalizeUnrealEd(TEXT("DlgUIEvent_MetaObject_AvailableKeys")));
		wxStaticBoxSizer* BoundBox = new wxStaticBoxSizer(wxVERTICAL, this,
			*LocalizeUnrealEd(TEXT("DlgUIEvent_MetaObject_BoundKeys")));
		Available = CreateKeyList(*AvailableBox);
		Bound = CreateKeyList(*BoundBox);
		wxBoxSizer* MoveButtons = new wxBoxSizer(wxVERTICAL);
		MoveButtons->Add(new wxButton(this, AddBinding, TEXT(">>")), 0, wxALL, 4);
		MoveButtons->Add(new wxButton(this, RemoveBinding, TEXT("<<")), 0, wxALL, 4);
		Columns->Add(AvailableBox, 1, wxEXPAND | wxALL, 4);
		Columns->Add(MoveButtons, 0, wxALIGN_CENTER_VERTICAL | wxALL, 4);
		Columns->Add(BoundBox, 1, wxEXPAND | wxALL, 4);

		wxBoxSizer* Layout = new wxBoxSizer(wxVERTICAL);
		Layout->Add(Columns, 1, wxEXPAND);
		Layout->Add(CreateStdDialogButtonSizer(wxOK | wxCANCEL), 0,
			wxEXPAND | wxALL, 4);
		SetSizer(Layout);
		SetMinSize(wxSize(750, 400));
		RefreshLists();
	}

	const TArray<FInputKeyAction>& GetBindings() const { return BoundActions; }

private:
	enum
	{
		AddBinding = wxID_HIGHEST + 1,
		RemoveBinding
	};

	wxListCtrl* CreateKeyList(wxSizer& Parent)
	{
		wxListCtrl* List = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT);
		List->InsertColumn(0, *LocalizeUnrealEd(TEXT("DlgUIEvent_MetaObject_Key")));
		List->InsertColumn(1, *LocalizeUnrealEd(TEXT("DlgUIEvent_MetaObject_Event")));
		Parent.Add(List, 1, wxEXPAND);
		return List;
	}

	static void AddRow(wxListCtrl& List, INT Index, const FInputKeyAction& Action)
	{
		const long Row = List.InsertItem(List.GetItemCount(), *Action.InputKeyName.ToString());
		List.SetItem(Row, 1, *UUIRoot::GetInputEventText(Action.InputKeyState));
		List.SetItemData(Row, Index);
	}

	void RefreshLists()
	{
		Available->DeleteAllItems();
		Bound->DeleteAllItems();
		for (INT Index = 0; Index < AvailableActions.Num(); ++Index)
		{
			if (!BoundActions.ContainsItem(AvailableActions(Index)))
			{
				AddRow(*Available, Index, AvailableActions(Index));
			}
		}
		for (INT Index = 0; Index < BoundActions.Num(); ++Index)
		{
			AddRow(*Bound, Index, BoundActions(Index));
		}
		Available->SetColumnWidth(0, wxLIST_AUTOSIZE);
		Bound->SetColumnWidth(0, wxLIST_AUTOSIZE);
	}

	void OnAdd(wxCommandEvent&)
	{
		for (long Row = -1;
			 (Row = Available->GetNextItem(Row, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED)) != -1;)
		{
			BoundActions.AddUniqueItem(AvailableActions(Available->GetItemData(Row)));
		}
		RefreshLists();
	}

	void OnRemove(wxCommandEvent&)
	{
		for (long Row = Bound->GetItemCount() - 1; Row >= 0; --Row)
		{
			if (Bound->GetItemState(Row, wxLIST_STATE_SELECTED) == wxLIST_STATE_SELECTED)
			{
				BoundActions.Remove(Bound->GetItemData(Row));
			}
		}
		RefreshLists();
	}

	wxListCtrl* Available;
	wxListCtrl* Bound;
	TArray<FInputKeyAction> AvailableActions;
	TArray<FInputKeyAction> BoundActions;
	DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(WxDlgUIEvent_MetaObject, wxDialog)
	EVT_BUTTON(AddBinding, WxDlgUIEvent_MetaObject::OnAdd)
	EVT_BUTTON(RemoveBinding, WxDlgUIEvent_MetaObject::OnRemove)
END_EVENT_TABLE()

USequenceObjectHelper* GetSequenceObjectHelper(const USequenceObject& Object)
{
	UClass* Class = LoadObject<UClass>(NULL, *Object.GetEdHelperClassName(), NULL, LOAD_NoWarn, NULL);
	return Class ? Cast<USequenceObjectHelper>(Class->GetDefaultObject()) : NULL;
}
}

void UUIEvent_MetaObjectHelper::OnDoubleClick(wxWindow* Parent, USequenceObject& Object) const
{
	UUIEvent_MetaObject& Event = *CastChecked<UUIEvent_MetaObject>(&Object);
	UUIState* State = Event.GetOwnerState();
	if (!State)
	{
		return;
	}

	WxDlgUIEvent_MetaObject Dialog(Parent, *State);
	if (Dialog.ShowModal() == wxID_OK)
	{
		FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("TransEditModifyInputEvents")));
		FScopedObjectStateChange StateChange(State);
		UBOOL bChanged = Event.SaveInputActions();
		const TArray<FInputKeyAction>& Bindings = Dialog.GetBindings();
		for (INT Index = State->StateInputActions.Num() - 1; Index >= 0; --Index)
		{
			const FInputKeyAction& Action = State->StateInputActions(Index);
			if (!Bindings.ContainsItem(Action))
			{
				State->RemoveInputAction(Action);
				bChanged = TRUE;
			}
		}
		for (INT Index = 0; Index < Bindings.Num(); ++Index)
		{
			const FInputKeyAction& Action = Bindings(Index);
			if (!State->StateInputActions.ContainsItem(Action))
			{
				State->AddInputAction(Action);
				bChanged = TRUE;
			}
		}
		Event.RebuildOutputLinks();
		if (!bChanged)
		{
			StateChange.CancelEdit();
			Transaction.Cancel();
		}
	}
}

namespace UE3::RetailUnrealEd
{
UClass* StaticClassSequenceObjectHelper() { return USequenceObjectHelper::StaticClass(); }
UClass* StaticClassUISequenceHelper() { return UUISequenceHelper::StaticClass(); }
UClass* StaticClassUISequenceObjectHelper() { return UUISequenceObjectHelper::StaticClass(); }
UClass* StaticClassUIEvent_MetaObjectHelper() { return UUIEvent_MetaObjectHelper::StaticClass(); }

void HandleSequenceObjectDoubleClick(UObject* Object, wxWindow* Parent)
{
	if (USequenceObject* SequenceObject = Cast<USequenceObject>(Object))
	{
		if (USequenceObjectHelper* Helper = GetSequenceObjectHelper(*SequenceObject))
		{
			Helper->OnDoubleClick(Parent, *SequenceObject);
		}
	}
}

UBOOL ShowSequenceObjectContextMenu(UObject* Object, FLinkedObjEdNotifyInterface& Editor)
{
	if (USequenceObject* SequenceObject = Cast<USequenceObject>(Object))
	{
		if (USequenceObjectHelper* Helper = GetSequenceObjectHelper(*SequenceObject))
		{
			if (Helper->GetClass() != USequenceObjectHelper::StaticClass())
			{
				Helper->ShowContextMenu(Editor);
				return TRUE;
			}
		}
	}
	return FALSE;
}
}
#endif
