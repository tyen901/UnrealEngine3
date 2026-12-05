#include "RetailEditorFrame.h"
#include "ResourceIDs.h"
#include "Properties.h"
#include "RetailPropertyUtils.h"
#include "PropertyWindowManager.h"
#include "UnrealEdPrivateClasses.h"

static_assert(sizeof(WxPropertyWindowFrame) == 0x1b4);
static_assert(sizeof(WxPropertyWindow) == 0x1cc);
static_assert(offsetof(WxPropertyWindow, SplitterPos) == 0x18c);
static_assert(offsetof(WxPropertyWindow, ScrollBar) == 0x1b8);
static_assert(offsetof(WxPropertyWindow, NotifyHook) == 0x1c4);
static_assert(sizeof(WxPropertyWindow_Base) == 0x1e8);
static_assert(sizeof(WxPropertyWindow_Item) == 0x1e8);
static_assert(sizeof(WxPropertyWindow_Category) == 0x1f0);
static_assert(sizeof(WxPropertyWindow_Objects) == 0x1fc);
static_assert(offsetof(WxPropertyWindow_Base, ChildItems) == 0x150);
static_assert(offsetof(WxPropertyWindow_Base, ParentItem) == 0x164);
static_assert(offsetof(WxPropertyWindow_Base, TopPropertyWindow) == 0x168);
static_assert(offsetof(WxPropertyWindow_Base, InputProxy) == 0x17c);
static_assert(offsetof(WxPropertyWindow_Objects, Objects) == 0x1e8);

namespace
{
enum
{
	ID_PROPERTY_LOCK = 0x3af1,
	ID_PROPERTY_EXPAND_ALL = 0x3af2,
	ID_PROPERTY_COLLAPSE_ALL = 0x3af3
};
const TCHAR* const PropertyWindowPlacement = TEXT("FloatingPropertyWindow");
}

class WxPropertyWindowToolBar : public WxToolBar
{
public:
	explicit WxPropertyWindowToolBar(WxPropertyWindowFrame* Owner)
		: WxToolBar(Owner, wxID_ANY)
	{
		const UBOOL bLoaded = Copy.Load(TEXT("CopyToClipboard")) &&
			CompleteCopy.Load(TEXT("CompleteCopyToClipboard")) &&
			ExpandAll.Load(TEXT("ExpandAllCategories")) &&
			CollapseAll.Load(TEXT("CollapseAllCategories")) && Lock.Load(TEXT("Lock"));
		check(bLoaded);

		AddCheckTool(ID_PROPERTY_LOCK, wxEmptyString, Lock, Lock, *LocalizeUnrealEd("LockSelectedActors"));
		AddTool(IDM_COPY, wxEmptyString, Copy, *LocalizeUnrealEd("CopyToClipboard"));
		AddTool(IDM_COPYCOMPLETE, wxEmptyString, CompleteCopy, *LocalizeUnrealEd("CompleteCopyToClipboard"));
		AddTool(ID_PROPERTY_EXPAND_ALL, wxEmptyString, ExpandAll, *LocalizeUnrealEd("ExpandAllCategories"));
		AddTool(ID_PROPERTY_COLLAPSE_ALL, wxEmptyString, CollapseAll, *LocalizeUnrealEd("CollapseAllCategories"));
	}

private:
	WxMaskedBitmap Copy;
	WxMaskedBitmap CompleteCopy;
	WxMaskedBitmap ExpandAll;
	WxMaskedBitmap CollapseAll;
	WxMaskedBitmap Lock;
};

IMPLEMENT_DYNAMIC_CLASS(WxPropertyWindowFrame, wxFrame);

BEGIN_EVENT_TABLE(WxPropertyWindowFrame, wxFrame)
	EVT_SIZE(WxPropertyWindowFrame::OnSize)
	EVT_CLOSE(WxPropertyWindowFrame::OnClose)
	EVT_TOOL(IDM_COPY, WxPropertyWindowFrame::OnCopy)
	EVT_TOOL(IDM_COPYCOMPLETE, WxPropertyWindowFrame::OnCopyComplete)
	EVT_TOOL(ID_PROPERTY_EXPAND_ALL, WxPropertyWindowFrame::OnExpandAllCategories)
	EVT_TOOL(ID_PROPERTY_COLLAPSE_ALL, WxPropertyWindowFrame::OnCollapseAllCategories)
	EVT_TOOL(ID_PROPERTY_LOCK, WxPropertyWindowFrame::OnLock)
	EVT_UPDATE_UI(ID_PROPERTY_LOCK, WxPropertyWindowFrame::OnUpdateLock)
END_EVENT_TABLE()

void WxPropertyWindowFrame::Create(wxWindow* Parent, wxWindowID Id, UBOOL bShowToolBar, FNotifyHook* NotifyHook)
{
	const LONG ParentStyle = Parent ? wxFRAME_FLOAT_ON_PARENT : wxDIALOG_NO_PARENT;
	const bool bCreated = wxFrame::Create(Parent, Id, TEXT("Properties"),
		wxDefaultPosition, wxDefaultSize, wxDEFAULT_FRAME_STYLE | wxFRAME_TOOL_WINDOW |
		wxFRAME_NO_TASKBAR | ParentStyle);
	check(bCreated);

	bLocked = FALSE;
	RegisterCreation();
	bAllowClose = Parent == NULL;
	PropertyWindow = new WxPropertyWindow;
	PropertyWindow->Create(this, NotifyHook);
	PropertyWindow->SetCanBeHidden(TRUE);

	if (bShowToolBar)
	{
		ToolBar = new WxPropertyWindowToolBar(this);
		const bool bRealized = ToolBar->Realize();
		check(bRealized);
		SetToolBar(ToolBar);
	}

	FWindowUtil::LoadPosSize(PropertyWindowPlacement, this, 64, 64, 350, 500);
}

WxPropertyWindowFrame::~WxPropertyWindowFrame()
{
	FWindowUtil::SavePosSize(PropertyWindowPlacement, this);
}

void WxPropertyWindowFrame::OnSize(wxSizeEvent& Event)
{
	if (!IsCreated())
	{
		Event.Skip();
		return;
	}

	wxRect Bounds = GetClientRect();
	Bounds.y -= GetClientAreaOrigin().y;
	PropertyWindow->SetSize(Bounds);
}

void WxPropertyWindowFrame::OnClose(wxCloseEvent& Event)
{
	if (bAllowClose)
	{
		if (PropertyWindow->NotifyHook)
		{
			PropertyWindow->NotifyHook->NotifyDestroy(this);
		}
		Event.Skip();
	}
	else
	{
		Event.Veto();
		Hide();
	}
}

void WxPropertyWindowFrame::CopyObjects(const TArray<UObject*>& Objects) const
{
	FStringOutputDevice Output;
	const FExportObjectInnerContext Context;
	for (INT Index = 0; Index < Objects.Num(); ++Index)
	{
		UObject* Object = Objects(Index);
		UExporter::ExportToOutputDevice(&Context, Object, NULL, Output, TEXT("T3D"), 0);
		Output.Logf(LINE_TERMINATOR);
	}
	appClipboardCopy(*Output);
}

void WxPropertyWindowFrame::OnCopy(wxCommandEvent&)
{
	CopyObjects(PropertyWindow->GetObjects());
}

void WxPropertyWindowFrame::OnCopyComplete(wxCommandEvent&)
{
	TArray<UObject*> AllObjects;
	const TArray<UObject*>& Objects = PropertyWindow->GetObjects();
	for (INT Index = 0; Index < Objects.Num(); ++Index)
	{
		AllObjects.AddUniqueItem(Objects(Index));
	}

	for (INT Index = 0; Index < AllObjects.Num(); ++Index)
	{
		UObject* Object = AllObjects(Index);
		for (TFieldIterator<UProperty> Property(Object->GetClass()); Property; ++Property)
		{
			if ((Property->PropertyFlags & (CPF_EditInline | CPF_EditInlineUse)) && Cast<UObjectProperty>(*Property))
			{
				UObject* ReferencedObject = NULL;
				Property->CopySingleValue(&ReferencedObject, reinterpret_cast<BYTE*>(Object) + Property->Offset);
				if (ReferencedObject)
				{
					AllObjects.AddUniqueItem(ReferencedObject);
				}
			}
		}
	}

	CopyObjects(AllObjects);
}

