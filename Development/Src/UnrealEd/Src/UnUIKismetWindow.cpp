#include "RetailEditorFrame.h"
#include "UIKismetWindow.h"
#include "UIComponent.h"
#include "UIEvent.h"
#include "UIObject.h"
#include "UISequence.h"
#include "UIState.h"
#include "DockingParent.h"
#include "Properties.h"
#include "ScopedTransaction.h"
#include "UnLinkedObjEditor.h"
#include "UnLinkedObjDrawUtils.h"

namespace UE3::RetailUnrealEd
{
namespace
{
enum
{
	ID_KISMET_SEQUENCES = wxID_HIGHEST + 1,
	ID_KISMET_OPEN_SEQUENCE,
	ID_KISMET_BREAK_LINKS
};

enum { MaxSequencePosition = 10000 };

UUISequence* GetWidgetSequence(const UUIScreenObject& Widget)
{
	return Widget.EventProvider ? Widget.EventProvider->EventContainer : NULL;
}

class FUIKismetTreeItem : public wxTreeItemData
{
public:
	explicit FUIKismetTreeItem(USequence* InSequence) : Sequence(InSequence) {}
	USequence* Sequence;
};

class WxKismet : public WxTrackableFrame, public FNotifyHook, public FLinkedObjEdNotifyInterface,
	public FSerializableObject, public FDockingParent
{
public:
	WxKismet(wxWindow& Parent, const TCHAR* InName)
		: WxTrackableFrame(&Parent, wxID_ANY, InName, wxDefaultPosition, wxDefaultSize,
			wxDEFAULT_FRAME_STYLE | wxFRAME_FLOAT_ON_PARENT | wxFRAME_NO_TASKBAR)
		, FDockingParent(this)
	{
		SetName(InName);
		PropertyWindow = new WxPropertyWindow;
		PropertyWindow->Create(this, this);
		Graph = new WxLinkedObjVCHolder(this, wxID_ANY, this);
		Graph->LinkedObjVC->Origin2D = FIntPoint(150, 300);
	}

	~WxKismet() override
	{
		PropertyWindow->NotifyHook = NULL;
	}

	void DrawObjects(FViewport*, FCanvas* Canvas) override
	{
		if (Sequence)
		{
			FLinkedObjViewportClient* View = Graph->LinkedObjVC;
			USequenceObject* MouseOver = Cast<USequenceObject>(View->MouseOverObject);
			USequenceOp* Op = Cast<USequenceOp>(MouseOver);
			const INT Index = Op ? Op->VisibleIndexToActualIndex(View->MouseOverConnType, View->MouseOverConnIndex)
				: INDEX_NONE;
			Sequence->DrawSequence(Canvas, SelectedObjects, MouseOver, View->MouseOverConnType,
				Index, appSeconds() - View->MouseOverTime);
		}
	}

	void UpdatePropertyWindow() override
	{
		TArray<UObject*> Objects;
		for (INT Index = 0; Index < SelectedObjects.Num(); ++Index)
		{
			Objects.AddItem(SelectedObjects(Index));
		}
		PropertyWindow->SetObjectArray(Objects, FALSE, TRUE, TRUE, FALSE);
	}

	void EmptySelection() override { SelectedObjects.Empty(); }
	INT GetNumSelected() const override { return SelectedObjects.Num(); }

	void AddToSelection(UObject* Object) override
	{
		if (USequenceObject* Node = Cast<USequenceObject>(Object))
		{
			SelectedObjects.AddUniqueItem(Node);
			Node->OnSelected();
		}
	}

	void RemoveFromSelection(UObject* Object) override { SelectedObjects.RemoveItem(Cast<USequenceObject>(Object)); }
	UBOOL IsInSelection(UObject* Object) const override { return SelectedObjects.ContainsItem(Cast<USequenceObject>(Object)); }

	void NotifyObjectsChanged() override
	{
		if (Sequence)
		{
			Sequence->MarkPackageDirty();
		}
		RefreshGraph();
	}

	void BeginTransactionOnSelected() override
	{
		GEditor->BeginTransaction(*LocalizeUnrealEd(TEXT("MoveSequenceObjects")));
		for (INT Index = 0; Index < SelectedObjects.Num(); ++Index)
		{
			SelectedObjects(Index)->Modify();
		}
	}

	void EndTransactionOnSelected() override
	{
		GEditor->EndTransaction();
		NotifyObjectsChanged();
	}

	void MoveSelectedObjects(INT DeltaX, INT DeltaY) override
	{
		for (INT Index = 0; Index < SelectedObjects.Num(); ++Index)
		{
			USequenceObject& Node = *SelectedObjects(Index);
			Node.ObjPosX = Clamp<INT>(Node.ObjPosX + DeltaX, -MaxSequencePosition, MaxSequencePosition);
			Node.ObjPosY = Clamp<INT>(Node.ObjPosY + DeltaY, -MaxSequencePosition, MaxSequencePosition);
		}
	}

	void SetSelectedConnector(FLinkedObjectConnector& Connector) override
	{
		ConnectorOp = Cast<USequenceOp>(Connector.ConnObj);
		ConnectorType = Connector.ConnType;
		ConnectorIndex = ConnectorOp ? ConnectorOp->VisibleIndexToActualIndex(ConnectorType, Connector.ConnIndex)
			: INDEX_NONE;
	}

	INT GetSelectedConnectorType() override { return ConnectorType; }
	FIntPoint GetSelectedConnLocation(FCanvas*) override
	{
		return ConnectorOp && ConnectorIndex != INDEX_NONE ?
			ConnectorOp->GetConnectionLocation(ConnectorType, ConnectorIndex) : FIntPoint(0, 0);
	}

	void MoveSelectedConnLocation(INT DeltaX, INT DeltaY) override
	{
		if (ConnectorOp && ConnectorIndex != INDEX_NONE)
		{
			ConnectorOp->MoveConnectionLocation(ConnectorType, ConnectorIndex, DeltaX, DeltaY);
		}
	}

	void SetSelectedConnectorMoving(UBOOL bMoving) override
	{
		if (ConnectorOp && ConnectorIndex != INDEX_NONE)
		{
			ConnectorOp->SetConnectorMoving(ConnectorType, ConnectorIndex, bMoving);
		}
	}

	UBOOL ShouldHighlightConnector(FLinkedObjectConnector& Connector) override
	{
		if (!ConnectorOp)
		{
			return TRUE;
		}
		if (Connector.ConnObj == ConnectorOp)
		{
			return FALSE;
		}
		return (ConnectorType == LOC_INPUT && Connector.ConnType == LOC_OUTPUT) ||
			(ConnectorType == LOC_OUTPUT && Connector.ConnType == LOC_INPUT);
	}

	FColor GetMakingLinkColor() override
	{
		return ConnectorOp && ConnectorType == LOC_VARIABLE && ConnectorOp->VariableLinks.IsValidIndex(ConnectorIndex)
			? ConnectorOp->GetVarConnectorColor(ConnectorIndex) : FColor(0, 0, 0);
	}

	void MakeConnectionToConnector(FLinkedObjectConnector& Connector) override
	{
		USequenceOp* Other = Cast<USequenceOp>(Connector.ConnObj);
		if (!ConnectorOp || !Other || !ShouldHighlightConnector(Connector))
		{
			return;
		}

		const INT OtherIndex = Other->VisibleIndexToActualIndex(Connector.ConnType, Connector.ConnIndex);
		USequenceOp* Out = ConnectorType == LOC_OUTPUT ? ConnectorOp : Other;
		USequenceOp* In = ConnectorType == LOC_OUTPUT ? Other : ConnectorOp;
		const INT OutIndex = ConnectorType == LOC_OUTPUT ? ConnectorIndex : OtherIndex;
		const INT InIndex = ConnectorType == LOC_OUTPUT ? OtherIndex : ConnectorIndex;
		if (!Out->OutputLinks.IsValidIndex(OutIndex) || !In->InputLinks.IsValidIndex(InIndex))
		{
			return;
		}
		TArray<FSeqOpOutputInputLink>& Links = Out->OutputLinks(OutIndex).Links;
		INT EmptyLink = INDEX_NONE;
		for (INT Index = 0; Index < Links.Num(); ++Index)
		{
			if (Links(Index).LinkedOp == In && Links(Index).InputLinkIdx == InIndex)
			{
				return;
			}
			if (!Links(Index).LinkedOp)
			{
				EmptyLink = Index;
			}
		}
		const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("MakeLogicConnection")));
		Out->Modify();
		const FSeqOpOutputInputLink Link(In, InIndex);
		if (EmptyLink == INDEX_NONE)
		{
			Links.AddItem(Link);
		}
		else
		{
			Links(EmptyLink) = Link;
		}
		Out->OnConnect(In, OutIndex);
		NotifyObjectsChanged();
	}

