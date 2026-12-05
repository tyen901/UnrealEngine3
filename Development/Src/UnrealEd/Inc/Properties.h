#pragma once

constexpr int ID_PROPERTY_PICK_COLOR = 0x3af0;
constexpr int ID_PROPERTY_RESET_TO_DEFAULT = 0x3af6;

#define OFFSET_None				-1
#define PROP_CategoryHeight		20
#define PROP_CategorySpacer		8
#define	PROP_ItemHeight			16
#define PROP_Indent				16
#define ARROW_Width				16

/*-----------------------------------------------------------------------------
	Class hierarchy
-----------------------------------------------------------------------------*/

class WxPropertyWindowFrame;
class WxPropertyWindow;
class WxPropertyWindow_Base;
	class WxPropertyWindow_Objects;
	class WxPropertyWindow_Category;
	class WxPropertyWindow_Item;

class WxPropertyWindow : public wxWindow, public FDeferredInitializationWindow
{
public:
	DECLARE_DYNAMIC_CLASS(WxPropertyWindow)

	WxPropertyWindow();
	virtual void Create(wxWindow* Parent, FNotifyHook* InNotifyHook);
	virtual ~WxPropertyWindow();

	TMap<FName, TArray<FString> > ExpandedItems;
	UBOOL bAllowEnterKeyToApplyChanges = TRUE;
	INT SplitterPos = 175;
	WxPropertyWindow_Base* LastFocused = NULL;
	INT RefreshLock = 0;
	UBOOL bDraggingSplitter = FALSE;
	UBOOL bSorted = TRUE;
	UBOOL bShowCategories = TRUE;
	UBOOL bShowNonEditable = FALSE;
	UBOOL bReadOnly = FALSE;
	UBOOL bHasPendingRebuild = FALSE;
	UBOOL bCanBeHiddenByPropertyWindowManager = FALSE;
	UBOOL bHasPendingRefresh = FALSE;
	wxScrollBar* ScrollBar = NULL;
	INT ThumbPos = 0;
	INT MaxH = 0;
	FNotifyHook* NotifyHook = NULL;

	void SetObject( UObject* InObject, UBOOL InExpandCategories, UBOOL InSorted, UBOOL InShowCategories, UBOOL bShowNonEditable );
	void SetObjectArray( const TArray<UObject*>& InObjects, UBOOL InExpandCategories, UBOOL InSorted, UBOOL InShowCategories, UBOOL bShowNonEditable );
	void FinalizeValues();
	const TArray<UObject*>& GetObjects() const;
	void RemoveObject(UObject* Object);
	UClass* GetObjectBaseClass() const;
	void ExpandAllCategories();
	void CollapseAllCategories();
	void RefreshObject(UObject* Object);
	void DeferRefresh();
	void OnIdle(wxIdleEvent& Event);
	void SetCanBeHidden(UBOOL bHide) { bCanBeHiddenByPropertyWindowManager = bHide; }
	void SetAllowEnterKeyToApplyChanges(UBOOL bAllow) { bAllowEnterKeyToApplyChanges = bAllow; }

	void MoveToNextItem( WxPropertyWindow_Base* InItem );
	void MoveToPrevItem( WxPropertyWindow_Base* InItem );

	void RestoreExpandedItems();
	void RememberExpandedItems();

	void NotifyPreChange(UProperty* PropertyAboutToChange);
	void NotifyPostChange(UProperty* PropertyThatChanged);
	void PositionChildren();
	INT PositionChild( WxPropertyWindow_Base* InItem, INT InX, INT InY );
	UBOOL IsItemShown( WxPropertyWindow_Base* InItem );
	void UpdateScrollBar();
	void OnScroll( wxScrollEvent& In );
	void OnMouseWheel( wxMouseEvent& In );
	void OnSize( wxSizeEvent& In );
	class WxPropertyWindow_Objects* GetRoot() const { return Root; }

	void Serialize( FArchive& Ar );

	DECLARE_EVENT_TABLE()

private:

	void Finalize( UBOOL InExpandCategories, UBOOL InSorted, UBOOL InShowCategories, UBOOL bShowNonEditable );
	void RemoveAllObjects();
	void FlushFocusedRow();
	void LinkChildren();
	WxPropertyWindow_Base* LinkChildrenForItem( WxPropertyWindow_Base* InItem );

	class WxPropertyWindow_Objects* Root = NULL;	// The first item window of this property window

	friend WxPropertyWindowFrame;
	friend WxPropertyWindow_Base;
	friend WxPropertyWindow_Objects;
	friend WxPropertyWindow_Category;
};