void WxPropertyWindowFrame::OnExpandAllCategories(wxCommandEvent&)
{
	PropertyWindow->ExpandAllCategories();
}

void WxPropertyWindowFrame::OnCollapseAllCategories(wxCommandEvent&)
{
	PropertyWindow->CollapseAllCategories();
}

void WxPropertyWindowFrame::OnLock(wxCommandEvent& Event)
{
	bLocked = Event.IsChecked();
}

void WxPropertyWindowFrame::OnUpdateLock(wxUpdateUIEvent& Event)
{
	Event.Check(bLocked != FALSE);
}

void WxPropertyWindowFrame::UpdateTitle()
{
	FString Title;
	UClass* Class = PropertyWindow->GetObjectBaseClass();
	const TArray<UObject*>& Objects = PropertyWindow->GetObjects();
	if (!Class)
	{
		Title = LocalizeGeneral("PropNone", TEXT("XWindow"));
	}
	else if (Objects.Num() == 1)
	{
		UObject* Object = Objects(0);
		const FString Name = Object->GetClass()->GetDefaultObject() == Object
			? Object->GetClass()->GetName() : Object->GetName();
		Title = FString::Printf(LocalizeSecure(LocalizeGeneral("PropSingle", TEXT("XWindow")), *Name));
	}
	else
	{
		Title = FString::Printf(LocalizeSecure(LocalizeGeneral("PropMulti", TEXT("XWindow")), *Class->GetName(), Objects.Num()));
	}
	SetTitle(*Title);
}

IMPLEMENT_DYNAMIC_CLASS(WxPropertyWindow,wxWindow)

BEGIN_EVENT_TABLE( WxPropertyWindow, wxWindow )
	EVT_SIZE( WxPropertyWindow::OnSize )
	EVT_SCROLL( WxPropertyWindow::OnScroll )
	EVT_MOUSEWHEEL( WxPropertyWindow::OnMouseWheel )
	EVT_IDLE(WxPropertyWindow::OnIdle)
END_EVENT_TABLE()

WxPropertyWindow::WxPropertyWindow() = default;

void WxPropertyWindow::Create(wxWindow* Parent, FNotifyHook* InNotifyHook)
{
	const bool bCreated = wxWindow::Create(Parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxCLIP_CHILDREN);
	check(bCreated);
	ScrollBar = new wxScrollBar(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxSB_VERTICAL);
	Root = new WxPropertyWindow_Objects(this, NULL, NULL, INDEX_NONE, INDEX_NONE);
	NotifyHook = InNotifyHook;
	RegisterCreation();
	GPropertyWindowManager->RegisterWindow(this);
}

WxPropertyWindow::~WxPropertyWindow()
{
	if (IsCreated())
	{
		GPropertyWindowManager->UnregisterWindow(this);
		LastFocused = NULL;
		delete Root;
		Root = NULL;
	}
}

// Links up the Next/Prev pointers the children (needed for things like keyboard navigation)

void WxPropertyWindow::LinkChildren()
{
	WxPropertyWindow_Base* Last = LinkChildrenForItem(Root);
	Last->Next = NULL;
	Root->Prev = NULL;
}

WxPropertyWindow_Base* WxPropertyWindow::LinkChildrenForItem( WxPropertyWindow_Base* InItem )
{
	WxPropertyWindow_Base* Prev = InItem;

	for( INT x = 0 ; x < InItem->ChildItems.Num() ; ++x )
	{
		Prev->Next = InItem->ChildItems(x);
		InItem->ChildItems(x)->Prev = Prev;

		if( InItem->ChildItems(x)->ChildItems.Num() > 0 )
			Prev = LinkChildrenForItem( InItem->ChildItems(x) );
		else
			Prev = InItem->ChildItems(x);
	}

	return Prev;
}

// Moves to the next property item/category

void WxPropertyWindow::MoveToNextItem( WxPropertyWindow_Base* InItem )
{
	if( InItem->Next )
	{
		if( InItem->Next == Root )
			return;

		if( wxDynamicCast( InItem->Next, WxPropertyWindow_Category ) )
			MoveToNextItem( InItem->Next );
		else
			InItem->Next->SetFocus();
	}
}

// Moves to the previous property item/category

void WxPropertyWindow::MoveToPrevItem( WxPropertyWindow_Base* InItem )
{
	if( InItem->Prev )
		if( wxDynamicCast( InItem->Prev, WxPropertyWindow_Category ) )
			MoveToPrevItem( InItem->Prev );
		else
			InItem->Prev->SetFocus();
}

void WxPropertyWindow::OnSize( wxSizeEvent& In )
{
	if (!IsCreated())
	{
		In.Skip();
		return;
	}
	wxRect rc = GetClientRect();
	INT Width = wxSystemSettings::GetMetric( wxSYS_VSCROLL_X );

	Root->SetSize( wxRect( rc.x, rc.y, rc.GetWidth()-Width, rc.GetHeight() ) );
	ScrollBar->SetSize( wxRect( rc.GetWidth()-Width, rc.y, Width, rc.GetHeight() ) );

	PositionChildren();
}

// Updates the scrollbars values

void WxPropertyWindow::UpdateScrollBar()
{
	wxRect rc = GetClientRect();

	ScrollBar->SetScrollbar( ThumbPos, rc.GetHeight(), MaxH, rc.GetHeight() );
}

void WxPropertyWindow::OnScroll( wxScrollEvent& In )
{
	ThumbPos = In.GetPosition();
	PositionChildren();
}

void WxPropertyWindow::OnMouseWheel( wxMouseEvent& In )
{
	ThumbPos -= (In.GetWheelRotation() / In.GetWheelDelta()) * PROP_ItemHeight;
	ThumbPos = Max(0, ThumbPos);
	PositionChildren();
}

// Positions existing child items so they are in the proper positions, visible/hidden, etc.

void WxPropertyWindow::PositionChildren()
{
	LinkChildren();

	MaxH = PositionChild(Root, 0, -ThumbPos);
	const INT LastPosition = Max(0, MaxH - GetClientSize().GetHeight());
	if (ThumbPos > LastPosition)
	{
		ThumbPos = LastPosition;
		PositionChild(Root, 0, -ThumbPos);
	}
	UpdateScrollBar();
}

// Recursive minion of PositionChildren

INT WxPropertyWindow::PositionChild( WxPropertyWindow_Base* InItem, INT InX, INT InY )
{
	wxRect rc = GetClientRect();
	rc.width -= wxSystemSettings::GetMetric( wxSYS_VSCROLL_X );

	const INT ItemHeight = Max(InItem->ChildHeight, InItem->InputProxy->GetRequiredHeight());
	INT H = ItemHeight;

	InX += PROP_Indent;

	if( wxDynamicCast( InItem, WxPropertyWindow_Category ) || wxDynamicCast( InItem, WxPropertyWindow_Objects ) )
		InX -= PROP_Indent;

	// Set position/size of any children this window has

	for( INT x = 0 ; x < InItem->ChildItems.Num() ; ++x )
	{
		UBOOL bShow = IsItemShown( InItem->ChildItems(x) );

		INT WkH = PositionChild( InItem->ChildItems(x), InX, H );
		if( bShow )
			H += WkH;

		InItem->ChildItems(x)->Show( bShow > 0 );
	}

	if( InItem->bExpanded || InItem == Root )
		H += InItem->ChildSpacer;

	// Set pos/size of window

	InItem->IndentX = InX;
	if( wxDynamicCast( InItem, WxPropertyWindow_Category ) || wxDynamicCast( InItem, WxPropertyWindow_Objects ) )
		InItem->SetSize( 0,InY, rc.GetWidth(),H );
	else
		InItem->SetSize( 2,InY, rc.GetWidth()-4,H );

	rc = InItem->GetClientRect();
	InItem->InputProxy->ParentResized(InItem, wxRect(rc.x + SplitterPos, rc.y, rc.width - SplitterPos, ItemHeight));

	return H;
}

// Look up the tree to determine the hide/show status of InItem.

UBOOL WxPropertyWindow::IsItemShown( WxPropertyWindow_Base* InItem )
{
	WxPropertyWindow_Base* Win = wxDynamicCast( InItem->GetParent(), WxPropertyWindow_Base );
	check(Win);
	if (GPropertyWindowManager->bShowOnlyModifiedProperties && InItem->Property && !InItem->HasModifiedValue())
	{
		return FALSE;
	}

	// If anything above this item is not expanded, that means this item must be hidden

	while( Win != Root )		// Loop until the root object window, at the most
	{
		if( Win->bCanBeExpanded && !Win->bExpanded )
			return 0;

		Win = wxDynamicCast( Win->GetParent(), WxPropertyWindow_Base );
		check(Win);
	}

	return 1;
}

