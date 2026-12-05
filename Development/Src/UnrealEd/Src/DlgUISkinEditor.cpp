#include "RetailEditorFrame.h"
#include "RetailGenericBrowserTypes.h"
#include "RetailUISceneManager.h"
#include "RetailUnrealEdEngine.h"
#include "EngineSoundClasses.h"
#include "FSerializableObject.h"
#include "Properties.h"
#include "ScopedTransaction.h"
#include "UISkin.h"
#include "UIState.h"
#include "UIStyle.h"
#include "UITexture.h"
#include "UnSelection.h"
#include "wx/choicdlg.h"
#include "wx/listbox.h"
#include "wx/notebook.h"
#include "wx/textdlg.h"

namespace UE3::RetailEngine
{
const TArray<FName>& GetUISoundCueNames(const UUIInteraction& Controller);
}

namespace
{
enum ESkinPage { SkinStyles, SkinGroups, SkinCursors, SkinSounds };
enum
{
	SkinPageBook = wxID_HIGHEST + 961,
	SkinResourceList,
	SkinStyleState,
	SkinStyleGroup,
	SkinCreate,
	SkinEdit,
	SkinReplace,
	SkinRename,
	SkinDelete
};

FString UIMessage(const TCHAR* Key)
{
	return Localize(TEXT("UI"), Key, TEXT("UnrealEd"));
}

FString PromptForName(wxWindow* Parent, const TCHAR* Caption, const FString& Initial)
{
	wxTextEntryDialog Prompt(Parent, *UIMessage(TEXT("DlgUISkinEditor_Name")), Caption, *Initial);
	return Prompt.ShowModal() == wxID_OK ? FString(Prompt.GetValue().c_str()).Trim().TrimTrailing() : FString();
}

UClass* const* StyleStates()
{
	static UClass* const Classes[] = {
		UUIState_Enabled::StaticClass(), UUIState_Disabled::StaticClass(), UUIState_Focused::StaticClass(),
		UUIState_Active::StaticClass(), UUIState_Pressed::StaticClass()
	};
	return Classes;
}
constexpr INT StyleStateCount = 5;

class WxDlgUISkinEditor : public wxDialog, public FNotifyHook, public FSerializableObject
{
public:
	WxDlgUISkinEditor(wxWindow* Parent, UUISkin& InSkin)
		: wxDialog(Parent, wxID_ANY, *UIMessage(TEXT("DlgUISkinEditor_Title")), wxDefaultPosition,
			wxDefaultSize, wxCAPTION | wxCLOSE_BOX | wxRESIZE_BORDER | wxSYSTEM_MENU),
		Skin(&InSkin)
	{
		Skin->SetFlags(RF_Transactional);
		Skin->Initialize();

		wxSplitterWindow* Splitter = new wxSplitterWindow(this, wxID_ANY);
		Pages = new wxNotebook(Splitter, SkinPageBook);
		const TCHAR* PageLabels[] = {
			TEXT("DlgUISkinEditor_Styles"), TEXT("DlgUISkinEditor_StyleGroups"),
			TEXT("DlgUISkinEditor_Cursors"), TEXT("DlgUISkinEditor_SoundCues")
		};
		for (INT Index = 0; Index < ARRAY_COUNT(PageLabels); ++Index)
		{
			wxPanel* Page = new wxPanel(Pages, wxID_ANY);
			wxBoxSizer* Column = new wxBoxSizer(wxVERTICAL);
			Lists[Index] = new wxListBox(Page, SkinResourceList);
			Column->Add(Lists[Index], 1, wxEXPAND);
			if (Index == SkinStyles)
			{
				States = new wxChoice(Page, SkinStyleState);
				for (INT State = 0; State < StyleStateCount; ++State)
					States->Append(*StyleStates()[State]->GetName());
				States->SetSelection(0);
				Column->Add(States, 0, wxEXPAND);
				Groups = new wxChoice(Page, SkinStyleGroup);
				Column->Add(Groups, 0, wxEXPAND);
			}
			Page->SetSizer(Column);
			Pages->AddPage(Page, *UIMessage(PageLabels[Index]));
		}

		Properties = new WxPropertyWindow;
		Properties->Create(Splitter, this);
		Splitter->SetMinimumPaneSize(1);
		INT Sash = 320;
		GConfig->GetInt(TEXT("DlgUISkinEditor"), TEXT("MainSplitterPos"), Sash, GEditorIni);
		Splitter->SplitVertically(Pages, Properties, Sash);
		MainSplitter = Splitter;

		wxBoxSizer* Layout = new wxBoxSizer(wxVERTICAL);
		Layout->Add(new wxStaticText(this, wxID_ANY, *FString::Printf(TEXT("%s: %s"),
			*UIMessage(TEXT("DlgUISkinEditor_Skin")), *Skin->GetPathName())), 0, wxALL, 5);
		Layout->Add(Splitter, 1, wxEXPAND | wxALL, 5);

		wxBoxSizer* Buttons = new wxBoxSizer(wxHORIZONTAL);
		Buttons->Add(new wxButton(this, SkinCreate, *UIMessage(TEXT("UIEditor_MenuItem_CreateStyle"))), 0, wxRIGHT, 5);
		Buttons->Add(new wxButton(this, SkinEdit, *UIMessage(TEXT("UIEditor_MenuItem_EditStyle"))), 0, wxRIGHT, 5);
		Buttons->Add(new wxButton(this, SkinReplace, *UIMessage(TEXT("UIEditor_MenuItem_ReplaceStyle"))), 0, wxRIGHT, 5);
		Buttons->Add(new wxButton(this, SkinRename, *UIMessage(TEXT("DlgUISkinEditor_Rename"))), 0, wxRIGHT, 5);
		Buttons->Add(new wxButton(this, SkinDelete, *LocalizeUnrealEd(TEXT("Delete"))), 0, wxRIGHT, 5);
		Buttons->Add(new wxButton(this, wxID_CLOSE, *LocalizeUnrealEd(TEXT("Close"))), 0);
		Layout->Add(Buttons, 0, wxALL | wxALIGN_RIGHT, 5);
		SetSizer(Layout);

		FWindowUtil::LoadPosSize(TEXT("DlgUISkinEditor"), this, 256, 256, 850, 590);
		RefreshResources();
	}

