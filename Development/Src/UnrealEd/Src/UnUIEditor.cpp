#include "RetailEditorFrame.h"
#include "EditorUISceneClient.h"
#include "Properties.h"
#include "RetailEditorOptions.h"
#include "RetailUnrealEdEngine.h"
#include "RetailUISceneManager.h"
#include "ScopedTransaction.h"
#include "UITabControl.h"
#include "UIObject.h"
#include "UIPreviewString.h"
#include "UIKismetWindow.h"
#include "UIScene.h"
#include "UnLinkedObjDrawUtils.h"

IMPLEMENT_CLASS(UUIPreviewString);

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(UUIPreviewString) == 0xe8);
static_assert(offsetof(UUIPreviewString, CurrentMenuState) == 0xdc);
static_assert(offsetof(UUIPreviewString, PreviewViewportSize) == 0xe0);
#endif

void UUIPreviewString::SetCurrentMenuState(UUIState* State)
{
	CurrentMenuState = State;
}

UUIState* UUIPreviewString::GetCurrentMenuState() const
{
	return CurrentMenuState;
}

UBOOL UUIPreviewString::GetViewportSize(FVector2D& OutSize) const
{
	OutSize = PreviewViewportSize;
	return TRUE;
}

IMPLEMENT_CLASS(UEditorUISceneClient);

static_assert(sizeof(UEditorUISceneClient) == 0x110);
static_assert(offsetof(UEditorUISceneClient, Scene) == 0xf8);
static_assert(offsetof(UEditorUISceneClient, SceneManager) == 0xfc);
static_assert(offsetof(UEditorUISceneClient, SceneWindow) == 0x100);
static_assert(offsetof(UEditorUISceneClient, ClientCanvasScene) == 0x104);

namespace UE3::RetailUnrealEd
{
UClass* StaticClassUIPreviewString() { return UUIPreviewString::StaticClass(); }
UClass* StaticClassEditorUISceneClient() { return UEditorUISceneClient::StaticClass(); }
}

namespace
{
class FUIEditorWidgetItem : public wxTreeItemData
{
public:
	explicit FUIEditorWidgetItem(UUIScreenObject* InWidget) : Widget(InWidget) {}
	UUIScreenObject* Widget;
};

enum
{
	ID_UIEDITOR_WIDGETS = wxID_HIGHEST + 1,
	ID_UIEDITOR_PLACE_WIDGET,
	ID_UIEDITOR_DELETE_WIDGET,
	ID_UIEDITOR_OPEN_KISMET = 0x48ee
};
}

class WxUIEditor : public wxFrame, public FViewportClient
{
public:
	explicit WxUIEditor(UEditorUISceneClient& InClient);
	virtual ~WxUIEditor();

	UBOOL OpenViewport();
	void CloseViewport();
	void Draw(FViewport* Viewport, FCanvas* Canvas) override;
	UBOOL InputKey(FViewport* Viewport, INT ControllerId, FName Key, EInputEvent Event,
		FLOAT AmountDepressed, UBOOL bGamepad) override;
	void RefreshWidgets();
	void Invalidate();

private:
	void AddWidgets(UUIScreenObject* Widget, const wxTreeItemId& Parent);
	void OnSelectWidget(wxTreeEvent& Event);
	void OnPlaceWidget(wxCommandEvent& Event);
	void OnDeleteWidget(wxCommandEvent& Event);
	void OnOpenKismet(wxCommandEvent& Event);
	void OnClose(wxCloseEvent& Event);
	void SelectWidgetAt(INT X, INT Y);
	wxTreeItemId FindWidgetItem(const wxTreeItemId& Node, const UUIScreenObject* Widget) const;