	void MakeConnectionToObject(UObject* Object) override
	{
		if (!ConnectorOp)
		{
			return;
		}
		if (ConnectorType == LOC_VARIABLE && ConnectorOp->VariableLinks.IsValidIndex(ConnectorIndex))
		{
			USequenceVariable* Variable = Cast<USequenceVariable>(Object);
			FSeqVarLink& Link = ConnectorOp->VariableLinks(ConnectorIndex);
			if (!Variable || !Link.SupportsVariableType(Variable->GetClass()) ||
				Link.LinkedVariables.Num() >= Link.MaxVars || Link.LinkedVariables.ContainsItem(Variable))
			{
				return;
			}
			const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("MakeLogicConnection")));
			ConnectorOp->Modify();
			Variable->Modify();
			Link.LinkedVariables.AddItem(Variable);
			Variable->OnConnect(ConnectorOp, ConnectorIndex);
			ConnectorOp->OnVariableConnect(Variable, ConnectorIndex);
			NotifyObjectsChanged();
		}
		else if (ConnectorType == LOC_EVENT && ConnectorOp->EventLinks.IsValidIndex(ConnectorIndex))
		{
			USequenceEvent* Event = Cast<USequenceEvent>(Object);
			FSeqEventLink& Link = ConnectorOp->EventLinks(ConnectorIndex);
			if (!Event || Link.LinkedEvents.ContainsItem(Event))
			{
				return;
			}
			const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("MakeEventConnection")));
			ConnectorOp->Modify();
			Event->Modify();
			Link.LinkedEvents.AddItem(Event);
			Event->OnConnect(ConnectorOp, ConnectorIndex);
			NotifyObjectsChanged();
		}
	}

	void AltClickConnector(FLinkedObjectConnector& Connector) override
	{
		SetSelectedConnector(Connector);
		BreakSelectedLinks();
	}

	void OpenConnectorOptionsMenu() override
	{
		wxMenu Menu;
		Menu.Append(ID_KISMET_BREAK_LINKS, *LocalizeUnrealEd(TEXT("BreakLink")));
		PopupMenu(&Menu);
	}

	void OpenObjectOptionsMenu() override
	{
		wxMenu Menu;
		if (SelectedObjects.Num() == 1 && SelectedObjects(0)->IsA(USequence::StaticClass()))
		{
			Menu.Append(ID_KISMET_OPEN_SEQUENCE, *LocalizeUnrealEd(TEXT("OpenSequence")));
		}
		Menu.Append(wxID_DELETE, *LocalizeUnrealEd(TEXT("Delete")));
		PopupMenu(&Menu);
	}

	void EdHandleKeyInput(FViewport* Viewport, FName Key, EInputEvent Event) override
	{
		if (Event != IE_Pressed || !Sequence)
		{
			return;
		}
		if (Key == KEY_Delete)
		{
			DeleteSelection();
		}
		else if (Viewport->KeyState(KEY_LeftControl) || Viewport->KeyState(KEY_RightControl))
		{
			if (Key == KEY_Z || Key == KEY_Y)
			{
				GEditor->Exec(Key == KEY_Z ? TEXT("TRANSACTION UNDO") : TEXT("TRANSACTION REDO"), *GLog);
			}
			else if (Key == KEY_A)
			{
				SelectedObjects = Sequence->SequenceObjects;
				UpdatePropertyWindow();
				RefreshGraph();
			}
		}
	}

	void NotifyPreChange(void*, UProperty*) override
	{
		GEditor->BeginTransaction(*LocalizeUnrealEd(TEXT("EditLinkedObj")));
		const TArray<UObject*>& Objects = PropertyWindow->GetObjects();
		for (INT Index = 0; Index < Objects.Num(); ++Index)
		{
			Objects(Index)->Modify();
		}
	}

	void NotifyPostChange(void*, UProperty*) override
	{
		GEditor->EndTransaction();
		NotifyObjectsChanged();
	}

	void Serialize(FArchive& Ar) override
	{
		if (!Ar.IsLoading() && !Ar.IsSaving())
		{
			Ar << Sequence << SelectedObjects << ConnectorOp;
		}
	}