	~WxDlgUISkinEditor() override
	{
		Properties->NotifyHook = NULL;
		GConfig->SetInt(TEXT("DlgUISkinEditor"), TEXT("MainSplitterPos"), MainSplitter->GetSashPosition(), GEditorIni);
		FWindowUtil::SavePosSize(TEXT("DlgUISkinEditor"), this);
	}

	void Serialize(FArchive& Ar) override { Ar << Skin; }

	void NotifyPostChange(void*, UProperty*) override
	{
		if (Page() == SkinStyles)
			CommitSkinChange(SelectedStyle());
		else
			CommitSkinChange(NULL);
	}

	void NotifyExec(void* Source, const TCHAR* Command) override { GUnrealEd->NotifyExec(Source, Command); }

private:
	INT Page() const { return Pages->GetSelection(); }
	INT Selection() const { return Lists[Page()]->GetSelection(); }

	UUIStyle* SelectedStyle() const
	{
		const INT Index = Lists[SkinStyles]->GetSelection();
		return Styles.IsValidIndex(Index) ? Styles(Index) : NULL;
	}

	UClass* SelectedState() const
	{
		return StyleStates()[Max(0, States->GetSelection())];
	}

	void CommitSkinChange(UUIStyle* Style)
	{
		Skin->MarkPackageDirty();
		Skin->Initialize();
		if (UUISceneManager* Manager = UE3::RetailUnrealEd::GetUISceneManager())
		{
			if (Manager->ActiveSkin == Skin)
				Manager->ChangeActiveSkin(Skin);
		}
		if (Style)
			GCallbackEvent->Send(CALLBACK_UIEditor_StyleModified, Style);
	}