	UEditorUISceneClient* Client;
	FViewport* RenderViewport;
	WxViewportHolder* ViewportHolder;
	WxPropertyWindow* PropertyWindow;
	wxTreeCtrl* Widgets;
	UUIScreenObject* Selected;
	UE3::RetailUnrealEd::FUIKismetWindows KismetWindows;
	DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(WxUIEditor, wxFrame)
	EVT_TREE_SEL_CHANGED(ID_UIEDITOR_WIDGETS, WxUIEditor::OnSelectWidget)
	EVT_MENU(ID_UIEDITOR_PLACE_WIDGET, WxUIEditor::OnPlaceWidget)
	EVT_MENU(ID_UIEDITOR_DELETE_WIDGET, WxUIEditor::OnDeleteWidget)
	EVT_MENU(ID_UIEDITOR_OPEN_KISMET, WxUIEditor::OnOpenKismet)
	EVT_CLOSE(WxUIEditor::OnClose)
END_EVENT_TABLE()

WxUIEditor::WxUIEditor(UEditorUISceneClient& InClient)
	: wxFrame(GApp->EditorFrame, wxID_ANY, *InClient.Scene->GetPathName())
	, Client(&InClient)
	, RenderViewport(NULL)
	, Selected(NULL)
{
	const UUIEditorOptions* Options = GetDefault<UUIEditorOptions>();
	const FViewportDimension& Position = Options->WindowPosition;
	const wxSize InitialSize(Position.Width > 0 ? Position.Width : 1024,
		Position.Height > 0 ? Position.Height : 768);
	SetSize(Position.X, Position.Y, InitialSize.x, InitialSize.y);

	wxSplitterWindow* Layout = new wxSplitterWindow(this, wxID_ANY);
	wxSplitterWindow* Inspector = new wxSplitterWindow(Layout, wxID_ANY);
	Widgets = new wxTreeCtrl(Inspector, ID_UIEDITOR_WIDGETS, wxDefaultPosition, wxDefaultSize,
		wxTR_HAS_BUTTONS | wxTR_LINES_AT_ROOT | wxTR_SINGLE);
	PropertyWindow = new WxPropertyWindow;
	PropertyWindow->Create(Inspector, GUnrealEd);
	Inspector->SplitHorizontally(Widgets, PropertyWindow);

	ViewportHolder = new WxViewportHolder(Layout, wxID_ANY, 0);
	Layout->SplitVertically(Inspector, ViewportHolder, Options->DataStoreBrowserSashPosition);
	Layout->SetMinimumPaneSize(1);
	Inspector->SetMinimumPaneSize(1);
	wxBoxSizer* Sizer = new wxBoxSizer(wxVERTICAL);
	Sizer->Add(Layout, 1, wxEXPAND);
	SetSizer(Sizer);
	Layout->Show();

	wxMenu* SceneMenu = new wxMenu;
	SceneMenu->Append(ID_UIEDITOR_PLACE_WIDGET, *LocalizeUnrealEd(TEXT("UIEditor_MenuItem_PlaceWidget")));
	SceneMenu->Append(ID_UIEDITOR_DELETE_WIDGET, *LocalizeUnrealEd(TEXT("UIEditor_MenuItem_DeleteSelectedWidgets")));
	SceneMenu->Append(ID_UIEDITOR_OPEN_KISMET, *LocalizeUnrealEd(TEXT("UIEditor_MenuItem_KismetEditor")));
	wxMenuBar* MenuBar = new wxMenuBar;
	MenuBar->Append(SceneMenu, *LocalizeUnrealEd(TEXT("UIEditor_Scene")));
	SetMenuBar(MenuBar);
}

WxUIEditor::~WxUIEditor()
{
	CloseViewport();
}

UBOOL WxUIEditor::OpenViewport()
{
	RenderViewport = GEngine->Client->CreateWindowChildViewport(this,
		static_cast<HWND>(ViewportHolder->GetHandle()));
	if (!RenderViewport)
	{
		return FALSE;
	}
	RenderViewport->CaptureJoystickInput(FALSE);
	ViewportHolder->SetViewport(RenderViewport);
	Client->SetRenderViewport(RenderViewport);
	ViewportHolder->Show();
	RefreshWidgets();
	return TRUE;
}

void WxUIEditor::CloseViewport()
{
	KismetWindows.CloseAll();
	if (Client)
	{
		PropertyWindow->SetObject(NULL, FALSE, FALSE, FALSE, FALSE);
		ViewportHolder->SetViewport(NULL);
		if (RenderViewport)
		{
			GEngine->Client->CloseViewport(RenderViewport);
			RenderViewport = NULL;
		}
		Client = NULL;
	}
}

void WxUIEditor::OnClose(wxCloseEvent&)
{
	if (Client)
	{
		Client->SceneManager->CloseScene(Client->Scene);
	}
}

void WxUIEditor::AddWidgets(UUIScreenObject* Widget, const wxTreeItemId& Parent)
{
	const FString Name = Widget->GetWidgetTag().ToString();
	const wxTreeItemId Node = Parent.IsOk()
		? Widgets->AppendItem(Parent, *Name, -1, -1, new FUIEditorWidgetItem(Widget))
		: Widgets->AddRoot(*Name, -1, -1, new FUIEditorWidgetItem(Widget));
	for (INT Index = 0; Index < Widget->Children.Num(); ++Index)
	{
		AddWidgets(Widget->Children(Index), Node);
	}
}

void WxUIEditor::RefreshWidgets()
{
	Widgets->Freeze();
	Widgets->DeleteAllItems();
	AddWidgets(Client->Scene, wxTreeItemId());
	const wxTreeItemId Root = Widgets->GetRootItem();
	Widgets->Expand(Root);
	Widgets->SelectItem(Root);
	Widgets->Thaw();
	KismetWindows.RefreshHierarchy();
}

wxTreeItemId WxUIEditor::FindWidgetItem(const wxTreeItemId& Node, const UUIScreenObject* Widget) const
{
	if (static_cast<FUIEditorWidgetItem*>(Widgets->GetItemData(Node))->Widget == Widget)
	{
		return Node;
	}
	wxTreeItemIdValue Cookie;
	for (wxTreeItemId Child = Widgets->GetFirstChild(Node, Cookie); Child.IsOk();
		 Child = Widgets->GetNextChild(Node, Cookie))
	{
		const wxTreeItemId Match = FindWidgetItem(Child, Widget);
		if (Match.IsOk())
		{
			return Match;
		}
	}
	return wxTreeItemId();
}

void WxUIEditor::OnSelectWidget(wxTreeEvent& Event)
{
	const wxTreeItemId Item = Event.GetItem();
	if (Client && Item.IsOk())
	{
		Selected = static_cast<FUIEditorWidgetItem*>(Widgets->GetItemData(Item))->Widget;
		PropertyWindow->SetObject(Selected, TRUE, TRUE, TRUE, FALSE);
		Invalidate();
	}
}

void WxUIEditor::OnPlaceWidget(wxCommandEvent&)
{
	const TArrayNoInit<FUIObjectResourceInfo>& Resources = Client->SceneManager->UIWidgetResources;
	wxArrayString Names;
	for (INT Index = 0; Index < Resources.Num(); ++Index)
	{
		Names.Add(*Resources(Index).FriendlyName);
	}
	const INT Choice = wxGetSingleChoiceIndex(
		*LocalizeUnrealEd(TEXT("UIEditor_MenuItem_PlaceWidget")), GetTitle(), Names, this);
	if (Choice == wxNOT_FOUND)
	{
		return;
	}

	UUIScreenObject* Parent = Cast<UUIContainer>(Selected);
	if (!Parent)
	{
		Parent = Client->Scene;
	}
	UObject* Archetype = Resources(Choice).UIResource;
	UClass* WidgetClass = Archetype->GetClass();
	const FName WidgetName = UObject::MakeUniqueObjectName(Parent, WidgetClass, WidgetClass->GetFName());
	FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("UIEditor_MenuItem_PlaceWidget")));
	Parent->Modify(FALSE);
	UUIObject* Widget = Parent->CreateWidget(Parent, WidgetClass, Archetype, WidgetName);
	Widget->WidgetTag = WidgetName;
	if (Parent->InsertChild(Widget) == INDEX_NONE)
	{
		Transaction.Cancel();
		return;
	}

	Client->Scene->MarkPackageDirty();
	RefreshWidgets();
	const wxTreeItemId Item = FindWidgetItem(Widgets->GetRootItem(), Widget);
	if (Item.IsOk())
	{
		Widgets->EnsureVisible(Item);
		Widgets->SelectItem(Item);
	}
}