protected:
	virtual void OnGraphStructureChanged() {}
	virtual void ChangeActiveSequence(USequence* NewSequence)
	{
		if (Sequence != NewSequence)
		{
			PropertyWindow->FinalizeValues();
			if (Sequence)
			{
				Sequence->UpdateConnectors();
			}
			Sequence = NewSequence;
			SelectedObjects.Empty();
			ConnectorOp = NULL;
			Graph->LinkedObjVC->MouseOverObject = NULL;
			if (Sequence)
			{
				Sequence->SetFlags(RF_Transactional);
				Sequence->UpdateConnectors();
				for (INT Index = 0; Index < Sequence->SequenceObjects.Num(); ++Index)
				{
					if (USequenceObject* Object = Sequence->SequenceObjects(Index))
					{
						Object->SetFlags(RF_Transactional);
					}
				}
				Graph->LinkedObjVC->Origin2D = FIntPoint(Sequence->DefaultViewX, Sequence->DefaultViewY);
				Graph->LinkedObjVC->Zoom2D = Clamp(Sequence->DefaultViewZoom,
					Graph->LinkedObjVC->MinZoom2D, Graph->LinkedObjVC->MaxZoom2D);
			}
			UpdatePropertyWindow();
		}
		RefreshGraph();
	}

	void ViewPosChanged() override
	{
		if (Sequence)
		{
			Sequence->DefaultViewX = Graph->LinkedObjVC->Origin2D.X;
			Sequence->DefaultViewY = Graph->LinkedObjVC->Origin2D.Y;
			Sequence->DefaultViewZoom = Graph->LinkedObjVC->Zoom2D;
		}
	}

	void RefreshGraph()
	{
		if (Graph->LinkedObjVC->Viewport)
		{
			Graph->LinkedObjVC->Viewport->Invalidate();
		}
	}

	void BreakSelectedLinks()
	{
		if (!ConnectorOp || !Sequence || ConnectorIndex == INDEX_NONE)
		{
			return;
		}
		const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("BreakLink")));
		ConnectorOp->Modify();
		if (ConnectorType == LOC_OUTPUT && ConnectorOp->OutputLinks.IsValidIndex(ConnectorIndex))
		{
			ConnectorOp->OutputLinks(ConnectorIndex).Links.Empty();
		}
		else if (ConnectorType == LOC_VARIABLE && ConnectorOp->VariableLinks.IsValidIndex(ConnectorIndex))
		{
			ConnectorOp->VariableLinks(ConnectorIndex).LinkedVariables.Empty();
		}
		else if (ConnectorType == LOC_EVENT && ConnectorOp->EventLinks.IsValidIndex(ConnectorIndex))
		{
			ConnectorOp->EventLinks(ConnectorIndex).LinkedEvents.Empty();
		}
		else if (ConnectorType == LOC_INPUT)
		{
			for (INT I = 0; I < Sequence->SequenceObjects.Num(); ++I)
			{
				if (USequenceOp* Op = Cast<USequenceOp>(Sequence->SequenceObjects(I)))
				{
					for (INT Output = 0; Output < Op->OutputLinks.Num(); ++Output)
					{
						TArray<FSeqOpOutputInputLink>& Links = Op->OutputLinks(Output).Links;
						for (INT ILink = Links.Num() - 1; ILink >= 0; --ILink)
						{
							if (Links(ILink).LinkedOp == ConnectorOp && Links(ILink).InputLinkIdx == ConnectorIndex)
							{
								Op->Modify();
								Links.Remove(ILink);
							}
						}
					}
				}
			}
		}
		NotifyObjectsChanged();
	}

	void DeleteSelection()
	{
		if (!Sequence)
		{
			return;
		}
		TArray<USequenceObject*> Deleting;
		for (INT Index = 0; Index < SelectedObjects.Num(); ++Index)
		{
			USequenceObject* Object = SelectedObjects(Index);
			if (Object->IsDeletable())
			{
				Deleting.AddItem(Object);
			}
		}
		if (!Deleting.Num())
		{
			return;
		}

		const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("Delete")));
		PropertyWindow->FinalizeValues();
		PropertyWindow->SetObject(NULL, FALSE, FALSE, FALSE, FALSE);
		Sequence->Modify();
		SelectedObjects.Empty();
		ConnectorOp = NULL;
		Graph->LinkedObjVC->MouseOverObject = NULL;
		Sequence->RemoveObjects(Deleting);
		NotifyObjectsChanged();
		OnGraphStructureChanged();
	}

	USequence* Sequence = NULL;
	TArray<USequenceObject*> SelectedObjects;
	WxPropertyWindow* PropertyWindow;
	WxLinkedObjVCHolder* Graph;
	USequenceOp* ConnectorOp = NULL;
	INT ConnectorType = LOC_INPUT;
	INT ConnectorIndex = INDEX_NONE;
};
}