void WxPropertyWindow::NotifyPreChange(UProperty* PropertyAboutToChange)
{
	if( NotifyHook )
		NotifyHook->NotifyPreChange(wxDynamicCast(GetParent(), WxPropertyWindowFrame), PropertyAboutToChange);
}

void WxPropertyWindow::NotifyPostChange(UProperty* PropertyThatChanged)
{
	if( NotifyHook )
		NotifyHook->NotifyPostChange(wxDynamicCast(GetParent(), WxPropertyWindowFrame), PropertyThatChanged);
}

void WxPropertyWindow::SetObject( UObject* InObject, UBOOL InExpandCategories, UBOOL InSorted, UBOOL InShowCategories, UBOOL bShowNonEditable )
{
	RememberExpandedItems();

	RemoveAllObjects();
	if( InObject )
		Root->AddObject( InObject );

	Finalize( InExpandCategories, InSorted, InShowCategories, bShowNonEditable );
}

void WxPropertyWindow::SetObjectArray( const TArray<UObject*>& InObjects, UBOOL InExpandCategories, UBOOL InSorted, UBOOL InShowCategories, UBOOL bShowNonEditable )
{
	RememberExpandedItems();

	RemoveAllObjects();
	for( INT x = 0 ; x < InObjects.Num() ; ++x )
		Root->AddObject( InObjects(x) );

	Finalize( InExpandCategories, InSorted, InShowCategories, bShowNonEditable );
}

const TArray<UObject*>& WxPropertyWindow::GetObjects() const
{
	return Root->Objects;
}

UClass* WxPropertyWindow::GetObjectBaseClass() const
{
	return Root->BaseClass;
}

void WxPropertyWindow::RemoveObject(UObject* Object)
{
	TArray<UObject*> Objects(Root->Objects);
	Objects.RemoveItem(Object);
	SetObjectArray(Objects, FALSE, Root->bSorted, bShowCategories, Root->bShowNonEditable);
}

void WxPropertyWindow::ExpandAllCategories()
{
	Root->ExpandCategories();
}

void WxPropertyWindow::CollapseAllCategories()
{
	for (INT Index = 0; Index < Root->ChildItems.Num(); ++Index)
	{
		if (wxDynamicCast(Root->ChildItems(Index), WxPropertyWindow_Category))
		{
			Root->ChildItems(Index)->Collapse();
		}
	}
}

void WxPropertyWindow::RefreshObject(UObject* Object)
{
	if (Object && Root->Objects.FindItemIndex(Object) == INDEX_NONE)
	{
		return;
	}

	if (RefreshLock || LastFocused)
	{
		bHasPendingRebuild = TRUE;
		return;
	}

	TArray<UObject*> Objects(Root->Objects);
	SetObjectArray(Objects, FALSE, bSorted, bShowCategories, bShowNonEditable);
}

void WxPropertyWindow::DeferRefresh()
{
	bHasPendingRefresh = TRUE;
}

void WxPropertyWindow::OnIdle(wxIdleEvent& Event)
{
	if (!RefreshLock && !LastFocused)
	{
		if (bHasPendingRebuild)
		{
			bHasPendingRebuild = FALSE;
			RefreshObject(NULL);
		}
		if (bHasPendingRefresh)
		{
			bHasPendingRefresh = FALSE;
			Refresh();
		}
	}
	Event.Skip();
}

void WxPropertyWindow::FinalizeValues()
{
	FlushFocusedRow();
}

void WxPropertyWindow::FlushFocusedRow()
{
	if (WxPropertyWindow_Base* Row = LastFocused)
	{
		++RefreshLock;
		LastFocused = NULL;
		Row->InputProxy->SendToObjects(Row);
		const INT Height = Row->InputProxy->GetRequiredHeight();
		Row->InputProxy->DeleteControls();
		if (Height > Row->ChildHeight)
			PositionChildren();
		Row->Refresh();
		--RefreshLock;
	}
}

void WxPropertyWindow::RemoveAllObjects()
{
	FlushFocusedRow();
	Root->RemoveAllObjects();
}

void WxPropertyWindow::Finalize( UBOOL InExpandCategories, UBOOL InSorted, UBOOL InShowCategories, UBOOL bShowNonEditable )
{
	bShowCategories = InShowCategories;
	bSorted = InSorted;
	this->bShowNonEditable = bShowNonEditable;

	Root->bSorted = InSorted;
	Root->bShowNonEditable = bShowNonEditable;
	Root->Finalize();

	RestoreExpandedItems();

	if( InExpandCategories )
		Root->ExpandCategories();
}

void WxPropertyWindow::Serialize( FArchive& Ar )
{
	Root->Serialize( Ar );
}

void WxPropertyWindow::RestoreExpandedItems()
{
	Root->bExpanded = 0;
	if (UClass* Class = Root->BaseClass)
	{
		if (TArray<FString>* Items = ExpandedItems.Find(Class->GetFName()))
		{
			Root->RestoreExpandedItems(Items);
		}
	}
}

void WxPropertyWindow::RememberExpandedItems()
{
	if (UClass* Class = Root->BaseClass)
	{
		TArray<FString>& Items = ExpandedItems.FindOrAdd(Class->GetFName());
		Items.Empty();
		Root->bExpanded = TRUE;
		Root->RememberExpandedItems(&Items);
	}
}

/*-----------------------------------------------------------------------------
	WxPropertyWindow_Base
-----------------------------------------------------------------------------*/

IMPLEMENT_DYNAMIC_CLASS(WxPropertyWindow_Base,wxWindow)

BEGIN_EVENT_TABLE( WxPropertyWindow_Base, wxWindow )
	EVT_LEFT_DOWN( WxPropertyWindow_Base::OnLeftClick )
	EVT_LEFT_UP( WxPropertyWindow_Base::OnLeftUnclick )
	EVT_LEFT_DCLICK( WxPropertyWindow_Base::OnLeftDoubleClick )
	EVT_SET_FOCUS( WxPropertyWindow_Base::OnSetFocus )
	EVT_COMMAND_RANGE( ID_PROP_CLASSBASE_START, ID_PROP_CLASSBASE_END, wxEVT_COMMAND_MENU_SELECTED, WxPropertyWindow_Base::OnEditInlineNewClass )
	EVT_BUTTON( ID_PROP_PB_ADD, WxPropertyWindow_Base::OnPropItemButton )
	EVT_BUTTON( ID_PROP_PB_EMPTY, WxPropertyWindow_Base::OnPropItemButton )
	EVT_BUTTON( ID_PROP_PB_INSERT, WxPropertyWindow_Base::OnPropItemButton )
	EVT_BUTTON( ID_PROP_PB_DELETE, WxPropertyWindow_Base::OnPropItemButton )
	EVT_BUTTON( ID_PROP_PB_BROWSE, WxPropertyWindow_Base::OnPropItemButton )
	EVT_BUTTON( ID_PROPERTY_PICK_COLOR, WxPropertyWindow_Base::OnPropItemButton )
	EVT_BUTTON( ID_PROP_PB_CLEAR, WxPropertyWindow_Base::OnPropItemButton )
	EVT_BUTTON( ID_PROP_PB_FIND, WxPropertyWindow_Base::OnPropItemButton )
	EVT_BUTTON( ID_PROP_PB_USE, WxPropertyWindow_Base::OnPropItemButton )
	EVT_BUTTON( ID_PROP_PB_NEWOBJECT, WxPropertyWindow_Base::OnPropItemButton )
	EVT_BUTTON( ID_PROP_PB_DUPLICATE, WxPropertyWindow_Base::OnPropItemButton )
	EVT_BUTTON( ID_PROP_PB_CURVEEDIT, WxPropertyWindow_Base::OnPropItemButton )
	EVT_BUTTON( ID_PROPERTY_RESET_TO_DEFAULT, WxPropertyWindow_Base::OnPropItemButton )
	EVT_MOTION( WxPropertyWindow_Base::OnMouseMove )
	EVT_CHAR( WxPropertyWindow_Base::OnChar )
END_EVENT_TABLE()