	void RefreshResources(UUIStyle* Selected = NULL)
	{
		if (!Selected)
			Selected = SelectedStyle();
		const INT GroupIndex = Lists[SkinGroups]->GetSelection();
		const INT CursorIndex = Lists[SkinCursors]->GetSelection();
		const INT SoundIndex = Lists[SkinSounds]->GetSelection();
		for (wxListBox* List : Lists)
			List->Clear();

		Skin->GetAvailableStyles(Styles, TRUE);
		for (INT Index = 0; Index < Styles.Num(); ++Index)
			Lists[SkinStyles]->Append(*Styles(Index)->GetDisplayName());

		Skin->GetStyleGroups(StyleGroups, TRUE);
		Groups->Clear();
		Groups->Append(TEXT(""));
		for (INT Index = 0; Index < StyleGroups.Num(); ++Index)
		{
			Lists[SkinGroups]->Append(*StyleGroups(Index));
			Groups->Append(*StyleGroups(Index));
		}

		CursorNames.Empty();
		for (TMap<FName,FUIMouseCursor>::TConstIterator It(Skin->GetLocalCursorResources()); It; ++It)
		{
			CursorNames.AddItem(It.Key());
			Lists[SkinCursors]->Append(*It.Key().ToString());
		}

		Skin->GetSkinSoundCues(Sounds);
		for (INT Index = 0; Index < Sounds.Num(); ++Index)
			Lists[SkinSounds]->Append(*Sounds(Index).SoundName.ToString());

		SetListSelection(SkinStyles, Max(0, Styles.FindItemIndex(Selected)));
		SetListSelection(SkinGroups, GroupIndex);
		SetListSelection(SkinCursors, CursorIndex);
		SetListSelection(SkinSounds, SoundIndex);
		RefreshSelection();
	}

	void SetListSelection(INT List, INT Index)
	{
		if (Lists[List]->GetCount())
			Lists[List]->SetSelection(Clamp(Index, 0, static_cast<INT>(Lists[List]->GetCount()) - 1));
	}

	void RefreshSelection()
	{
		Properties->bReadOnly = TRUE;
		UObject* Object = NULL;
		const INT Index = Selection();
		if (Page() == SkinStyles)
		{
			States->Enable(Index != wxNOT_FOUND);
			Groups->Enable(FALSE);
			if (UUIStyle* Style = SelectedStyle())
			{
				Groups->SetSelection(StyleGroups.FindItemIndex(Style->StyleGroupName) + 1);
				Groups->Enable(Style->GetOuter() == Skin);
				Object = Style->GetStyleForStateByClass(SelectedState());
				Properties->bReadOnly = Style->GetOuter() != Skin || !Object || Object->GetOuter() != Style;
			}
		}
		else if (Page() == SkinCursors && CursorNames.IsValidIndex(Index))
		{
			Object = Skin->GetCursorResource(CursorNames(Index));
			Properties->bReadOnly = Object && Object->GetOuter() != Skin;
		}
		else if (Page() == SkinSounds && Sounds.IsValidIndex(Index))
		{
			Object = Sounds(Index).SoundToPlay;
		}
		Properties->SetObject(Object, TRUE, TRUE, TRUE, FALSE);
	}

	void OnPageChanged(wxNotebookEvent& Event)
	{
		if (Properties && Page() != wxNOT_FOUND)
			RefreshSelection();
		Event.Skip();
	}

	void OnSelection(wxCommandEvent&) { RefreshSelection(); }
	void OnCloseButton(wxCommandEvent&) { Close(); }
	void OnClose(wxCloseEvent&) { Destroy(); }

	void OnAssignGroup(wxCommandEvent& Event)
	{
		UUIStyle* Style = SelectedStyle();
		if (!Style || Style->GetOuter() != Skin || Event.GetSelection() < 0)
			return;
		const FScopedTransaction Transaction(*UIMessage(TEXT("UIEditor_MenuItem_EditStyle")));
		Style->Modify();
		Style->StyleGroupName = Event.GetSelection() > 0 ? StyleGroups(Event.GetSelection() - 1) : FString();
		CommitSkinChange(Style);
	}