class WxUIKismet final : public WxKismet, public FCallbackEventDevice
{
public:
	WxUIKismet(FUIKismetWindows& InOwner, wxWindow& Parent, UUIScreenObject& InWidget)
		: WxKismet(Parent, TEXT("UIKismet")), Owner(&InOwner), RootWidget(&InWidget)
	{
		Tree = new wxTreeCtrl(this, ID_KISMET_SEQUENCES, wxDefaultPosition, wxDefaultSize,
			wxTR_HAS_BUTTONS | wxTR_LINES_AT_ROOT | wxTR_SINGLE);
		AddDockingWindow(PropertyWindow, FDockingParent::DH_Bottom, *LocalizeUnrealEd(TEXT("Properties")));
		AddDockingWindow(Tree, FDockingParent::DH_Left, *LocalizeUnrealEd(TEXT("Sequences")));
		AddDockingWindow(Graph, FDockingParent::DH_None, NULL);
		LoadDockingLayout();
		FWindowUtil::LoadPosSize(TEXT("UIKismet_PosSize"), this, 256, 256, 1024, 768);
		RefreshHierarchy();
		GCallbackEvent->Register(CALLBACK_Undo, this);
		GCallbackEvent->Register(CALLBACK_PackageSaved, this);
		Layout();
	}