void WxUIEditor::OnDeleteWidget(wxCommandEvent&)
{
	UUIObject* Widget = Cast<UUIObject>(Selected);
	UUIScreenObject* Parent = Widget ? Widget->GetParent() : NULL;
	if (!Parent)
	{
		return;
	}

	FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("UIEditor_MenuItem_DeleteSelectedWidgets")));
	Parent->Modify(FALSE);
	Widget->Modify(FALSE);
	if (!Parent->RemoveChild(Widget))
	{
		Transaction.Cancel();
		return;
	}
	KismetWindows.CloseForWidget(*Widget);
	Client->Scene->MarkPackageDirty();
	RefreshWidgets();
}

void WxUIEditor::OnOpenKismet(wxCommandEvent&)
{
	if (Client)
	{
		KismetWindows.Open(*this, Selected ? *Selected : *Client->Scene);
	}
}

void WxUIEditor::SelectWidgetAt(INT X, INT Y)
{
	const TArrayNoInit<UUIObject*>& Stack = Client->Scene->RenderStack;
	for (INT Index = Stack.Num() - 1; Index >= 0; --Index)
	{
		UUIObject* Widget = Stack(Index);
		const FVector Local = Widget->PixelToCanvas(FVector2D(static_cast<FLOAT>(X), static_cast<FLOAT>(Y)));
		if (Local.X >= Widget->RenderBounds[UIFACE_Left] && Local.X <= Widget->RenderBounds[UIFACE_Right] &&
			Local.Y >= Widget->RenderBounds[UIFACE_Top] && Local.Y <= Widget->RenderBounds[UIFACE_Bottom])
		{
			const wxTreeItemId Item = FindWidgetItem(Widgets->GetRootItem(), Widget);
			if (Item.IsOk())
			{
				Widgets->EnsureVisible(Item);
				Widgets->SelectItem(Item);
			}
			return;
		}
	}
	Widgets->SelectItem(Widgets->GetRootItem());
}