void WxPropertyWindow_Base::CreateItem(wxWindow* Parent, WxPropertyWindow_Base* InParentItem,
	WxPropertyWindow* InPropertyWindow, UProperty* InProperty, INT InPropertyOffset,
	INT InArrayIdx, UBOOL bInAllowCustomControls)
{
	const bool bCreated = wxWindow::Create(Parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
		wxCLIP_CHILDREN | wxCLIP_SIBLINGS);
	check(bCreated);
	IndentX = 0;
	ParentItem = InParentItem;
	TopPropertyWindow = InPropertyWindow;
	Next = Prev = NULL;
	Property = InProperty;
	PropertyOffset = InPropertyOffset;
	ArrayIndex = InArrayIdx;
	bExpanded = bCanBeExpanded = FALSE;
	ChildHeight = PROP_ItemHeight;
	ChildSpacer = LastX = 0;
	bSorted = ParentItem ? ParentItem->bSorted : TRUE;
	PropertyClass = NULL;
	bAllowCustomControls = bInAllowCustomControls;
	RegisterCreation();
}

namespace
{
template<typename Proxy, SIZE_T NumProxies>
Proxy* MakePropertyProxy(WxPropertyWindow_Base* Item, UClass* CustomClass, UClass* (&Classes)[NumProxies])
{
	if (!CustomClass)
	{
		for (UClass* Class : Classes)
		{
			if (Class->GetDefaultObject<Proxy>()->Supports(Item, Item->ArrayIndex))
			{
				CustomClass = Class;
			}
		}
	}
	return ConstructObject<Proxy>(CustomClass ? CustomClass : Proxy::StaticClass());
}
}

void WxPropertyWindow_Base::FinishSetUp(UProperty* InProperty)
{
	bSingleSelectOnly = InProperty && GetReadAddress(this, TRUE);
	const UBOOL bHasObject = Cast<UObjectProperty>(InProperty) && GetReadAddress(this, FALSE);
	bEditInline = bHasObject && (InProperty->PropertyFlags & CPF_EditInline);
	bEditInlineUse = bHasObject && (InProperty->PropertyFlags & CPF_EditInlineUse);
	if (InProperty && InProperty->HasMetaData(TEXT("tooltip")))
	{
		SetToolTip(*InProperty->GetMetaData(TEXT("tooltip")));
	}

	if (!Property)
	{
		DrawProxy = ConstructObject<UPropertyDrawProxy>(UPropertyDrawProxy::StaticClass());
		InputProxy = ConstructObject<UPropertyInputProxy>(UPropertyInputProxy::StaticClass());
		return;
	}

	UClass* DrawClass = NULL;
	UClass* InputClass = NULL;
	if (bAllowCustomControls)
	{
		UCustomPropertyItemBindings* Bindings = UCustomPropertyItemBindings::StaticClass()->GetDefaultObject<UCustomPropertyItemBindings>();
		DrawClass = Bindings->GetCustomDrawProxy(this, ArrayIndex);
		InputClass = Bindings->GetCustomInputProxy(this, ArrayIndex);
	}

	UClass* StandardDrawProxies[] =
	{
		UPropertyDrawRotationHeader::StaticClass(),
		UPropertyDrawRotation::StaticClass(),
		UPropertyDrawNumeric::StaticClass(),
		UPropertyDrawColor::StaticClass(),
		UPropertyDrawBool::StaticClass(),
		UPropertyDrawArrayHeader::StaticClass(),
	};
	UClass* StandardInputProxies[] =
	{
		UPropertyInputArrayItem::StaticClass(),
		UPropertyInputColor::StaticClass(),
		UPropertyInputBool::StaticClass(),
		UPropertyInputNumeric::StaticClass(),
		UPropertyInputInteger::StaticClass(),
		UPropertyInputText::StaticClass(),
		UPropertyInputRotation::StaticClass(),
		UPropertyInputEditInline::StaticClass(),
		UPropertyInputCombo::StaticClass(),
		UPropertyInputArray::StaticClass(),
		UPropertyInputCurves::StaticClass(),
	};
	DrawProxy = MakePropertyProxy<UPropertyDrawProxy>(this, DrawClass, StandardDrawProxies);
	InputProxy = MakePropertyProxy<UPropertyInputProxy>(this, InputClass, StandardInputProxies);
}

WxPropertyWindow_Base::~WxPropertyWindow_Base()
{
	if (DrawProxy) DrawProxy->MarkPendingKill();

	if (InputProxy)
	{
		if (UPropertyInputCurves* Curves = Cast<UPropertyInputCurves>(InputProxy))
		{
			if (Curves->CurveWindow)
			{
				Curves->CurveWindow->Disconnect(wxEVT_DESTROY,
					wxWindowDestroyEventHandler(WxPropertyWindow_Base::OnCurveWindowDestroyed), NULL, this);
				Curves->CurveWindow->Close(true);
				Curves->CurveWindow->Destroy();
				Curves->CurveWindow = NULL;
			}
		}
		InputProxy->MarkPendingKill();
	}

	WxPropertyWindow* pw = IsCreated() ? FindPropertyWindow() : NULL;

	if( pw && pw->LastFocused == this )
		pw->LastFocused = NULL;
}

BYTE* WxPropertyWindow_Base::GetBase( BYTE* Base )
{
	return ParentItem ? ParentItem->GetContents( Base ) : NULL;
}

BYTE* WxPropertyWindow_Base::GetContents( BYTE* Base )
{
	return GetBase( Base );
}

UObject* WxPropertyWindow_Base::GetParentObject()
{
	return ParentItem->GetParentObject();
}

BYTE* WxPropertyWindow_Base::GetDefaultValueAddress(UObject* Object)
{
	if (!Property)
	{
		return NULL;
	}
	UObject* Archetype = Object->GetArchetype();
	return Archetype ? GetBase(reinterpret_cast<BYTE*>(Archetype)) : NULL;
}

UBOOL WxPropertyWindow_Base::HasModifiedValue()
{
	if (!Property)
	{
		return FALSE;
	}

	const TArray<UObject*>& Objects = FindObjectItemParent()->Objects;
	const UBOOL bStaticArray = ArrayIndex == INDEX_NONE && Property->ArrayDim > 1;
	const INT Count = bStaticArray ? Property->ArrayDim : 1;
	for (INT Index = 0; Index < Objects.Num(); ++Index)
	{
		UObject* Object = Objects(Index);
		BYTE* Value = GetBase(reinterpret_cast<BYTE*>(Object));
		BYTE* Default = GetDefaultValueAddress(Object);
		if (!Value)
		{
			continue;
		}
		for (INT Element = 0; Element < Count; ++Element)
		{
			const INT Offset = Element * Property->ElementSize;
			if (!Default || !Property->Identical(Value + Offset, Default + Offset))
			{
				return TRUE;
			}
		}
	}
	return FALSE;
}

void WxPropertyWindow_Base::ResetToDefault()
{
	if (!Property || (Property->PropertyFlags & CPF_EditConst))
	{
		return;
	}

	WxPropertyWindow* Window = FindPropertyWindow();
	++Window->RefreshLock;
	Window->NotifyPreChange(Property);
	const TArray<UObject*>& Objects = FindObjectItemParent()->Objects;
	for (INT Index = 0; Index < Objects.Num(); ++Index)
	{
		UObject* Object = Objects(Index);
		BYTE* Value = GetBase(reinterpret_cast<BYTE*>(Object));
		BYTE* Default = GetDefaultValueAddress(Object);
		if (!Value || !Default) continue;

		Object->PreEditChange(Property);
		Object->Modify();
		if (ArrayIndex == INDEX_NONE && Property->ArrayDim > 1)
		{
			Property->CopyCompleteValue(Value, Default, Object, Object);
		}
		else
		{
			Property->CopySingleValue(Value, Default, Object, Object);
		}
		Object->MarkPackageDirty();
		FPropertyChangedEvent Change(Property);
		Object->PostEditChangeProperty(Change);
	}
	Window->NotifyPostChange(Property);
	--Window->RefreshLock;
	Window->DeferRefresh();
}

FString WxPropertyWindow_Base::GetPropertyText()
{
	FString Result;
	if (Property)
	{
		if (BYTE* Data = GetReadAddress(this, bSingleSelectOnly))
		{
			Property->ExportTextItem(Result, Data, Data, NULL, PPF_Localized);
		}
	}
	return Result;
}

