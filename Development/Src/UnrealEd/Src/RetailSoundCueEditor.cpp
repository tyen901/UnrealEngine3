#include "RetailEditorFrame.h"
#include "RetailSoundCueEditor.h"
#include "RetailUnrealEdEngine.h"
#include "DockingParent.h"
#include "UnLinkedObjEditor.h"
#include "UnLinkedObjDrawUtils.h"
#include "Properties.h"
#include "ScopedTransaction.h"
#include "EngineSoundClasses.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class USoundNodeHelper : public UObject
{
	DECLARE_CLASS(USoundNodeHelper,UObject,0,UnrealEd)
	NO_DEFAULT_CONSTRUCTOR(USoundNodeHelper)
	virtual void OnDoubleClick(const class WxSoundCueEditor* Editor, USoundNode* Node) const {}
};
IMPLEMENT_CLASS(USoundNodeHelper)
static_assert(sizeof(USoundNodeHelper) == 0x3c);

namespace UE3::RetailUnrealEd
{
UClass* StaticClassSoundNodeHelper() { return USoundNodeHelper::StaticClass(); }
}

namespace
{
enum ESoundCueEditorCommand
{
	PlayCue = wxID_HIGHEST + 1,
	PlayNode,
	Stop,
	AddInput,
	RemoveInput,
	BreakLink,
	AddSelectedWaves,
	DeleteNodes,
	FirstNodeClass,
	LastNodeClass = FirstNodeClass + 255,
};

class WxRetailSoundCueEditor : public WxTrackableFrame, public FNotifyHook,
	public FLinkedObjEdNotifyInterface, public FSerializableObject, public FDockingParent
{
public:
	WxRetailSoundCueEditor(wxWindow* Parent, USoundCue* InCue)
		: WxTrackableFrame(Parent, wxID_ANY, TEXT("SoundCueEditor"), wxDefaultPosition, wxDefaultSize,
			wxDEFAULT_FRAME_STYLE | (Parent ? wxFRAME_FLOAT_ON_PARENT : 0) | wxFRAME_NO_TASKBAR)
		, FDockingParent(this)
		, Cue(InCue)
	{
		Cue->SetFlags(RF_Transactional);
		SetTitle(*FString::Printf(LocalizeSecure(LocalizeUnrealEd(TEXT("SoundCueEditorCaption_F")), *Cue->GetPathName())));
		SetName(TEXT("SoundCueEditor"));
		FWindowUtil::LoadPosSize(TEXT("SoundCueEditor_PosSize"), this, 256, 256, 1024, 768);
		PropertyWindow = new WxPropertyWindow;
		PropertyWindow->Create(this, this);
		WxLinkedObjVCHolder* Graph = new WxLinkedObjVCHolder(this, wxID_ANY, this);
		LinkedObjVC = Graph->LinkedObjVC;
		LinkedObjVC->Origin2D = FIntPoint(150, 300);

		AddDockingWindow(PropertyWindow, FDockingParent::DH_Bottom, *LocalizeUnrealEd(TEXT("Properties")));
		AddDockingWindow(Graph, FDockingParent::DH_None, NULL);
		LoadDockingLayout();
		BackgroundTexture = LoadObject<UTexture2D>(NULL, TEXT("EditorMaterials.SoundCueBackground"), NULL, LOAD_NoWarn, NULL);

		wxMenu* PreviewMenu = new wxMenu;
		PreviewMenu->Append(PlayCue, *LocalizeUnrealEd(TEXT("PlaySoundCue")));
		PreviewMenu->Append(PlayNode, *LocalizeUnrealEd(TEXT("PlaySoundNode")));
		PreviewMenu->Append(Stop, *LocalizeUnrealEd(TEXT("Stop")));
		wxMenuBar* MenuBar = new wxMenuBar;
		MenuBar->Append(PreviewMenu, *LocalizeUnrealEd(TEXT("Preview")));
		AppendWindowMenu(MenuBar);
		SetMenuBar(MenuBar);
		UpdatePropertyWindow();
	}

	~WxRetailSoundCueEditor() override
	{
		SaveDockingLayout();
		FWindowUtil::SavePosSize(TEXT("SoundCueEditor_PosSize"), this);
		PropertyWindow->NotifyHook = NULL;
	}

	const TCHAR* GetDockingParentName() const override { return TEXT("SoundCueEditor"); }
	const INT GetDockingParentVersion() const override { return 0; }

	void Serialize(FArchive& Ar) override
	{
		if (!Ar.IsLoading() && !Ar.IsSaving())
		{
			Ar << BackgroundTexture << Cue << SelectedNodes << ConnectorObject << NodeClasses;
		}
	}

	void DrawObjects(FViewport* Viewport, FCanvas* Canvas) override
	{
		if (BackgroundTexture)
		{
			Canvas->PushAbsoluteTransform(FMatrix::Identity);
			Clear(Canvas, FColor(161, 161, 161));

			const INT Width = Viewport->GetSizeX();
			const INT Height = Viewport->GetSizeY();
			const INT Edge = Width - BackgroundTexture->SizeX;
			DrawTile(Canvas, Edge, 0, BackgroundTexture->SizeX, Height,
				0.f, 0.f, 1.f, 1.f, FLinearColor::White, BackgroundTexture->Resource);
			if (Edge > 0)
			{
				DrawTile(Canvas, 0, 0, Edge, Height, 0.f, 0.f, 0.1f, 0.1f,
					FLinearColor::White, BackgroundTexture->Resource);
			}
			Canvas->PopTransform();
		}
		Cue->DrawCue(Canvas, SelectedNodes);
	}

	void UpdatePropertyWindow() override
	{
		TArray<UObject*> Objects;
		for (INT Index = 0; Index < SelectedNodes.Num(); ++Index)
		{
			Objects.AddItem(SelectedNodes(Index));
		}
		if (Objects.Num())
		{
			PropertyWindow->SetObjectArray(Objects, TRUE, TRUE, TRUE, FALSE);
		}
		else
		{
			PropertyWindow->SetObject(Cue, TRUE, TRUE, TRUE, FALSE);
		}
	}

	void EmptySelection() override { SelectedNodes.Empty(); }
	INT GetNumSelected() const override { return SelectedNodes.Num(); }

	void AddToSelection(UObject* Object) override
	{
		if (USoundNode* Node = Cast<USoundNode>(Object))
		{
			SelectedNodes.AddUniqueItem(Node);
		}
	}

	void RemoveFromSelection(UObject* Object) override
	{
		SelectedNodes.RemoveItem(Cast<USoundNode>(Object));
	}

	UBOOL IsInSelection(UObject* Object) const override
	{
		return SelectedNodes.ContainsItem(Cast<USoundNode>(Object));
	}

	void SetSelectedConnector(FLinkedObjectConnector& Connector) override
	{
		ConnectorObject = Connector.ConnObj;
		ConnectorType = Connector.ConnType;
		ConnectorIndex = Connector.ConnIndex;
	}

	INT GetSelectedConnectorType() override { return ConnectorType; }

	FIntPoint GetSelectedConnLocation(FCanvas* Canvas) override
	{
		USoundNode* Node = Cast<USoundNode>(ConnectorObject);
		FSoundNodeEditorData* Data = Node ? Cue->EditorData.Find(Node) : NULL;
		return Data ? Node->GetConnectionLocation(Canvas, ConnectorType, ConnectorIndex, *Data) : FIntPoint(0, 0);
	}

	void MakeConnectionToConnector(FLinkedObjectConnector& Connector) override
	{
		if (!ConnectorObject || Connector.ConnObj == ConnectorObject || Connector.ConnType == ConnectorType)
		{
			return;
		}
		const UBOOL bFromInput = ConnectorType == LOC_INPUT;
		UObject* ParentObject = bFromInput ? ConnectorObject : Connector.ConnObj;
		USoundNode* Child = Cast<USoundNode>(bFromInput ? Connector.ConnObj : ConnectorObject);
		if (!Child)
		{
			return;
		}
		if (ParentObject == Cue)
		{
			const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("SoundCueEditorMakeConnectionToConnector")));
			Cue->Modify();
			Cue->FirstNode = Child;
			NotifyObjectsChanged();
			return;
		}
		USoundNode* Parent = Cast<USoundNode>(ParentObject);
		const INT Input = bFromInput ? ConnectorIndex : Connector.ConnIndex;
		if (!Parent || !Parent->ChildNodes.IsValidIndex(Input))
		{
			return;
		}
		TArray<USoundNode*> Descendants;
		Child->GetAllNodes(Descendants);
		if (Descendants.ContainsItem(Parent))
		{
			appMsgf(AMT_OK, *LocalizeUnrealEd(TEXT("Error_PBLoopDetected")));
			return;
		}
		const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("SoundCueEditorMakeConnectionToConnector")));
		Cue->Modify();
		Parent->SetFlags(RF_Transactional);
		Parent->Modify();
		Parent->ChildNodes(Input) = Child;
		Parent->PostEditChange();
		NotifyObjectsChanged();
	}

	void AltClickConnector(FLinkedObjectConnector& Connector) override
	{
		SetSelectedConnector(Connector);
		BreakSelectedLink();
	}

	void OpenNewObjectMenu() override
	{
		NodeClasses.Empty();
		wxMenu Menu;
		Menu.Append(AddSelectedWaves, *LocalizeUnrealEd(TEXT("SoundCueEditorNewWave")));
		Menu.AppendSeparator();
		for (TObjectIterator<UClass> It; It && NodeClasses.Num() <= LastNodeClass - FirstNodeClass; ++It)
		{
			if (It->IsChildOf(USoundNode::StaticClass()) && !It->IsChildOf(USoundNodeWave::StaticClass()) &&
				!It->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_HideDropDown))
			{
				const INT Index = NodeClasses.AddItem(*It);
				Menu.Append(FirstNodeClass + Index, *It->GetDescription());
			}
		}
		PopupMenu(&Menu);
	}

	void OpenObjectOptionsMenu() override
	{
		wxMenu Menu;
		Menu.Append(PlayNode, *LocalizeUnrealEd(TEXT("PlaySoundNode")));
		Menu.Append(AddInput, *LocalizeUnrealEd(TEXT("SoundCueEditorAddInput")));
		Menu.Append(DeleteNodes, *LocalizeUnrealEd(TEXT("Delete")));
		PopupMenu(&Menu);
	}

	void OpenConnectorOptionsMenu() override
	{
		wxMenu Menu;
		Menu.Append(BreakLink, *LocalizeUnrealEd(TEXT("BreakLink")));
		if (ConnectorObject != Cue && ConnectorType == LOC_INPUT)
		{
			Menu.Append(RemoveInput, *LocalizeUnrealEd(TEXT("DeleteInput")));
		}
		PopupMenu(&Menu);
	}

	void BeginTransactionOnSelected() override
	{
		GEditor->BeginTransaction(*LocalizeUnrealEd(TEXT("Move")));
		Cue->Modify();
	}

	void EndTransactionOnSelected() override
	{
		GEditor->EndTransaction();
		NotifyObjectsChanged();
	}

	void MoveSelectedObjects(INT DeltaX, INT DeltaY) override
	{
		for (INT Index = 0; Index < SelectedNodes.Num(); ++Index)
		{
			if (FSoundNodeEditorData* Data = Cue->EditorData.Find(SelectedNodes(Index)))
			{
				Data->NodePosX += DeltaX;
				Data->NodePosY += DeltaY;
			}
		}
	}

	void EdHandleKeyInput(FViewport* Viewport, FName Key, EInputEvent Event) override
	{
		if (Event != IE_Pressed)
		{
			return;
		}
		if (Key == KEY_Delete)
		{
			DeleteSelection();
		}
		if (Viewport->KeyState(KEY_LeftControl) || Viewport->KeyState(KEY_RightControl))
		{
			if (Key == KEY_Z || Key == KEY_Y)
			{
				GEditor->Exec(Key == KEY_Z ? TEXT("TRANSACTION UNDO") : TEXT("TRANSACTION REDO"), *GLog);
				SelectedNodes.Empty();
				ConnectorObject = NULL;
				UpdatePropertyWindow();
				RefreshViewport();
			}
		}
	}

	void NotifyObjectsChanged() override
	{
		Cue->PostEditChange();
		Cue->MarkPackageDirty();
		RefreshViewport();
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
		RefreshViewport();
	}

	void NotifyExec(void* Source, const TCHAR* Cmd) override
	{
		GUnrealEd->NotifyExec(Source, Cmd);
	}

	void OnSize(wxSizeEvent& Event)
	{
		if (LinkedObjVC && LinkedObjVC->Viewport)
		{
			RefreshViewport();
		}
		Event.Skip();
	}

	void OnSoundCommand(wxCommandEvent& Event)
	{
		const INT Command = Event.GetId();
		switch (Command)
		{
			case PlayCue: UE3::RetailUnrealEd::PlayEditorSound(Cue); return;
			case PlayNode:
				if (SelectedNodes.Num() == 1)
				{
					UE3::RetailUnrealEd::PlayEditorSound(NULL, SelectedNodes(0));
				}
				return;
			case Stop: UE3::RetailUnrealEd::StopEditorSound(); return;
			case AddInput: InsertInput(); return;
			case RemoveInput: EditSelectedInput(TRUE); return;
			case BreakLink: BreakSelectedLink(); return;
			case DeleteNodes: DeleteSelection(); return;
			case AddSelectedWaves: AddWaveNodes(); return;
			default: break;
		}

		const INT Index = Command - FirstNodeClass;
		if (NodeClasses.IsValidIndex(Index))
		{
			const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("SoundCueEditorNewSoundNode")));
			Cue->Modify();
			USoundNode* Node = ConstructObject<USoundNode>(NodeClasses(Index), Cue, NAME_None, RF_Transactional);
			Node->CreateStartingConnectors();
			PlaceNode(Node, 0);
			SelectedNodes.Empty();
			SelectedNodes.AddItem(Node);
			UpdatePropertyWindow();
			NotifyObjectsChanged();
		}
	}