UBOOL WxUIEditor::InputKey(FViewport* Viewport, INT, FName Key, EInputEvent Event, FLOAT, UBOOL)
{
	if (Client && Key == KEY_LeftMouseButton && Event == IE_Pressed)
	{
		SelectWidgetAt(Viewport->GetMouseX(), Viewport->GetMouseY());
		return TRUE;
	}
	return FALSE;
}

void WxUIEditor::Invalidate()
{
	if (RenderViewport)
	{
		RenderViewport->Invalidate();
	}
}

void WxUIEditor::Draw(FViewport* Viewport, FCanvas* Canvas)
{
	Clear(Canvas, FLinearColor::Black);
	if (!Client)
	{
		return;
	}
	Client->Render(Canvas);

	const UUIEditorOptions* Options = GetDefault<UUIEditorOptions>();
	if (Options->bRenderSelectionOutline && Selected)
	{
		Canvas->SetBaseTransform(Client->CanvasToScreen);
		UUIObject* Widget = Cast<UUIObject>(Selected);
		if (Widget)
		{
			Canvas->PushRelativeTransform(Widget->GetRenderTransform());
		}
		const FVector2D TopLeft(Selected->GetPositionInViewport(UIFACE_Left), Selected->GetPositionInViewport(UIFACE_Top));
		const FVector2D BottomRight(Selected->GetPositionInViewport(UIFACE_Right), Selected->GetPositionInViewport(UIFACE_Bottom));
		DrawBox2D(Canvas, TopLeft, BottomRight, FLinearColor::White);
		if (Widget)
		{
			Canvas->PopTransform();
		}
		Canvas->SetBaseTransform(FCanvas::CalcBaseTransform2D(Viewport->GetSizeX(), Viewport->GetSizeY()));
	}
}

UBOOL UEditorUISceneClient::ChangeActiveSkin(UUISkin* Skin)
{
	return SceneManager && SceneManager->ChangeActiveSkin(Skin);
}

void UEditorUISceneClient::NotifyActiveSkinChanged()
{
	if (Scene && Scene->IsInitialized())
	{
		Scene->NotifyActiveSkinChanged();
	}
}