// Follows the window chain upwards until it finds the top level window, which is the property window

WxPropertyWindow* WxPropertyWindow_Base::FindPropertyWindow()
{
	return TopPropertyWindow;
}

void WxPropertyWindow_Base::OnLeftClick( wxMouseEvent& In )
{
	if( IsOnSplitter( In.GetX() ) )
	{
		// Set up to draw the window splitter
		FindPropertyWindow()->bDraggingSplitter = 1;
		LastX = In.GetX();
		CaptureMouse();
	}
	else
	{
		if( !InputProxy->LeftClick( this, In.GetX(), In.GetY() ) )
		{
			if( bCanBeExpanded )
			{
				// Only expand if clicking on the left side of the splitter
				if( In.GetX() < FindPropertyWindow()->SplitterPos )
				{
					if( bExpanded )
						Collapse();
					else
						Expand();
				}
			}
		}
	}
}

void WxPropertyWindow_Base::DeleteChildItems()
{
	for( INT x = 0 ; x < ChildItems.Num() ; ++x )
		ChildItems(x)->Destroy();

	ChildItems.Empty();

	Next = NULL;
}

void WxPropertyWindow_Base::Expand()
{
	if( bExpanded )
	{
		return;
	}

	bExpanded = 1;

	CreateChildItems();
	FindPropertyWindow()->PositionChildren();

	Refresh();
}

void WxPropertyWindow_Base::Collapse()
{
	if( !bExpanded )
	{
		return;
	}

	bExpanded = 0;

	WxPropertyWindow* PW = FindPropertyWindow();

	DeleteChildItems();

	PW->PositionChildren();
	Refresh();
}

void WxPropertyWindow_Base::OnLeftUnclick( wxMouseEvent& In )
{
	// Stop dragging the splitter

	if( FindPropertyWindow()->bDraggingSplitter )
	{
		FindPropertyWindow()->bDraggingSplitter = 0;
		LastX = 0;
		ReleaseMouse();
		wxSizeEvent se;
		FindPropertyWindow()->OnSize( se );
	}
}

void WxPropertyWindow_Base::OnMouseMove( wxMouseEvent& In )
{
	if( FindPropertyWindow()->bDraggingSplitter )
	{
		FindPropertyWindow()->SplitterPos -= LastX - In.GetX();
		LastX = In.GetX();
		SetCursor( wxCursor( wxCURSOR_SIZEWE ) );
	}

	if( IsOnSplitter( In.GetX() ) )
		SetCursor( wxCursor( wxCURSOR_SIZEWE ) );
	else
		SetCursor( wxCursor( wxCURSOR_ARROW ) );
}

void WxPropertyWindow_Base::OnLeftDoubleClick( wxMouseEvent& In )
{
	FString Value = GetPropertyText();
	UBOOL bForceValue = 0;
	if( !Value.Len() )
	{
		Value = GTrue;
		bForceValue = 1;
	}

	WxPropertyWindow_Objects* objwin = FindObjectItemParent();
	for( INT i = 0 ; i < objwin->Objects.Num() ; i++ )
	{
		InputProxy->DoubleClick( this, objwin->Objects(i), GetBase( (BYTE*)(objwin->Objects(i)) ), *Value, bForceValue );
	}

	Refresh();
}

void WxPropertyWindow_Base::OnSetFocus(wxFocusEvent& Event)
{
	WxPropertyWindow* Window = FindPropertyWindow();
	if (Window->bReadOnly || Window->LastFocused == this || !Property || !InputProxy)
	{
		Event.Skip();
		return;
	}

	Window->FlushFocusedRow();
	Window->LastFocused = this;
	const wxRect Bounds = GetClientRect();
	InputProxy->CreateControls(this, FindObjectItemParent()->BaseClass,
		wxRect(Bounds.x + Window->SplitterPos, Bounds.y,
			Bounds.width - Window->SplitterPos, PROP_ItemHeight),
		*GetPropertyText());

	if (InputProxy->GetRequiredHeight() > ChildHeight)
		Window->PositionChildren();
	Refresh();
	Event.Skip();
}

// Creates any child items for any properties within this item

void WxPropertyWindow_Base::CreateChildItems()
{
}

// Creates a path to the current item

FString WxPropertyWindow_Base::GetPath()
{
	FString Name;

	if( ParentItem )
	{
		Name += ParentItem->GetPath();
		Name += TEXT(".");
	}

	if( Property )
		Name += Property->GetName();

	return Name;
}

void WxPropertyWindow_Base::RememberExpandedItems( TArray<FString>* InExpandedItems )
{
	if( bExpanded )
	{
		new( *InExpandedItems )FString( GetPath() );

		for( INT x = 0 ; x < ChildItems.Num() ; ++x )
			ChildItems(x)->RememberExpandedItems( InExpandedItems );
	}
}

void WxPropertyWindow_Base::RestoreExpandedItems( TArray<FString>* InExpandedItems )
{
	if( InExpandedItems->FindItemIndex( GetPath() ) != INDEX_NONE )
	{
		Expand();

		for( INT x = 0 ; x < ChildItems.Num() ; ++x )
			ChildItems(x)->RestoreExpandedItems( InExpandedItems );
	}
}

// Follows the chain of items upwards until it finds the object window that houses this item.

WxPropertyWindow_Objects* WxPropertyWindow_Base::FindObjectItemParent()
{
	wxWindow* Ret = this;

	while( !wxDynamicCast( Ret, WxPropertyWindow_Objects ) )
	{
		Ret = Ret->GetParent();
		if( wxDynamicCast( Ret, WxPropertyWindow_Objects ) )
			break;
	}

	return wxDynamicCast( Ret, WxPropertyWindow_Objects );
}

BYTE* WxPropertyWindow_Base::GetReadAddress( WxPropertyWindow_Base* InItem, UBOOL InRequiresSingleSelection )
{
	return ParentItem ? ParentItem->GetReadAddress( InItem, InRequiresSingleSelection ) : NULL;
}

void WxPropertyWindow_Base::OnPropItemButton( wxCommandEvent& In )
{
	switch( In.GetId() )
	{
		case ID_PROP_PB_ADD:
			InputProxy->ButtonClick( this, PB_Add );
			break;
		case ID_PROP_PB_EMPTY:
			InputProxy->ButtonClick( this, PB_Empty );
			break;
		case ID_PROP_PB_INSERT:
			InputProxy->ButtonClick( this, PB_Insert );
			break;
		case ID_PROP_PB_DELETE:
			InputProxy->ButtonClick( this, PB_Delete );
			break;
		case ID_PROP_PB_BROWSE:
			InputProxy->ButtonClick( this, PB_Browse );
			break;
		case ID_PROPERTY_PICK_COLOR:
			InputProxy->ButtonClick( this, PB_Pick );
			break;
		case ID_PROP_PB_CLEAR:
			InputProxy->ButtonClick( this, PB_Clear );
			break;
		case ID_PROP_PB_FIND:
			InputProxy->ButtonClick( this, PB_Find );
			break;
		case ID_PROP_PB_USE:
			InputProxy->ButtonClick( this, PB_Use );
			break;
		case ID_PROP_PB_DUPLICATE:
			InputProxy->ButtonClick(this, PB_Duplicate);
			break;
		case ID_PROP_PB_CURVEEDIT:
			InputProxy->ButtonClick(this, PB_CurveEdit);
			break;
		case ID_PROPERTY_RESET_TO_DEFAULT:
			InputProxy->ButtonClick(this, PB_ResetToDefault);
			break;
		case ID_PROP_PB_NEWOBJECT:
			InputProxy->ButtonClick( this, PB_NewObject );
			break;
	}
}

void WxPropertyWindow_Base::OnCurveWindowDestroyed(wxWindowDestroyEvent& Event)
{
	if (UPropertyInputCurves* Curves = Cast<UPropertyInputCurves>(InputProxy))
	{
		if (Event.GetEventObject() == Curves->CurveWindow)
		{
			Curves->CurveWindow = NULL;
		}
	}
	Event.Skip();
}

void WxPropertyWindow_Base::OnEditInlineNewClass( wxCommandEvent& In )
{
	UClass** SelectedClass = ClassMap.Find(In.GetId());
	if (!SelectedClass)
	{
		return;
	}
	InputProxy->EditInlineNewObject(this, *SelectedClass);
}

// Creates a new object (for editinline functionality)