	UUIStyle* MakeStyle(UUIStyle* Source, UBOOL bReplace)
	{
		if (bReplace && (!Source || Source->GetOuter() == Skin))
			return NULL;

		FString Name = bReplace ? Source->StyleTag.ToString()
			: PromptForName(this, *UIMessage(TEXT("UIEditor_MenuItem_CreateStyle")), FString());
		if (!Name.Len())
			return NULL;
		const FName Tag(*Name);
		if (!bReplace && Skin->FindStyle(Tag))
			return NULL;

		UClass* StyleDataClass = Source ? Source->StyleDataClass : NULL;
		if (!StyleDataClass)
		{
			wxArrayString Types;
			UClass* DataClasses[] = {
				UUIStyle_Text::StaticClass(), UUIStyle_Image::StaticClass(), UUIStyle_Combo::StaticClass()
			};
			for (UClass* Class : DataClasses)
				Types.Add(*Class->GetName());
			wxSingleChoiceDialog Dialog(this, *UIMessage(TEXT("DlgUISkinEditor_Style")),
				*UIMessage(TEXT("UIEditor_MenuItem_CreateStyle")), Types);
			if (Dialog.ShowModal() != wxID_OK)
				return NULL;
			StyleDataClass = DataClasses[Dialog.GetSelection()];
		}

		const FScopedTransaction Transaction(*UIMessage(bReplace ? TEXT("TransReplaceStyle") : TEXT("TransCreateStyle")));
		UUIStyle* Style = ConstructObject<UUIStyle>(UUIStyle::StaticClass(), Skin, NAME_None,
			RF_Public | RF_Transactional, bReplace ? Source : NULL);
		Style->StyleTag = Tag;
		Style->StyleName = bReplace ? FString(Source->StyleName) : Name;
		Style->StyleID = bReplace ? Source->StyleID : appCreateGuid();
		Style->StyleDataClass = StyleDataClass;
		if (Source)
			Style->StyleGroupName = Source->StyleGroupName;
		for (INT Index = 0; Index < StyleStateCount; ++Index)
		{
			UClass* State = StyleStates()[Index];
			UUIStyle_Data* SourceData = Source ? Source->GetStyleForStateByClass(State) : NULL;
			if (SourceData || Index == 0)
				Style->AddNewStyleData(State->GetDefaultObject(), SourceData);
		}
		if (!Skin->AddStyle(Style))
			return NULL;
		CommitSkinChange(Style);
		return Style;
	}

	void EditStyles(INT Command)
	{
		UUIStyle* Style = SelectedStyle();
		if (Command == SkinCreate || Command == SkinReplace)
		{
			if (UUIStyle* NewStyle = MakeStyle(Style, Command == SkinReplace))
				RefreshResources(NewStyle);
			return;
		}

		if (!Style || Style->GetOuter() != Skin)
			return;
		const FScopedTransaction Transaction(*UIMessage(TEXT("UIEditor_MenuItem_EditStyle")));
		switch (Command)
		{
		case SkinEdit:
			if (UUIStyle_Data* Current = Style->GetStyleForStateByClass(SelectedState()))
			{
				if (Current->GetOuter() != Style)
					Style->AddNewStyleData(SelectedState()->GetDefaultObject(), Current);
			}
			else
			{
				Style->AddNewStyleData(SelectedState()->GetDefaultObject());
			}
			CommitSkinChange(Style);
			break;
		case SkinRename:
			{
				const FString Name = PromptForName(this, *UIMessage(TEXT("DlgUISkinEditor_Rename")), Style->StyleName);
				if (Name.Len() && Name != Style->StyleName)
				{
					Style->Modify();
					Style->StyleName = Name;
					CommitSkinChange(Style);
				}
			}
			break;
		case SkinDelete:
			if (appMsgf(AMT_YesNo, *UIMessage(TEXT("UIEditor_MenuItem_DeleteStyle"))) && Skin->RemoveStyle(Style))
			{
				CommitSkinChange(Style);
				Style = NULL;
			}
			break;
		}
		RefreshResources(Style);
	}

	void EditGroups(INT Command)
	{
		const INT Index = Selection();
		const FString OldName = StyleGroups.IsValidIndex(Index) ? StyleGroups(Index) : FString();
		if (Command != SkinCreate && (!OldName.Len() || Skin->IsInheritedGroupName(OldName)))
			return;

		const FScopedTransaction Transaction(*UIMessage(TEXT("DlgUISkinEditor_StyleGroups")));
		UBOOL Changed = FALSE;
		if (Command == SkinCreate)
		{
			const FString Name = PromptForName(this, *UIMessage(TEXT("DlgUISkinEditor_StyleGroups")), FString());
			Changed = Skin->AddStyleGroupName(Name);
		}
		else if (Command == SkinRename || Command == SkinEdit)
		{
			const FString Name = PromptForName(this, *UIMessage(TEXT("DlgUISkinEditor_Rename")), OldName);
			if (Name.Len() && Skin->FindStyleGroupIndex(Name) == INDEX_NONE)
				Changed = Skin->RenameStyleGroup(OldName, Name);
		}
		else if (Command == SkinDelete)
			Changed = Skin->RemoveStyleGroupName(OldName);

		if (Changed)
		{
			CommitSkinChange(NULL);
			RefreshResources();
		}
	}