void UEditorUISceneClient::SetMousePosition(INT X, INT Y)
{
	if (RenderViewport)
	{
		RenderViewport->SetMouse(X, Y);
	}
}

UBOOL UEditorUISceneClient::IsSceneInitialized(const UUIScene* InScene) const
{
	return SceneWindow && InScene && InScene->IsInitialized();
}

UBOOL UEditorUISceneClient::IsUIActive(DWORD Flags) const
{
	if (!Scene || !SceneWindow)
	{
		return FALSE;
	}
	if ((Flags & SCENEFILTER_PrimitiveUsersOnly) && Scene->bUsesPrimitives)
	{
		return TRUE;
	}
	return (Flags & SCENEFILTER_UsesPostProcessing) && Scene->bEnableScenePostProcessing &&
		!Scene->bHidden && Scene->Opacity > 0.f;
}

UBOOL UEditorUISceneClient::OpenScene(UUIScene* InScene, ULocalPlayer*, UUIScene** OpenedScene)
{
	check(InScene == Scene);
	Scene->SceneClient = this;
	if (!SceneWindow)
	{
		SceneWindow = new WxUIEditor(*this);
		if (!SceneWindow->OpenViewport())
		{
			delete SceneWindow;
			SceneWindow = NULL;
			Scene->SceneClient = NULL;
			return FALSE;
		}

		Scene->PreInitialize();
		if (!Scene->IsInitialized())
		{
			Scene->Initialize(NULL, NULL);
			Scene->eventPostInitialize();
		}
		Scene->RequestSceneUpdate(TRUE, TRUE, TRUE, TRUE);
		Scene->RequestFormattingUpdate();
		GCallbackEvent->Register(CALLBACK_ViewportResized, this);
		GCallbackEvent->Register(CALLBACK_ObjectPropertyChanged, this);
		GCallbackEvent->Register(CALLBACK_UIEditor_ModifiedRenderOrder, this);
		GCallbackEvent->Register(CALLBACK_UIEditor_SceneRenamed, this);
	}
	SceneWindow->Show(TRUE);
	SceneWindow->Raise();
	SceneWindow->Invalidate();
	if (OpenedScene)
	{
		*OpenedScene = Scene;
	}
	return TRUE;
}

UBOOL UEditorUISceneClient::CloseScene(UUIScene* InScene)
{
	check(InScene == Scene);
	if (GCallbackEvent)
	{
		GCallbackEvent->UnregisterAll(this);
	}
	Scene->UnbindSubscribers();
	Scene->bIssuedPreRenderCallback = FALSE;
	if (SceneWindow)
	{
		WxUIEditor* Window = SceneWindow;
		SceneWindow = NULL;
		Window->CloseViewport();
		SetRenderViewport(NULL);
		Window->Destroy();
	}
	ReleaseScenePrimitives();
	if (Scene->SceneClient == this)
	{
		Scene->SceneClient = NULL;
	}
	Scene = NULL;
	return TRUE;
}

void UEditorUISceneClient::FinishDestroy()
{
	if (Scene)
	{
		CloseScene(Scene);
	}
	Super::FinishDestroy();
}

void UEditorUISceneClient::ReleaseScenePrimitives()
{
	if (ClientCanvasScene)
	{
		ClientCanvasScene->ClearComponents();
		ClientCanvasScene->Release();
		delete ClientCanvasScene;
		ClientCanvasScene = NULL;
	}
	bIsUIPrimitiveSceneInitialized = FALSE;
}