void WxPropertyWindow_Base::NewObject( UClass* InClass, UObject* InParent )
{
	UObject* NewObject = NULL;

	UObject* UseOuter = (InClass->IsChildOf(UComponent::StaticClass()) || InParent->IsA(UClass::StaticClass()) ? InParent : InParent->GetOuter());
	NewObject = GEngine->StaticConstructObject( InClass, UseOuter, NAME_None, RF_Public|((InClass->ClassFlags&CLASS_Localized) ? RF_PerObjectLocalized : 0) );

	if( NewObject )
		InputProxy->SendTextToObjects( this, *NewObject->GetPathName() );
}

// Checks to see if an X position is on top of the property windows splitter bar

UBOOL WxPropertyWindow_Base::IsOnSplitter( INT InX )
{
	return abs( InX - FindPropertyWindow()->SplitterPos ) < 3;
}

// Expands all category items belonging to this window

void WxPropertyWindow_Base::ExpandCategories()
{
	for( INT x = 0 ; x < ChildItems.Num() ; ++x )
		if( wxDynamicCast( ChildItems(x), WxPropertyWindow_Category ) )
			ChildItems(x)->Expand();
}

void WxPropertyWindow_Base::OnChar( wxKeyEvent& In )
{
	WxPropertyWindow* pw = FindPropertyWindow();

	InputProxy->SendToObjects( this );
	if( ParentItem )
		ParentItem->Refresh();

	switch( In.GetKeyCode() )
	{
		case WXK_DOWN:
		{
			pw->MoveToNextItem( this );
		}
		break;

		case WXK_UP:
		{
			pw->MoveToPrevItem( this );
		}
		break;

		case WXK_TAB:
		{
			if( In.ShiftDown() )
				pw->MoveToPrevItem( this );
			else
				pw->MoveToNextItem( this );
		}
		break;

		case WXK_RETURN:
		{
			// Pressing ENTER on a struct header item will toggle it's expanded status\

			if( Cast<UStructProperty>(Property) )
			{
				if( bExpanded )
				{
					Collapse();
				}
				else
				{
					Expand();
					pw->MoveToNextItem( this );
				}
			}
		}
		break;
	}
}

IMPLEMENT_COMPARE_POINTER( WxPropertyWindow_Base, XWindowProperties, { if( wxDynamicCast( A, WxPropertyWindow_Category ) ) return appStricmp( *((WxPropertyWindow_Category*)A)->CategoryName.ToString(), *((WxPropertyWindow_Category*)B)->CategoryName.ToString() ); else return appStricmp( *A->Property->GetName(), *B->Property->GetName() ); } )

void WxPropertyWindow_Base::SortChildren()
{
	if (bSorted && ChildItems.Num() > 1)
	{
		Sort<USE_COMPARE_POINTER(WxPropertyWindow_Base,XWindowProperties)>( ChildItems.GetData(), ChildItems.Num() );
	}
}

void WxPropertyWindow_Base::Serialize( FArchive& Ar )
{
	Ar << InputProxy << DrawProxy;

	for( INT x = 0 ; x < ChildItems.Num() ; ++x )
		ChildItems(x)->Serialize( Ar );
}

/*-----------------------------------------------------------------------------
	WxPropertyWindow_Objects
-----------------------------------------------------------------------------*/

IMPLEMENT_DYNAMIC_CLASS(WxPropertyWindow_Objects,WxPropertyWindow_Base)

BEGIN_EVENT_TABLE( WxPropertyWindow_Objects, WxPropertyWindow_Base )
	EVT_PAINT( WxPropertyWindow_Objects::OnPaint )
END_EVENT_TABLE()

WxPropertyWindow_Objects::WxPropertyWindow_Objects( wxWindow* InParent, WxPropertyWindow_Base* InParentItem, UProperty* InProperty, INT InPropertyOffset, INT InArrayIdx )
	: BaseClass(NULL)
{
	WxPropertyWindow* Owner = InParentItem ? InParentItem->FindPropertyWindow() : static_cast<WxPropertyWindow*>(InParent);
	CreateItem(InParent, InParentItem, Owner, InProperty, InPropertyOffset, InArrayIdx, FALSE);
	FinishSetUp( InProperty );

	bSorted = InParentItem ? InParentItem->bSorted : 1;
	ChildHeight = 0;
}

WxPropertyWindow_Objects::~WxPropertyWindow_Objects()
{
}

void WxPropertyWindow_Objects::CreateChildItems()
{
	if( FindPropertyWindow()->bShowCategories )
		ChildHeight = ChildSpacer = 0;
	else
	{
		ChildHeight = ChildSpacer = PROP_CategorySpacer;
		SetWindowStyleFlag( wxCLIP_CHILDREN|wxCLIP_SIBLINGS );
	}

	Collapse();

	if( bEditInlineUse )
	{
		bCanBeExpanded = 0;
		return;
	}

	// Get a list of unique category names

	TArray<FName> Categories;
	for( TFieldIterator<UProperty> It(BaseClass); It; ++It )
		if( bShowNonEditable || (It->PropertyFlags&CPF_Edit && BaseClass->HideCategories.FindItemIndex(It->Category)==INDEX_NONE) )
			Categories.AddUniqueItem( It->Category );

	// Add the category headers and the child items that belong inside of them

	// !Only show category headers if this is the top level object window (and the parent window allows them)

	if( ParentItem == NULL && FindPropertyWindow()->bShowCategories )
	{
		for( INT x = 0 ; x < Categories.Num() ; ++x )
		{
			WxPropertyWindow_Category* pwc = new WxPropertyWindow_Category( Categories(x), BaseClass, this, this, NULL, OFFSET_None, INDEX_NONE );
			ChildItems.AddItem( pwc );

			if( BaseClass->AutoExpandCategories.FindItemIndex(Categories(x)) != INDEX_NONE )
			{
				pwc->Expand();
			}
		}
	}
	else
	{
		TArray<UProperty*> Properties;

		for( TFieldIterator<UProperty> It(BaseClass); It; ++It )
			if( bShowNonEditable || (It->PropertyFlags&CPF_Edit && BaseClass->HideCategories.FindItemIndex(It->Category)==INDEX_NONE) )
				Properties.AddItem( *It );

		for( INT x = 0 ; x < Properties.Num() ; ++x )
			ChildItems.AddItem( WxPropertyWindow_Item::CreatePropertyItem(this, Properties(x), Properties(x)->Offset, INDEX_NONE ));
	}

	SortChildren();

}

// Adds a new object to the list

void WxPropertyWindow_Objects::AddObject( UObject* InObject )
{
	Objects.AddUniqueItem( InObject );
}

// Removes an object from the list

void WxPropertyWindow_Objects::RemoveObject( UObject* InObject )
{
	INT idx = Objects.FindItemIndex( InObject );

	if( idx != INDEX_NONE )
		Objects.Remove( idx, 1 );
	
	if( !Objects.Num() )
	{
		Collapse();
	}
}

// Removes all objects from the list

void WxPropertyWindow_Objects::RemoveAllObjects()
{
	while( Objects.Num() )
		RemoveObject( Objects(0) );
}

// When the object list is finalized, call this function to finish the property window set up

void WxPropertyWindow_Objects::Finalize()
{
	BaseClass = GetBestBaseClass();
	Expand();

	// Only automatically expand and position the child windows if this is the top level object window

	if( this == FindPropertyWindow()->Root )
	{
		bExpanded = 1;
		FindPropertyWindow()->ThumbPos = 0;
		FindPropertyWindow()->PositionChildren();
	}

	WxPropertyWindowFrame* ParentFrame = wxDynamicCast(GetParent()->GetParent(),WxPropertyWindowFrame);
	if( ParentFrame )		ParentFrame->UpdateTitle();
}

// Looks at the Objects array and returns the best base class

UClass* WxPropertyWindow_Objects::GetBestBaseClass()
{
	UClass* BestClass = NULL;

	for( INT x = 0 ; x < Objects.Num() ; ++x )
	{
		check( Objects(x)->GetClass() );

		if( !BestClass )	BestClass = Objects(x)->GetClass();

		while( !Objects(x)->GetClass()->IsChildOf( BestClass ) )
			BestClass = BestClass->GetSuperClass();
	}

	return BestClass;
}