	void EditCursors(INT Command)
	{
		const INT Index = Selection();
		const FName OldName = CursorNames.IsValidIndex(Index) ? CursorNames(Index) : NAME_None;
		if (Command != SkinCreate && OldName == NAME_None)
			return;

		const FScopedTransaction Transaction(*UIMessage(TEXT("DlgUISkinEditor_Cursors")));
		UBOOL Changed = FALSE;
		if (Command == SkinDelete)
			Changed = Skin->RemoveCursorResource(OldName);
		else if (Command == SkinRename)
		{
			const FString Name = PromptForName(this, *UIMessage(TEXT("DlgUISkinEditor_RenameCursor")), OldName.ToString());
			if (Name.Len())
				Changed = Skin->RenameCursorResource(OldName, FName(*Name));
		}
		else if (Command == SkinCreate || Command == SkinEdit || Command == SkinReplace)
		{
			const FString Name = Command == SkinCreate
				? PromptForName(this, *UIMessage(TEXT("UIEditor_MenuItem_AddCursor")), FString())
				: OldName.ToString();
			if (!Name.Len())
				return;
			const FName CursorName(*Name);
			const FUIMouseCursor* Existing = Skin->GetLocalCursorResources().Find(CursorName);
			if (Command == SkinCreate && Existing)
				return;
			USurface* Texture = GEditor->GetSelectedObjects()->GetTop<USurface>();
			if (!Texture && Existing && Existing->Cursor)
				Texture = Existing->Cursor->ImageTexture;
			if (!Texture)
				return;

			wxArrayString ImageLabels;
			TArray<FName> ImageStyles;
			for (INT StyleIndex = 0; StyleIndex < Styles.Num(); ++StyleIndex)
			{
				UUIStyle* Style = Styles(StyleIndex);
				if (Cast<UUIStyle_Image>(Style->GetStyleForStateByClass(StyleStates()[0])))
				{
					ImageLabels.Add(*Style->GetDisplayName());
					ImageStyles.AddItem(Style->StyleTag);
				}
			}
			if (!ImageStyles.Num())
				return;
			wxSingleChoiceDialog Choose(this, *UIMessage(TEXT("DlgUISkinEditor_Style")),
				*UIMessage(TEXT("UIEditor_MenuItem_EditCursor")), ImageLabels);
			if (Choose.ShowModal() != wxID_OK)
				return;
			FUIMouseCursor Cursor;
			Cursor.CursorStyle = ImageStyles(Choose.GetSelection());
			Cursor.Cursor = ConstructObject<UUITexture>(UUITexture::StaticClass(), Skin, NAME_None, RF_Public | RF_Transactional);
			Cursor.Cursor->ImageTexture = Texture;
			Changed = Skin->AddCursorResource(CursorName, Cursor);
		}
		if (Changed)
		{
			CommitSkinChange(NULL);
			RefreshResources();
		}
	}