class WxPropertyWindowToolBar;

class WxPropertyWindowFrame : public wxFrame, public FDeferredInitializationWindow
{
public:
	DECLARE_DYNAMIC_CLASS(WxPropertyWindowFrame);

	virtual ~WxPropertyWindowFrame();
	virtual void Create(wxWindow* Parent, wxWindowID Id, UBOOL bShowToolBar, FNotifyHook* NotifyHook = NULL);
	WxPropertyWindow& GetPropertyWindow() const { return *PropertyWindow; }

	UBOOL IsLocked() const { return bLocked; }
	void SetAllowClose(UBOOL bClose) { bAllowClose = bClose; }
	void UpdateTitle();

private:
	WxPropertyWindow* PropertyWindow;
	UBOOL bAllowClose;
	UBOOL bLocked;
	WxPropertyWindowToolBar* ToolBar;

	void OnClose(wxCloseEvent& Event);
	void OnSize(wxSizeEvent& Event);
	void OnCopy(wxCommandEvent& Event);
	void OnCopyComplete(wxCommandEvent& Event);
	void OnExpandAllCategories(wxCommandEvent& Event);
	void OnCollapseAllCategories(wxCommandEvent& Event);
	void OnLock(wxCommandEvent& Event);
	void OnUpdateLock(wxUpdateUIEvent& Event);
	void CopyObjects(const TArray<UObject*>& Objects) const;

	DECLARE_EVENT_TABLE();
};

/*-----------------------------------------------------------------------------
	WxPropertyWindow_Base

	Base class for all window types that appear in the property window
-----------------------------------------------------------------------------*/

class UPropertyDrawProxy;
class UPropertyInputProxy;

class WxPropertyWindow_Base : public wxWindow, public FDeferredInitializationWindow
{
public:
	DECLARE_DYNAMIC_CLASS(WxPropertyWindow_Base)

	WxPropertyWindow_Base() {}
	virtual void CreateItem(wxWindow* Parent, WxPropertyWindow_Base* InParentItem,
		WxPropertyWindow* InPropertyWindow, UProperty* InProperty, INT InPropertyOffset,
		INT InArrayIdx, UBOOL bInAllowCustomControls);
	virtual ~WxPropertyWindow_Base();

	INT IndentX;										// How far the text label for this item is indented when drawn

	TArray<WxPropertyWindow_Base*> ChildItems;			// The items parented to this one

	UBOOL					bExpanded;					// Is this item expanded?
	UBOOL					bCanBeExpanded;				// Does this item allow expansion?
	WxPropertyWindow_Base*	ParentItem;					// Parent item/window
	WxPropertyWindow*		TopPropertyWindow;
	WxPropertyWindow_Base*	Next;
	WxPropertyWindow_Base*	Prev;
	UProperty*				Property;					// The property being displayed/edited
	UPropertyDrawProxy*		DrawProxy = NULL;					// The proxy used to draw this windows property
	UPropertyInputProxy*	InputProxy = NULL;					// The proxy used to handle user input for this property
	INT						PropertyOffset;				// Offset to the properties data
	INT						ArrayIndex;
	INT						ChildHeight, ChildSpacer;	// Used when the property window is positioning/sizing child items
	INT						LastX;						// The last x position the splitter was at during a drag operation
	UBOOL					bSorted;					// Should the child items of this window be sorted?
	TMap<INT,UClass*>		ClassMap;					// Map of menu identifiers to classes - for editinline popup menus
	UClass*					PropertyClass;				// The base class for creating a list of classes applicable to editinline items

	UBOOL bEditInline;
	UBOOL bEditInlineUse;
	UBOOL bSingleSelectOnly;
	UBOOL bAllowCustomControls;

	void NewObject( UClass* InClass, UObject* InParent );
	BYTE* GetDefaultValueAddress(UObject* Object);
	UBOOL HasModifiedValue();
	void ResetToDefault();
	FString GetPropertyText();
	WxPropertyWindow* FindPropertyWindow();
	WxPropertyWindow_Objects* FindObjectItemParent();
	virtual BYTE* GetReadAddress( WxPropertyWindow_Base* InItem, UBOOL InRequiresSingleSelection );
	virtual BYTE* GetBase( BYTE* Base );
	virtual BYTE* GetContents( BYTE* Base );
	virtual void Expand();
	virtual void Collapse();
	virtual UObject* GetParentObject();
	UBOOL IsOnSplitter( INT InX );
	void ExpandCategories();
	void DeleteChildItems();
	virtual void CreateChildItems();
	virtual FString GetPath();
	void RememberExpandedItems( TArray<FString>* InExpandedItems );
	void RestoreExpandedItems( TArray<FString>* InExpandedItems );
	void FinishSetUp( UProperty* InProperty );