BYTE* WxPropertyWindow_Objects::GetReadAddress( WxPropertyWindow_Base* InItem, UBOOL InRequiresSingleSelection )
{
	if( !Objects.Num() )									return NULL;
	if( !InItem->Property )									return NULL;
	if( InRequiresSingleSelection && Objects.Num() > 1 )	return NULL;

	// If this item is the child of an array, return NULL if there is a different number
	// of items in the array in different objects, when multi-selecting.

	if( Cast<UArrayProperty>(InItem->Property->GetOuter()) )
	{
		INT Num = ((FScriptArray*)InItem->ParentItem->GetBase((BYTE*)Objects(0)))->Num();
		for( INT i = 1 ; i < Objects.Num() ; i++ )
			if( Num != ((FScriptArray*)InItem->ParentItem->GetBase((BYTE*)Objects(i)))->Num() )
				return NULL;
	}

	BYTE* Base = InItem->GetBase( (BYTE*)(Objects(0)) );
	if (!Base) return NULL;

	// If the item is an array itself, return NULL if there are a different number of
	// items in the array in different objects, when multi-selecting.

	if( Cast<UArrayProperty>(InItem->Property) )
	{
		INT Num = ((FScriptArray*)InItem->GetBase( (BYTE*)Objects(0) ))->Num();
		for( INT i = 1 ; i < Objects.Num() ; i++ )
			if( Num != ((FScriptArray*)InItem->GetBase((BYTE*)Objects(i)))->Num() )
				return NULL;
	}
	else
	{
		// Checks to see if the value of this property is the same in all selected objects.  If not, it returns NULL.

		for( INT i = 1 ; i < Objects.Num() ; i++ )
			if( !InItem->Property->Identical( Base, InItem->GetBase( (BYTE*)Objects(i) ) ) )
				return NULL;
	}

	// Everything checked out and we have a usable memory address...

	return Base;
}

BYTE* WxPropertyWindow_Objects::GetBase( BYTE* Base )
{
	return Base;
}

UObject* WxPropertyWindow_Objects::GetParentObject()
{
	return Objects(0);
}

void WxPropertyWindow_Objects::Expand()
{
	WxPropertyWindow_Base::Expand();
}

void WxPropertyWindow_Objects::OnPaint( wxPaintEvent& In )
{
	wxPaintDC dc( this );

	if( FindPropertyWindow()->bShowCategories || FindPropertyWindow()->Root != this )
	{
		In.Skip();
		return;
	}

	wxRect rc = GetClientRect();

	dc.SetBrush( wxBrush( wxColour(64,64,64), wxSOLID ) );
	dc.SetPen( *wxMEDIUM_GREY_PEN );

	dc.DrawRoundedRectangle( rc.x+1,rc.y+1, rc.width-2,rc.height-2, 5 );
}

FString WxPropertyWindow_Objects::GetPath()
{
	FString Name;

	if( ParentItem )
	{
		Name += ParentItem->GetPath();
		Name += TEXT(".");
	}

	Name += TEXT("Object");

	return Name;
}

/*-----------------------------------------------------------------------------
	WxPropertyWindow_Category
-----------------------------------------------------------------------------*/

IMPLEMENT_DYNAMIC_CLASS(WxPropertyWindow_Category,WxPropertyWindow_Base)

BEGIN_EVENT_TABLE( WxPropertyWindow_Category, WxPropertyWindow_Base )
	EVT_LEFT_DOWN( WxPropertyWindow_Category::OnLeftClick )
	EVT_PAINT( WxPropertyWindow_Category::OnPaint )
	EVT_MOTION( WxPropertyWindow_Category::OnMouseMove )
END_EVENT_TABLE()

WxPropertyWindow_Category::WxPropertyWindow_Category( FName InCategoryName, UClass* InBaseClass, wxWindow* InParent, WxPropertyWindow_Base* InParentItem, UProperty* InProperty, INT InPropertyOffset, INT InArrayIdx )
	: CategoryName(InCategoryName)
{
	CreateItem(InParent, InParentItem, InParentItem->FindPropertyWindow(),
		InProperty, InPropertyOffset, InArrayIdx, FALSE);
	FinishSetUp( InProperty );

	ChildHeight = PROP_CategoryHeight;
	ChildSpacer = PROP_CategorySpacer;

	SetWindowStyleFlag( wxCLIP_CHILDREN|wxCLIP_SIBLINGS );
}

WxPropertyWindow_Category::~WxPropertyWindow_Category()
{
}

void WxPropertyWindow_Category::OnPaint( wxPaintEvent& In )
{
	wxPaintDC dc( this );

	wxRect rc = GetClientRect();

	dc.SetFont( *wxNORMAL_FONT );

	dc.SetBrush( wxBrush( wxColour(64,64,64), wxSOLID ) );
	dc.SetPen( *wxMEDIUM_GREY_PEN );
	wxFont Font = dc.GetFont();
	Font.SetWeight( wxBOLD );
	dc.SetFont( Font );

	// Only top level categories have the round edged borders

	if( GetParent() == FindPropertyWindow()->Root )
		dc.DrawRoundedRectangle( rc.x+1,rc.y+1, rc.width-2,rc.height-2, 5 );

	dc.SetTextForeground( *wxWHITE );
	dc.DrawText( *CategoryName.ToString(), rc.x+4+ARROW_Width,rc.y+3 );
}

void WxPropertyWindow_Category::CreateChildItems()
{
	TArray<UProperty*> Properties;

	// The parent of a category window has to be an object window.

	WxPropertyWindow_Objects* itemobj = FindObjectItemParent();

	// Get a list of properties that are in the same category

	for( TFieldIterator<UProperty> It(itemobj->BaseClass); It; ++It )
		if (It->Category == CategoryName && (itemobj->bShowNonEditable || (It->PropertyFlags & CPF_Edit)))
		{
			Properties.AddItem( *It );
		}

	for( INT x = 0 ; x < Properties.Num() ; ++x )
		ChildItems.AddItem( WxPropertyWindow_Item::CreatePropertyItem(this, Properties(x), Properties(x)->Offset, INDEX_NONE ));

	SortChildren();
}

void WxPropertyWindow_Category::OnLeftClick( wxMouseEvent& In )
{
	if( bExpanded )
		Collapse();
	else
		Expand();
}

void WxPropertyWindow_Category::OnMouseMove( wxMouseEvent& In )
{
	// Blocks message from the base class
	In.Skip();
}

FString WxPropertyWindow_Category::GetPath()
{
	FString Name;

	if( ParentItem )
	{
		Name += ParentItem->GetPath();
		Name += TEXT(".");
	}

	Name += *CategoryName.ToString();

	return Name;
}

/*-----------------------------------------------------------------------------
	WxPropertyWindow_Item
-----------------------------------------------------------------------------*/

IMPLEMENT_DYNAMIC_CLASS(WxPropertyWindow_Item, WxPropertyWindow_Base)

BEGIN_EVENT_TABLE( WxPropertyWindow_Item, WxPropertyWindow_Base )
	EVT_PAINT( WxPropertyWindow_Item::OnPaint )
	EVT_TEXT_ENTER( ID_PROPWINDOW_EDIT, WxPropertyWindow_Item::OnInputTextEnter )
	EVT_TEXT( ID_PROPWINDOW_EDIT, WxPropertyWindow_Item::OnInputTextChanged )
	EVT_COMBOBOX( ID_PROPWINDOW_COMBOBOX, WxPropertyWindow_Item::OnInputComboBox )
END_EVENT_TABLE()

WxPropertyWindow_Item* WxPropertyWindow_Item::CreatePropertyItem(
	WxPropertyWindow_Base* Parent, UProperty* Property, INT Offset, INT Index)
{
	UCustomPropertyItemBindings* Bindings = UCustomPropertyItemBindings::StaticClass()->GetDefaultObject<UCustomPropertyItemBindings>();
	WxPropertyWindow_Item* Item = Bindings->GetCustomPropertyWindow(Property, Index);
	if (!Item)
	{
		Item = new WxPropertyWindow_Item;
	}
	Item->CreateItem(Parent, Parent, Parent->FindPropertyWindow(), Property, Offset, Index, TRUE);
	return Item;
}