	~WxUIKismet() override
	{
		GCallbackEvent->UnregisterAll(this);
		if (Owner)
		{
			Owner->Windows.RemoveItem(this);
		}
		SaveDockingLayout();
		FWindowUtil::SavePosSize(TEXT("UIKismet_PosSize"), this);
	}

	void CloseView()
	{
		PropertyWindow->FinalizeValues();
		if (Owner)
		{
			Owner->Windows.RemoveItem(this);
			Owner = NULL;
		}
		Hide();
		Destroy();
	}

	const TCHAR* GetDockingParentName() const override { return TEXT("UIKismet"); }
	const INT GetDockingParentVersion() const override { return 0; }

	UUIScreenObject& GetRootWidget() const { return *RootWidget; }

	void Serialize(FArchive& Ar) override
	{
		WxKismet::Serialize(Ar);
		if (!Ar.IsLoading() && !Ar.IsSaving())
		{
			Ar << RootWidget;
		}
	}

	void RefreshHierarchy()
	{
		TSelectScope Events(*this);
		Tree->Freeze();
		Tree->DeleteAllItems();
		SequenceItems.Empty();
		const wxTreeItemId Root = Tree->AddRoot(*RootWidget->GetWidgetTag().ToString(),
			-1, -1, new FUIKismetTreeItem(GetWidgetSequence(*RootWidget)));
		AddWidgetSequences(*RootWidget, Root);
		Tree->Expand(Root);
		const wxTreeItemId* ActiveItem = Sequence ? SequenceItems.Find(Sequence) : NULL;
		Tree->SelectItem(ActiveItem ? *ActiveItem : Root);
		Tree->Thaw();
		ChangeActiveSequence(ActiveItem ? Sequence : GetWidgetSequence(*RootWidget));
	}