void UEditorUISceneClient::Render(FCanvas* Canvas)
{
	check(Canvas && RenderViewport);
	Scene->TickScene(-1.0f);
	if (Scene->bUsesPrimitives)
	{
		if (!ClientCanvasScene)
		{
			ClientCanvasScene = new FCanvasScene;
		}
		if (!bIsUIPrimitiveSceneInitialized)
		{
			ClientCanvasScene->ClearComponents();
			Scene->InitializeScenePrimitives(ClientCanvasScene);
			bIsUIPrimitiveSceneInitialized = TRUE;
		}
		Scene->PreRenderScenePrimitives(ClientCanvasScene);
		if (!Canvas->IsHitTesting() && ClientCanvasScene->GetPrimitiveCount() > 0)
		{
			FSceneViewFamilyContext Family(RenderViewport, ClientCanvasScene, SHOW_DefaultEditor,
				GWorld->GetTimeSeconds(), GWorld->GetDeltaSeconds(), GWorld->GetRealTimeSeconds(),
				NULL, TRUE, FALSE, FALSE, TRUE, 1.0f);
			ClientCanvasScene->AddView(Family, FVector2D(0.f, 0.f), FVector2D(1.f, 1.f), RenderViewport, FALSE, FALSE);
			BeginRenderingViewFamily(Canvas, &Family);
			Canvas->SetDepthTestingEnabled(Scene->bEnableSceneDepthTesting);
		}
	}
	Canvas->SetBaseTransform(CanvasToScreen);
	RenderScene(Canvas, Scene);
	Canvas->SetDepthTestingEnabled(FALSE);
	Canvas->SetBaseTransform(FCanvas::CalcBaseTransform2D(RenderViewport->GetSizeX(), RenderViewport->GetSizeY()));
}

UBOOL UEditorUISceneClient::GetViewportSize(const UUIScene* InScene, FVector2D& OutSize) const
{
	if (!SceneWindow || !Super::GetViewportSize(InScene, OutSize))
	{
		return FALSE;
	}
	const UUIEditorOptions* Options = GetDefault<UUIEditorOptions>();
	if (Options->VirtualSizeX && Options->VirtualSizeY)
	{
		OutSize = FVector2D(Options->VirtualSizeX, Options->VirtualSizeY);
	}
	const FLOAT Border = 2.f * Options->ViewportGutterSize;
	OutSize.X -= Border;
	OutSize.Y -= Border;
	return TRUE;
}

UBOOL UEditorUISceneClient::GetViewportOffset(const UUIScene*, FVector2D& OutOffset) const
{
	if (!SceneWindow || !RenderViewport)
	{
		return FALSE;
	}
	const FLOAT Gutter = GetDefault<UUIEditorOptions>()->ViewportGutterSize;
	OutOffset = FVector2D(Gutter, Gutter);
	return TRUE;
}

void UEditorUISceneClient::UpdateCanvasToScreen()
{
	FVector2D Size;
	if (!Super::GetViewportSize(Scene, Size) || Size.X <= 0.f || Size.Y <= 0.f)
	{
		Size = FVector2D(1024.f, 768.f);
	}
	CanvasToScreen = FCanvas::CalcBaseTransform3D(appTrunc(Size.X), appTrunc(Size.Y), 90.0f, GNearClippingPlane);
	InvCanvasToScreen = CanvasToScreen.Inverse();
}

void UEditorUISceneClient::RequestPrimitiveReinitialization(UUIScene* InScene)
{
	if (InScene == Scene)
	{
		bIsUIPrimitiveSceneInitialized = FALSE;
	}
}

void UEditorUISceneClient::Send(ECallbackEventType Event, FViewport* Viewport, UINT)
{
	if (Event == CALLBACK_ViewportResized && Viewport && Viewport == RenderViewport)
	{
		UpdateCanvasToScreen();
		const FVector2D OldSize = Scene->CurrentViewportSize;
		GetViewportSize(Scene, Scene->CurrentViewportSize);
		Scene->NotifyResolutionChanged(OldSize, Scene->CurrentViewportSize);
	}
}

void UEditorUISceneClient::Send(ECallbackEventType Event, UObject* Object)
{
	if (!SceneWindow || (Object && Object != Scene && !Object->IsIn(Scene)))
	{
		return;
	}

	if (Event == CALLBACK_UIEditor_SceneRenamed)
	{
		SceneWindow->SetTitle(*Scene->GetPathName());
	}
	else if (Event == CALLBACK_UIEditor_ModifiedRenderOrder)
	{
		SceneWindow->RefreshWidgets();
	}
	else if (Event == CALLBACK_ObjectPropertyChanged)
	{
		Scene->RequestSceneUpdate(TRUE, TRUE, TRUE, TRUE);
		Scene->RequestFormattingUpdate();
	}
	SceneWindow->Invalidate();
}