private:
	void RefreshViewport() { LinkedObjVC->Viewport->Invalidate(); }

	void PlaceNode(USoundNode* Node, INT YOffset)
	{
		FSoundNodeEditorData Data;
		Data.NodePosX = appTrunc((LinkedObjVC->NewX - LinkedObjVC->Origin2D.X) / LinkedObjVC->Zoom2D);
		Data.NodePosY = appTrunc((LinkedObjVC->NewY - LinkedObjVC->Origin2D.Y) / LinkedObjVC->Zoom2D) + YOffset;
		Cue->EditorData.Set(Node, Data);
	}

	void AddWaveNodes()
	{
		const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("SoundCueEditorNewWave")));
		Cue->Modify();
		SelectedNodes.Empty();
		INT Offset = 0;
		for (USelection::TObjectIterator It(GEditor->GetSelectedObjects()->ObjectItor()); It; ++It)
		{
			if (USoundNodeWave* Wave = Cast<USoundNodeWave>(*It))
			{
				if (!Cue->EditorData.Find(Wave))
				{
					PlaceNode(Wave, Offset);
					Offset += 70;
				}
				SelectedNodes.AddItem(Wave);
			}
		}
		UpdatePropertyWindow();
		NotifyObjectsChanged();
	}

	void InsertInput()
	{
		if (SelectedNodes.Num() != 1)
		{
			return;
		}
		USoundNode* Node = SelectedNodes(0);
		const INT MaxChildren = Node->GetMaxChildNodes();
		if (MaxChildren < 0 || Node->ChildNodes.Num() < MaxChildren)
		{
			const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("SoundCueEditorAddInput")));
			Node->SetFlags(RF_Transactional);
			Node->Modify();
			Node->InsertChildNode(Node->ChildNodes.Num());
			Node->PostEditChange();
			NotifyObjectsChanged();
		}
	}

	void EditSelectedInput(UBOOL bRemoveInput)
	{
		USoundNode* Node = Cast<USoundNode>(ConnectorObject);
		if (!Node || ConnectorType != LOC_INPUT || !Node->ChildNodes.IsValidIndex(ConnectorIndex))
		{
			return;
		}
		const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("BreakLink")));
		Node->SetFlags(RF_Transactional);
		Node->Modify();
		if (bRemoveInput)
		{
			Node->RemoveChildNode(ConnectorIndex);
		}
		else
		{
			Node->ChildNodes(ConnectorIndex) = NULL;
		}
		Node->PostEditChange();
		NotifyObjectsChanged();
	}

	void Disconnect(USoundNode* Target)
	{
		if (Cue->FirstNode == Target)
		{
			Cue->FirstNode = NULL;
		}
		for (TMap<USoundNode*, FSoundNodeEditorData>::TIterator It(Cue->EditorData); It; ++It)
		{
			if (USoundNode* Parent = It.Key())
			{
				for (INT Index = 0; Index < Parent->ChildNodes.Num(); ++Index)
				{
					if (Parent->ChildNodes(Index) == Target)
					{
						Parent->SetFlags(RF_Transactional);
						Parent->Modify();
						Parent->ChildNodes(Index) = NULL;
						Parent->PostEditChange();
					}
				}
			}
		}
	}

	void BreakSelectedLink()
	{
		if (ConnectorType == LOC_INPUT && ConnectorObject != Cue)
		{
			EditSelectedInput(FALSE);
			return;
		}
		const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("BreakLink")));
		Cue->Modify();
		if (ConnectorObject == Cue)
		{
			Cue->FirstNode = NULL;
		}
		else if (USoundNode* Node = Cast<USoundNode>(ConnectorObject))
		{
			Disconnect(Node);
		}
		NotifyObjectsChanged();
	}

	void DeleteSelection()
	{
		if (!SelectedNodes.Num())
		{
			return;
		}
		const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("Delete")));
		Cue->Modify();
		for (INT Index = 0; Index < SelectedNodes.Num(); ++Index)
		{
			USoundNode* Node = SelectedNodes(Index);
			Disconnect(Node);
			Cue->EditorData.Remove(Node);
			if (ConnectorObject == Node)
			{
				ConnectorObject = NULL;
			}
		}
		SelectedNodes.Empty();
		UpdatePropertyWindow();
		NotifyObjectsChanged();
	}

	USoundCue* Cue;
	WxPropertyWindow* PropertyWindow;
	FLinkedObjViewportClient* LinkedObjVC = NULL;
	UTexture2D* BackgroundTexture;
	TArray<USoundNode*> SelectedNodes;
	TArray<UClass*> NodeClasses;
	UObject* ConnectorObject = NULL;
	INT ConnectorType = LOC_INPUT;
	INT ConnectorIndex = 0;
	DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(WxRetailSoundCueEditor, WxTrackableFrame)
	EVT_SIZE(WxRetailSoundCueEditor::OnSize)
	EVT_MENU_RANGE(PlayCue, LastNodeClass, WxRetailSoundCueEditor::OnSoundCommand)
END_EVENT_TABLE()
}

void UE3::RetailUnrealEd::OpenSoundCueEditor(wxWindow* Parent, USoundCue* Cue)
{
	(new WxRetailSoundCueEditor(Parent, Cue))->Show(TRUE);
}

void UE3::RetailUnrealEd::OpenSoundCueNodeProperties(wxWindow* Parent, USoundCue* Cue)
{
	TArray<UObject*> Nodes;
	for (TMap<USoundNode*, FSoundNodeEditorData>::TIterator It(Cue->EditorData); It; ++It)
	{
		if (It.Key())
		{
			Nodes.AddItem(It.Key());
		}
	}
	if (!Nodes.Num())
	{
		return;
	}
	WxPropertyWindowFrame* Window = new WxPropertyWindowFrame;
	Window->Create(Parent, wxID_ANY, FALSE);
	Window->SetAllowClose(TRUE);
	Window->SetTitle(*Cue->GetPathName());
	Window->GetPropertyWindow().SetObjectArray(Nodes, TRUE, TRUE, TRUE, FALSE);
	Window->Show();
}