	void DoubleClickedObject(UObject* Object) override
	{
		if (USequence* Nested = Cast<USequence>(Object))
		{
			ChangeActiveSequence(Nested);
		}
	}

	void OpenNewObjectMenu() override
	{
		if (!Sequence)
		{
			return;
		}
		UUISequence* UISequence = Cast<UUISequence>(Sequence);
		UUIScreenObject* Widget = UISequence ? UISequence->GetOwner() : RootWidget;
		wxMenu Menu;
		TMap<FString, wxMenu*> SubMenus;
		const FName ValidityEvent(TEXT("IsValidUISequenceObject"));
		for (TObjectIterator<UClass> It; It; ++It)
		{
			UClass* Class = *It;
			if (!Class->IsChildOf(USequenceObject::StaticClass()) ||
				Class->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated))
			{
				continue;
			}
			USequenceObject* Defaults = Class->GetDefaultObject<USequenceObject>();
			UFunction* Predicate = Defaults->FindFunction(ValidityEvent);
			if (!Predicate)
			{
				continue;
			}
			struct { UUIScreenObject* TargetObject; UBOOL ReturnValue; } Parms{ Widget, FALSE };
			Defaults->ProcessEvent(Predicate, &Parms);
			if (!Parms.ReturnValue)
			{
				continue;
			}
			wxMenu* Category = &Menu;
			if (Defaults->ObjCategory.Len())
			{
				if (wxMenu** Existing = SubMenus.Find(Defaults->ObjCategory))
				{
					Category = *Existing;
				}
				else
				{
					Category = new wxMenu;
					Menu.Append(wxNewId(), *Defaults->ObjCategory, Category);
					SubMenus.Set(Defaults->ObjCategory, Category);
				}
			}
			const INT Id = wxNewId();
			Category->Append(Id, *Defaults->ObjName);
			NewClasses.Set(Id, Class);
		}
		if (Menu.GetMenuItemCount())
		{
			FLinkedObjViewportClient* View = Graph->LinkedObjVC;
			NewNodePosition = FIntPoint((View->NewX - View->Origin2D.X) / View->Zoom2D,
				(View->NewY - View->Origin2D.Y) / View->Zoom2D);
			PopupMenu(&Menu);
		}
		NewClasses.Empty();
	}

	void OnMenu(wxCommandEvent& Event)
	{
		UClass** NewClass = NewClasses.Find(Event.GetId());
		if (!NewClass || !Sequence)
		{
			Event.Skip();
			return;
		}
		FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("NewObject")));
		Sequence->Modify();
		USequenceObject* Node = ConstructObject<USequenceObject>(*NewClass, Sequence,
			NAME_None, RF_Transactional);
		Node->ObjPosX = NewNodePosition.X;
		Node->ObjPosY = NewNodePosition.Y;
		if (Sequence->AddSequenceObject(Node, FALSE))
		{
			Node->OnCreated();
			EmptySelection();
			AddToSelection(Node);
			UpdatePropertyWindow();
			NotifyObjectsChanged();
			OnGraphStructureChanged();
		}
		else
		{
			Transaction.Cancel();
		}
	}

	void Send(ECallbackEventType Event) override
	{
		if (Event == CALLBACK_Undo)
		{
			EmptySelection();
			UpdatePropertyWindow();
			RefreshHierarchy();
		}
	}

	void Send(ECallbackEventType Event, const FString&, UObject* Object) override
	{
		if (Event == CALLBACK_PackageSaved && Object == RootWidget->GetOutermost())
		{
			EnsureStateMetaObject(Cast<UUIStateSequence>(Sequence));
			RefreshGraph();
		}
	}

	void OnTreeSelection(wxTreeEvent& Event)
	{
		if (!bSelectingTree && Event.GetItem().IsOk())
		{
			if (FUIKismetTreeItem* Item = static_cast<FUIKismetTreeItem*>(Tree->GetItemData(Event.GetItem())))
			{
				if (Item->Sequence)
				{
					ChangeActiveSequence(Item->Sequence);
				}
			}
		}
	}

	void OnOpenSequence(wxCommandEvent&)
	{
		if (SelectedObjects.Num() == 1)
		{
			DoubleClickedObject(SelectedObjects(0));
		}
	}

	void OnDelete(wxCommandEvent&) { DeleteSelection(); }
	void OnBreakLinks(wxCommandEvent&) { BreakSelectedLinks(); }
	void OnClose(wxCloseEvent&) { CloseView(); }
	void OnSize(wxSizeEvent& Event) { RefreshGraph(); Event.Skip(); }