	void OnLeftClick( wxMouseEvent& In );
	void OnLeftUnclick( wxMouseEvent& In );
	void OnLeftDoubleClick( wxMouseEvent& In );
	void OnSize( wxSizeEvent& In );
	void OnSetFocus( wxFocusEvent& In );
	void OnPropItemButton( wxCommandEvent& In );
	void OnEditInlineNewClass( wxCommandEvent& In );
	void OnMouseMove( wxMouseEvent& In );
	void OnChar( wxKeyEvent& In );
	void OnCurveWindowDestroyed(wxWindowDestroyEvent& Event);
	void SortChildren();

	virtual void Serialize( FArchive& Ar );

	DECLARE_EVENT_TABLE()
};

/*-----------------------------------------------------------------------------
	WxPropertyWindow_Objects

	This holds all the child controls and anything related to
	editing the properties of a collection of UObjects.
-----------------------------------------------------------------------------*/

class WxPropertyWindow_Objects : public WxPropertyWindow_Base
{
public:
	DECLARE_DYNAMIC_CLASS(WxPropertyWindow_Objects)

	WxPropertyWindow_Objects()
	{}
	WxPropertyWindow_Objects( wxWindow* InParent, WxPropertyWindow_Base* InParentItem, UProperty* InProperty, INT InPropertyOffset, INT InArrayIdx );
	virtual ~WxPropertyWindow_Objects();

	TArray<UObject*>		Objects;					// The list of objects we are editing properties for
	UClass*					BaseClass;					// The lowest level base class for this items list of objects
	UBOOL bShowNonEditable = FALSE;

	void AddObject( UObject* InObject );
	void RemoveObject( UObject* InObject );
	void RemoveAllObjects();
	void Finalize();
	virtual FString GetPath();

	virtual void CreateChildItems();
	virtual UClass* GetBestBaseClass();
	virtual BYTE* GetReadAddress( WxPropertyWindow_Base* InItem, UBOOL InRequiresSingleSelection );
	virtual BYTE* GetBase( BYTE* Base );
	virtual UObject* GetParentObject();
	virtual void Expand();
	void OnPaint( wxPaintEvent& In );

	DECLARE_EVENT_TABLE()
};

/*-----------------------------------------------------------------------------
	WxPropertyWindow_Category

	The header item for a category of items.
-----------------------------------------------------------------------------*/

class WxPropertyWindow_Category : public WxPropertyWindow_Base
{
public:
	DECLARE_DYNAMIC_CLASS(WxPropertyWindow_Category)

	WxPropertyWindow_Category()
	{}
	WxPropertyWindow_Category( FName InCategoryName, UClass* InBaseClass, wxWindow* InParent, WxPropertyWindow_Base* InParentItem, UProperty* InProperty, INT InPropertyOffset, INT InArrayIdx );
	virtual ~WxPropertyWindow_Category();

	FName					CategoryName;				// The category name

	virtual void CreateChildItems();

	void OnPaint( wxPaintEvent& In );
	void OnLeftClick( wxMouseEvent& In );
	void OnMouseMove( wxMouseEvent& In );
	virtual FString GetPath();

	DECLARE_EVENT_TABLE()
};

/*-----------------------------------------------------------------------------
	WxPropertyWindow_Item
-----------------------------------------------------------------------------*/

class WxPropertyWindow_Item : public WxPropertyWindow_Base
{
public:
	DECLARE_DYNAMIC_CLASS(WxPropertyWindow_Item)
	WxPropertyWindow_Item() {}
	static WxPropertyWindow_Item* CreatePropertyItem(WxPropertyWindow_Base* Parent,
		UProperty* Property, INT Offset, INT Index);
	virtual void CreateItem(wxWindow* Parent, WxPropertyWindow_Base* InParentItem,
		WxPropertyWindow* InPropertyWindow, UProperty* InProperty, INT InPropertyOffset,
		INT InArrayIdx, UBOOL bInAllowCustomControls) override;
	virtual ~WxPropertyWindow_Item();

	virtual void CreateChildItems();
	virtual BYTE* GetBase( BYTE* Base );
	virtual BYTE* GetContents( BYTE* Base );

	void OnPaint( wxPaintEvent& In );
	void OnInputTextEnter( wxCommandEvent& In );
	void OnInputTextChanged( wxCommandEvent& In );
	void OnInputComboBox( wxCommandEvent& In );

	DECLARE_EVENT_TABLE()
};

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