void WxPropertyWindow_Item::CreateItem(wxWindow* InParent, WxPropertyWindow_Base* InParentItem,
	WxPropertyWindow* InPropertyWindow, UProperty* InProperty, INT InPropertyOffset,
	INT InArrayIdx, UBOOL bInAllowCustomControls)
{
	WxPropertyWindow_Base::CreateItem(InParent, InParentItem, InPropertyWindow, InProperty,
		InPropertyOffset, InArrayIdx, bInAllowCustomControls);
	FinishSetUp( InProperty );

	bCanBeExpanded = 0;

	if(	Cast<UStructProperty>(InProperty)
			||	( Cast<UArrayProperty>(InProperty) && GetReadAddress(this,0) )
			||  bEditInline
			||	( InProperty->ArrayDim > 1 && InArrayIdx == -1 ) )
		bCanBeExpanded = 1;
}

WxPropertyWindow_Item::~WxPropertyWindow_Item()
{
}

void WxPropertyWindow_Item::OnPaint( wxPaintEvent& In )
{
	wxPaintDC dc( this );

	wxColour basecolor = wxSystemSettings::GetColour(wxSYS_COLOUR_3DFACE);
	wxColour lightcolor( basecolor.Red()-32, basecolor.Green()-32, basecolor.Blue()-32 );
	wxColour lightercolor( basecolor.Red()-24, basecolor.Green()-24, basecolor.Blue()-24 );
	INT SplitterPos = FindPropertyWindow()->SplitterPos-2;

	wxRect rc = GetClientRect();

	if( FindPropertyWindow()->LastFocused == this )
	{
		wxColour HighlightClr = wxColour( basecolor.Red(), 255, basecolor.Blue() );
		dc.SetBrush( wxBrush( HighlightClr, wxSOLID ) );
		dc.SetPen( wxPen( HighlightClr, 1, wxSOLID ) );
		dc.DrawRectangle( wxRect( rc.x, rc.y, rc.GetWidth(), PROP_ItemHeight ) );
	}

	dc.SetFont( *wxNORMAL_FONT );

	if( bCanBeExpanded )
	{
		dc.SetTextBackground( lightcolor );

		dc.SetBrush( wxBrush( lightcolor, wxSOLID ) );
		dc.SetPen( wxPen( lightcolor, 1, wxSOLID ) );
		wxRect wkrc( rc.x + IndentX, rc.y, rc.width - IndentX, rc.height );
		dc.DrawRectangle( wkrc );

		dc.DrawBitmap( bExpanded ? GPropertyWindowManager->ArrowDownB : GPropertyWindowManager->ArrowRightB, IndentX,wkrc.y+((PROP_ItemHeight - GPropertyWindowManager->ArrowDownB.GetHeight())/2), 1 );
	}

	// Thin line on top to act like separator

	dc.SetPen( wxPen( lightercolor, 1, wxSOLID ) );
	dc.DrawLine( 0,0, rc.GetWidth(),0 );
	dc.DrawLine( SplitterPos,0, SplitterPos,rc.GetHeight() );

	//
	// LEFT SIDE OF SPLITTER
	//

	dc.SetClippingRegion( rc.x,rc.y, SplitterPos-2,rc.GetHeight() );

	// If this item has focus, draw the text in bold

	if( FindPropertyWindow()->LastFocused == this )
	{
		wxFont Font = dc.GetFont();
		Font.SetWeight( wxBOLD );
		dc.SetFont( Font );
	}

	// Draw the text

	FString LeftText;
	if( ArrayIndex==-1 )
		LeftText = Property->GetName();
	else
		LeftText = *FString::Printf(TEXT("[%i]"), ArrayIndex );

	INT W, H, YOffset;
	dc.GetTextExtent( *LeftText, &W, &H );
	YOffset = (PROP_ItemHeight - H) / 2;
	dc.DrawText( *LeftText, rc.x+IndentX+( bCanBeExpanded ? ARROW_Width : 0 ),rc.y+YOffset );

	dc.DestroyClippingRegion();

	//
	// RIGHT SIDE OF SPLITTER
	//

	// Set up a proper clipping area and tell the draw proxy to draw the value

	dc.SetClippingRegion( SplitterPos+2,rc.y, rc.GetWidth()-(SplitterPos+2),rc.GetHeight() );

	BYTE* ValueAddress = GetReadAddress( this, bSingleSelectOnly );
	wxRect ValueRect( SplitterPos+2,0, rc.GetWidth()-(SplitterPos+2),PROP_ItemHeight );

	if( ValueAddress )
		DrawProxy->Draw( &dc, ValueRect, ValueAddress, Property, ArrayIndex, InputProxy );
	else
		DrawProxy->DrawUnknown( &dc, ValueRect );

	dc.DestroyClippingRegion();

	// Clean up

	dc.SetBrush( wxNullBrush );
	dc.SetPen( wxNullPen );
}

void WxPropertyWindow_Item::OnInputTextChanged( wxCommandEvent& In )
{
	Refresh();
}

void WxPropertyWindow_Item::OnInputTextEnter( wxCommandEvent& In )
{
	if (!FindPropertyWindow()->bAllowEnterKeyToApplyChanges)
	{
		In.Skip();
		return;
	}
	InputProxy->SendToObjects( this );
	FindPropertyWindow()->MoveToNextItem( this );
	ParentItem->Refresh();
	Refresh();
}

void WxPropertyWindow_Item::OnInputComboBox( wxCommandEvent& In )
{
	InputProxy->SendToObjects( this );
	Refresh();
}

void WxPropertyWindow_Item::CreateChildItems()
{
	UStructProperty* StructProperty = Cast<UStructProperty>(Property);
	UArrayProperty* ArrayProperty = Cast<UArrayProperty>(Property);
	UObjectProperty* ObjectProperty = Cast<UObjectProperty>(Property);

	bSorted = ParentItem ? ParentItem->bSorted : 1;

	if( Property->ArrayDim > 1 && ArrayIndex == -1 )
	{
		// Expand array.
		bSorted = 0;
		for( INT i = 0 ; i < Property->ArrayDim ; i++ )
			ChildItems.AddItem( WxPropertyWindow_Item::CreatePropertyItem(this, Property, i*Property->ElementSize, i ));
	}
	else if( ArrayProperty )
	{
		// Expand array.
		bSorted = 0;
		FScriptArray* Array = (FScriptArray*)GetReadAddress( this, bSingleSelectOnly );
		if( Array )
			for( INT i = 0 ; i < Array->Num() ; i++ )
			{
				ChildItems.AddItem( WxPropertyWindow_Item::CreatePropertyItem(this, ArrayProperty->Inner, i*ArrayProperty->Inner->ElementSize, i ));
			}
	}
	else if( StructProperty )
	{
		// Expand struct.
		for( TFieldIterator<UProperty> It(StructProperty->Struct); It; ++It )
			if (FindObjectItemParent()->bShowNonEditable || (It->PropertyFlags & CPF_Edit))
				ChildItems.AddItem( WxPropertyWindow_Item::CreatePropertyItem(this, *It, It->Offset, INDEX_NONE ));
	}
	else if( ObjectProperty )
	{
		BYTE* ReadValue = GetReadAddress( this, bSingleSelectOnly );
		if( ReadValue )
		{
			UObject* obj = *(UObject**)ReadValue;
			if( obj )
			{
				INT idx = ChildItems.AddItem( new WxPropertyWindow_Objects( this, this, NULL, OFFSET_None, INDEX_NONE ) );
				((WxPropertyWindow_Objects*)ChildItems(idx))->AddObject( obj );
				((WxPropertyWindow_Objects*)ChildItems(idx))->Finalize();
			}
			else
			{
				PropertyClass = ObjectProperty->PropertyClass;
			}
		}
	}

	SortChildren();
}

BYTE* WxPropertyWindow_Item::GetBase(BYTE* Base)
{
	if (Cast<UArrayProperty>(ParentItem->Property))
	{
		FScriptArray* Array = reinterpret_cast<FScriptArray*>(ParentItem->GetBase(Base));
		if (!Array || !Array->IsValidIndex(ArrayIndex))
		{
			return NULL;
		}
		return static_cast<BYTE*>(Array->GetData()) + PropertyOffset;
	}
	BYTE* ParentValue = ParentItem->GetContents(Base);
	return ParentValue ? ParentValue + PropertyOffset : NULL;
}

BYTE* WxPropertyWindow_Item::GetContents(BYTE* Base)
{
	Base = GetBase(Base);
	if (Base && Cast<UArrayProperty>(Property))
	{
		return static_cast<BYTE*>(reinterpret_cast<FScriptArray*>(Base)->GetData());
	}
	return Base;
}