private:
	void OnGraphStructureChanged() override { RefreshHierarchy(); }

	struct TSelectScope
	{
		explicit TSelectScope(WxUIKismet& InEditor) : Editor(InEditor), Previous(InEditor.bSelectingTree)
		{
			Editor.bSelectingTree = TRUE;
		}
		~TSelectScope() { Editor.bSelectingTree = Previous; }
		WxUIKismet& Editor;
		UBOOL Previous;
	};

	static void EnsureStateMetaObject(UUIStateSequence* State)
	{
		if (State)
		{
			for (INT Index = 0; Index < State->SequenceObjects.Num(); ++Index)
			{
				if (Cast<UUIEvent_MetaObject>(State->SequenceObjects(Index)))
				{
					return;
				}
			}
			State->InitializeInputMetaObject();
		}
	}

	void ChangeActiveSequence(USequence* NewSequence) override
	{
		EnsureStateMetaObject(Cast<UUIStateSequence>(NewSequence));
		WxKismet::ChangeActiveSequence(NewSequence);
		if (Sequence)
		{
			SetTitle(*FString::Printf(TEXT("Kismet: %s"), *Sequence->GetSeqObjFullName()));
			if (const wxTreeItemId* Item = SequenceItems.Find(Sequence))
			{
				TSelectScope Events(*this);
				Tree->SelectItem(*Item);
				Tree->EnsureVisible(*Item);
			}
		}
	}

	void AddNestedSequenceItems(USequence& Parent, const wxTreeItemId& ParentItem)
	{
		for (INT Index = 0; Index < Parent.SequenceObjects.Num(); ++Index)
		{
			USequence* Nested = Cast<USequence>(Parent.SequenceObjects(Index));
			if (!Nested || Nested->IsA(UUISequence::StaticClass()) || SequenceItems.Find(Nested))
			{
				continue;
			}
			const wxTreeItemId Item = Tree->AppendItem(ParentItem, *Nested->ObjName,
				-1, -1, new FUIKismetTreeItem(Nested));
			SequenceItems.Set(Nested, Item);
			AddNestedSequenceItems(*Nested, Item);
		}
	}

	void AddWidgetSequences(UUIScreenObject& Widget, const wxTreeItemId& WidgetItem)
	{
		if (UUISequence* Global = GetWidgetSequence(Widget))
		{
			SequenceItems.Set(Global, WidgetItem);
			AddNestedSequenceItems(*Global, WidgetItem);
		}
		for (INT Index = 0; Index < Widget.InactiveStates.Num(); ++Index)
		{
			UUIState* State = Widget.InactiveStates(Index);
			if (State && State->StateSequence)
			{
				UUIStateSequence* StateSequence = State->StateSequence;
				EnsureStateMetaObject(StateSequence);
				const wxTreeItemId Item = Tree->AppendItem(WidgetItem, *State->GetName(),
					-1, -1, new FUIKismetTreeItem(StateSequence));
				SequenceItems.Set(StateSequence, Item);
				AddNestedSequenceItems(*StateSequence, Item);
			}
		}
		for (INT Index = 0; Index < Widget.Children.Num(); ++Index)
		{
			UUIObject* Child = Widget.Children(Index);
			const wxTreeItemId Item = Tree->AppendItem(WidgetItem, *Child->GetWidgetTag().ToString(),
				-1, -1, new FUIKismetTreeItem(GetWidgetSequence(*Child)));
			AddWidgetSequences(*Child, Item);
		}
	}

	FUIKismetWindows* Owner;
	UUIScreenObject* RootWidget;
	wxTreeCtrl* Tree;
	TMap<USequence*, wxTreeItemId> SequenceItems;
	TMap<INT, UClass*> NewClasses;
	FIntPoint NewNodePosition;
	UBOOL bSelectingTree = FALSE;
	DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(WxUIKismet, WxTrackableFrame)
	EVT_TREE_SEL_CHANGED(ID_KISMET_SEQUENCES, WxUIKismet::OnTreeSelection)
	EVT_MENU(ID_KISMET_OPEN_SEQUENCE, WxUIKismet::OnOpenSequence)
	EVT_MENU(wxID_DELETE, WxUIKismet::OnDelete)
	EVT_MENU(ID_KISMET_BREAK_LINKS, WxUIKismet::OnBreakLinks)
	EVT_MENU(wxID_ANY, WxUIKismet::OnMenu)
	EVT_SIZE(WxUIKismet::OnSize)
	EVT_CLOSE(WxUIKismet::OnClose)