	void EditSounds(INT Command)
	{
		const INT Index = Selection();
		const FName OldName = Sounds.IsValidIndex(Index) ? Sounds(Index).SoundName : NAME_None;
		if (Command != SkinCreate && OldName == NAME_None)
			return;
		const FScopedTransaction Transaction(*UIMessage(TEXT("DlgUISkinEditor_SoundCues")));
		UBOOL Changed = FALSE;
		if (Command == SkinDelete)
			Changed = Skin->RemoveUISoundCue(OldName);
		else if (Command == SkinEdit || Command == SkinReplace || Command == SkinCreate || Command == SkinRename)
		{
			USoundCue* Sound = Command == SkinRename ? Sounds(Index).SoundToPlay : GEditor->GetSelectedObjects()->GetTop<USoundCue>();
			if (!Sound)
				return;
			if (Command == SkinCreate || Command == SkinRename)
			{
				const UUIInteraction* Controller = UUIRoot::GetCurrentUIController();
				if (!Controller)
					Controller = UUIRoot::GetDefaultUIController();
				if (!Controller)
					return;

				TArray<FName> Unassigned;
				wxArrayString Labels;
				const TArray<FName>& CueNames = UE3::RetailEngine::GetUISoundCueNames(*Controller);
				for (INT CueIndex = 0; CueIndex < CueNames.Num(); ++CueIndex)
				{
					USoundCue* Existing = NULL;
					if (!Skin->GetUISoundCue(CueNames(CueIndex), Existing))
					{
						Unassigned.AddItem(CueNames(CueIndex));
						Labels.Add(*CueNames(CueIndex).ToString());
					}
				}
				if (!Unassigned.Num())
					return;
				wxSingleChoiceDialog Choose(this, *UIMessage(TEXT("DlgUISkinEditor_Name")),
					*UIMessage(TEXT("DlgUISkinEditor_SoundCues")), Labels);
				if (Choose.ShowModal() != wxID_OK)
					return;
				const FName NewName = Unassigned(Choose.GetSelection());
				Changed = Skin->AddUISoundCue(NewName, Sound);
				if (Changed && Command == SkinRename)
					Skin->RemoveUISoundCue(OldName);
			}
			else
				Changed = Skin->AddUISoundCue(OldName, Sound);
		}
		if (Changed)
		{
			CommitSkinChange(NULL);
			RefreshResources();
		}
	}

	void OnCommand(wxCommandEvent& Event)
	{
		switch (Page())
		{
		case SkinStyles: EditStyles(Event.GetId()); break;
		case SkinGroups: EditGroups(Event.GetId()); break;
		case SkinCursors: EditCursors(Event.GetId()); break;
		case SkinSounds: EditSounds(Event.GetId()); break;
		}
	}

	UUISkin* Skin;
	wxNotebook* Pages = NULL;
	wxListBox* Lists[4] = {};
	wxChoice* States = NULL;
	wxChoice* Groups = NULL;
	wxSplitterWindow* MainSplitter = NULL;
	WxPropertyWindow* Properties = NULL;
	TArray<UUIStyle*> Styles;
	TArray<FString> StyleGroups;
	TArray<FName> CursorNames;
	TArray<FUISoundCue> Sounds;
	DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(WxDlgUISkinEditor, wxDialog)
	EVT_NOTEBOOK_PAGE_CHANGED(SkinPageBook, WxDlgUISkinEditor::OnPageChanged)
	EVT_LISTBOX(SkinResourceList, WxDlgUISkinEditor::OnSelection)
	EVT_CHOICE(SkinStyleState, WxDlgUISkinEditor::OnSelection)
	EVT_CHOICE(SkinStyleGroup, WxDlgUISkinEditor::OnAssignGroup)
	EVT_BUTTON(SkinCreate, WxDlgUISkinEditor::OnCommand)
	EVT_BUTTON(SkinEdit, WxDlgUISkinEditor::OnCommand)
	EVT_BUTTON(SkinReplace, WxDlgUISkinEditor::OnCommand)
	EVT_BUTTON(SkinRename, WxDlgUISkinEditor::OnCommand)
	EVT_BUTTON(SkinDelete, WxDlgUISkinEditor::OnCommand)
	EVT_BUTTON(wxID_CLOSE, WxDlgUISkinEditor::OnCloseButton)
	EVT_CLOSE(WxDlgUISkinEditor::OnClose)
END_EVENT_TABLE()
}

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UGenericBrowserType_UISkin : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_UISkin,UGenericBrowserType,0,UnrealEd)

	void Init() override
	{
		SupportInfo.AddItem(FGenericBrowserTypeInfo(UUISkin::StaticClass(), FColor(15,125,150), this));
	}

	UBOOL ShowObjectEditor(UObject* Object) override
	{
		UUISkin* Skin = Cast<UUISkin>(Object);
		if (!Skin)
			return FALSE;
		(new WxDlgUISkinEditor(GApp->EditorFrame, *Skin))->Show(TRUE);
		return TRUE;
	}
};

IMPLEMENT_CLASS(UGenericBrowserType_UISkin);
static_assert(sizeof(UGenericBrowserType_UISkin) == 0x58);

namespace UE3::RetailUnrealEd
{
UClass* StaticClassGenericBrowserType_UISkin() { return UGenericBrowserType_UISkin::StaticClass(); }
}