END_EVENT_TABLE()

FUIKismetWindows::~FUIKismetWindows()
{
	CloseAll();
}

void FUIKismetWindows::Open(wxWindow& Parent, UUIScreenObject& Widget)
{
	for (INT Index = 0; Index < Windows.Num(); ++Index)
	{
		if (&Windows(Index)->GetRootWidget() == &Widget)
		{
			Windows(Index)->Show();
			Windows(Index)->Raise();
			return;
		}
	}
	if (Widget.EventProvider)
	{
		Widget.EventProvider->EnsureEventContainer();
		WxUIKismet* Window = new WxUIKismet(*this, Parent, Widget);
		Windows.AddItem(Window);
		Window->Show();
	}
}

void FUIKismetWindows::CloseAll()
{
	while (Windows.Num())
	{
		Windows.Last()->CloseView();
	}
}

void FUIKismetWindows::CloseForWidget(UUIScreenObject& Widget)
{
	for (INT Index = Windows.Num() - 1; Index >= 0; --Index)
	{
		WxUIKismet* Window = Windows(Index);
		for (UUIScreenObject* Parent = &Window->GetRootWidget(); Parent; Parent = Parent->GetParent())
		{
			if (Parent == &Widget)
			{
				Window->CloseView();
				break;
			}
		}
	}
}

void FUIKismetWindows::RefreshHierarchy()
{
	for (INT Index = 0; Index < Windows.Num(); ++Index)
	{
		Windows(Index)->RefreshHierarchy();
	}
}
}
