#pragma once

/*=============================================================================
	PropertyUtils.h: Classes that support the property window

	Revision history:
		* Created by Warren Marshall

	Make sure to update WxPropertyWindow_Base when adding new input and/ or 
	draw proxies.
=============================================================================*/


#define PB_ButtonSz		15

enum ePropButton
{
	PB_Add,
	PB_Empty,
	PB_Insert,
	PB_Delete,
	PB_Browse,
	PB_Pick,
	PB_Clear,
	PB_Find,
	PB_Use,
	PB_NewObject,
	PB_Duplicate,
	PB_CurveEdit,
	PB_ResetToDefault,
};

class UPropertyInputProxy;

/*-----------------------------------------------------------------------------
	UPropertyDrawProxy

	Allows customized drawing for properties
-----------------------------------------------------------------------------*/

class UPropertyDrawProxy : public UObject
{
	DECLARE_CLASS_INTRINSIC(UPropertyDrawProxy,UObject,0,UnrealEd)

	UPropertyDrawProxy() {}

	// Determines if this input proxy supports the specified UProperty
	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx ) { return 0; }

	// Draws the value of InProperty inside of InRect
	virtual void Draw( wxDC* InDC, wxRect InRect, BYTE* InReadAddress, UProperty* InProperty, INT InArrayIdx, UPropertyInputProxy* InInputProxy );

	// Draws a representation of an unknown value (i.e. when multiple objects have different values in the same field)
	virtual void DrawUnknown( wxDC* InDC, wxRect InRect );
};

/*-----------------------------------------------------------------------------
	UPropertyDrawNumeric
-----------------------------------------------------------------------------*/

class UPropertyDrawNumeric : public UPropertyDrawProxy
{
	DECLARE_CLASS_INTRINSIC(UPropertyDrawNumeric,UPropertyDrawProxy,0,UnrealEd)

	UPropertyDrawNumeric() {}

	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx );
	virtual void Draw( wxDC* InDC, wxRect InRect, BYTE* InReadAddress, UProperty* InProperty, INT InArrayIdx, UPropertyInputProxy* InInputProxy );
};

/*-----------------------------------------------------------------------------
	UPropertyDrawColor
-----------------------------------------------------------------------------*/

class UPropertyDrawColor : public UPropertyDrawProxy
{
	DECLARE_CLASS_INTRINSIC(UPropertyDrawColor,UPropertyDrawProxy,0,UnrealEd)

	UPropertyDrawColor() {}

	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx );
	virtual void Draw( wxDC* InDC, wxRect InRect, BYTE* InReadAddress, UProperty* InProperty, INT InArrayIdx, UPropertyInputProxy* InInputProxy );
};

/*-----------------------------------------------------------------------------
	UPropertyDrawRotation
-----------------------------------------------------------------------------*/

class UPropertyDrawRotation : public UPropertyDrawProxy
{
	DECLARE_CLASS_INTRINSIC(UPropertyDrawRotation,UPropertyDrawProxy,0,UnrealEd)

	UPropertyDrawRotation() {}

	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx );
	virtual void Draw( wxDC* InDC, wxRect InRect, BYTE* InReadAddress, UProperty* InProperty, INT InArrayIdx, UPropertyInputProxy* InInputProxy );
};

/*-----------------------------------------------------------------------------
	UPropertyDrawRotationHeader
-----------------------------------------------------------------------------*/

class UPropertyDrawRotationHeader : public UPropertyDrawProxy
{
	DECLARE_CLASS_INTRINSIC(UPropertyDrawRotationHeader,UPropertyDrawProxy,0,UnrealEd)

	UPropertyDrawRotationHeader() {}

	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx );
	virtual void Draw( wxDC* InDC, wxRect InRect, BYTE* InReadAddress, UProperty* InProperty, INT InArrayIdx, UPropertyInputProxy* InInputProxy );
};

/*-----------------------------------------------------------------------------
	UPropertyDrawBool
-----------------------------------------------------------------------------*/

class UPropertyDrawBool : public UPropertyDrawProxy
{
	DECLARE_CLASS_INTRINSIC(UPropertyDrawBool,UPropertyDrawProxy,0,UnrealEd)

	UPropertyDrawBool() {}

	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx );
	virtual void Draw( wxDC* InDC, wxRect InRect, BYTE* InReadAddress, UProperty* InProperty, INT InArrayIdx, UPropertyInputProxy* InInputProxy );
	virtual void DrawUnknown( wxDC* InDC, wxRect InRect );
};

/*-----------------------------------------------------------------------------
	UPropertyDrawArrayHeader
-----------------------------------------------------------------------------*/

class UPropertyDrawArrayHeader : public UPropertyDrawProxy
{
	DECLARE_CLASS_INTRINSIC(UPropertyDrawArrayHeader,UPropertyDrawProxy,0,UnrealEd)

	UPropertyDrawArrayHeader() {}

	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx );
	virtual void Draw( wxDC* InDC, wxRect InRect, BYTE* InReadAddress, UProperty* InProperty, INT InArrayIdx, UPropertyInputProxy* InInputProxy );
};

/*-----------------------------------------------------------------------------
	UPropertyInputProxy

	Handles user input for a property value
-----------------------------------------------------------------------------*/

class UPropertyInputProxy : public UObject
{
	DECLARE_CLASS_INTRINSIC(UPropertyInputProxy,UObject,0,UnrealEd)

	UPropertyInputProxy() {}
	TArray<wxBitmapButton*> Buttons;
	wxWindow* ResetControl = NULL;

	// Adds a button to the right side of the item window
	void AddButton( WxPropertyWindow_Base* InItem, ePropButton InButton, wxRect InRC );

	// Sends a text value to the property item.  Also handles all notifications of this value changing.
	void ImportText( WxPropertyWindow* InPropWindow, UProperty* InProperty, const TCHAR* InBuffer, BYTE* InData, UObject* InParent );

	// Determines if this input proxy supports the specified UProperty
	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx ) { return 0; }

	// Allows a customized response to a user double click on the item in the property window
	virtual void DoubleClick( WxPropertyWindow_Base* InItem, UObject* InObject, BYTE* InReadAddress, const TCHAR* InValue, UBOOL bForceValue ) {}

	// Allows special actions on left mouse clicks.  Return TRUE to stop normal processing.
	virtual UBOOL LeftClick( WxPropertyWindow_Base* InItem, INT InX, INT InY ) { return 0; }

	// Creates any controls that are needed to edit the property
	virtual void CreateControls( WxPropertyWindow_Base* InItem, UClass* InBaseClass, wxRect InRC, const TCHAR* InValue )
	{
		CreateButtons( InItem, InRC );
	}

	// Creates any buttons that the property needs
	virtual void CreateButtons( WxPropertyWindow_Base* InItem, wxRect InRC );

	// Deletes any controls which were created for editing
	virtual void DeleteControls()
	{
		DeleteButtons();
	}

	// Deletes any buttons that were created
	virtual void DeleteButtons();

	// Sends the current value in the input control to the selected objects
	virtual void SendToObjects( WxPropertyWindow_Base* InItem ) {}

	// Sends a text string to the selected objects
	virtual void SendTextToObjects( WxPropertyWindow_Base* InItem, FString InText );

	// Allows the created controls to react to the parent window being resized
	virtual void ParentResized( WxPropertyWindow_Base* InItem, wxRect InRC );

	// Handles button clicks from within the item
	virtual void ButtonClick( WxPropertyWindow_Base* InItem, ePropButton InButton );
	virtual void EditInlineNewObject(WxPropertyWindow_Base* Item, UClass* NewClass);
	virtual INT GetRequiredHeight() const { return 0; }
};

class UPropertyInputArrayItemBase : public UPropertyInputProxy
{
	DECLARE_CLASS_INTRINSIC(UPropertyInputArrayItemBase,UPropertyInputProxy,0,UnrealEd);
	virtual void ButtonClick(WxPropertyWindow_Base* Item, ePropButton Button);
};

/*-----------------------------------------------------------------------------
	UPropertyInputBool
-----------------------------------------------------------------------------*/

class UPropertyInputBool : public UPropertyInputArrayItemBase
{
	DECLARE_CLASS_INTRINSIC(UPropertyInputBool,UPropertyInputArrayItemBase,0,UnrealEd)

	UPropertyInputBool() {}

	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx );
	virtual void DoubleClick( WxPropertyWindow_Base* InItem, UObject* InObject, BYTE* InReadAddress, const TCHAR* InValue, UBOOL bForceValue );
	virtual UBOOL LeftClick( WxPropertyWindow_Base* InItem, INT InX, INT InY );
};

/*-----------------------------------------------------------------------------
	UPropertyInputColor
-----------------------------------------------------------------------------*/

class UPropertyInputColor : public UPropertyInputArrayItemBase
{
	DECLARE_CLASS_INTRINSIC(UPropertyInputColor,UPropertyInputArrayItemBase,0,UnrealEd)

	UPropertyInputColor() {}

	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx );
	virtual void ButtonClick( WxPropertyWindow_Base* InItem, ePropButton InButton );
};

/*-----------------------------------------------------------------------------
	UPropertyInputArray
-----------------------------------------------------------------------------*/

class UPropertyInputArray : public UPropertyInputProxy
{
	DECLARE_CLASS_INTRINSIC(UPropertyInputArray,UPropertyInputProxy,0,UnrealEd)

	UPropertyInputArray() {}

	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx );
	virtual void ButtonClick( WxPropertyWindow_Base* InItem, ePropButton InButton );
};

/*-----------------------------------------------------------------------------
	UPropertyInputArrayItem
-----------------------------------------------------------------------------*/

class UPropertyInputArrayItem : public UPropertyInputArrayItemBase
{
	DECLARE_CLASS_INTRINSIC(UPropertyInputArrayItem,UPropertyInputArrayItemBase,0,UnrealEd)

	UPropertyInputArrayItem() {}

	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx );
	virtual void ButtonClick( WxPropertyWindow_Base* InItem, ePropButton InButton );
};

/*-----------------------------------------------------------------------------
	UPropertyInputText
-----------------------------------------------------------------------------*/

class UPropertyInputText : public UPropertyInputArrayItemBase
{
	DECLARE_CLASS_INTRINSIC(UPropertyInputText,UPropertyInputArrayItemBase,0,UnrealEd)

	UPropertyInputText() {}
	WxTextCtrl* TextCtrl = NULL;
	wxPanel* EditPanel = NULL;
	UBOOL bMultiline = FALSE;

	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx );
	virtual void CreateControls( WxPropertyWindow_Base* InItem, UClass* InBaseClass, wxRect InRC, const TCHAR* InValue );
	virtual void DeleteControls();
	virtual void SendToObjects( WxPropertyWindow_Base* InItem );
	virtual void ParentResized( WxPropertyWindow_Base* InItem, wxRect InRC );
	virtual void ButtonClick( WxPropertyWindow_Base* InItem, ePropButton InButton );
};

/*-----------------------------------------------------------------------------
	UPropertyInputNumeric
-----------------------------------------------------------------------------*/

class UPropertyInputNumeric : public UPropertyInputText
{
	DECLARE_CLASS_INTRINSIC(UPropertyInputNumeric,UPropertyInputText,0,UnrealEd)

	UPropertyInputNumeric() {}

	FString Equation;
	class wxSpinButton* SpinButton = NULL;

	virtual void CreateControls( WxPropertyWindow_Base* InItem, UClass* InBaseClass, wxRect InRC, const TCHAR* InValue );
	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx );
	virtual void SendToObjects( WxPropertyWindow_Base* InItem );

	UBOOL Eval( FString Str, FLOAT* pResult );
	UBOOL SubEval( FString* pStr, FLOAT* pResult, INT Prec );
	FString GrabChar( FString* pStr );
	FLOAT Val( FString Value );
};

/*-----------------------------------------------------------------------------
	UPropertyInputRotation
-----------------------------------------------------------------------------*/

class UPropertyInputRotation : public UPropertyInputNumeric
{
	DECLARE_CLASS_INTRINSIC(UPropertyInputRotation,UPropertyInputNumeric,0,UnrealEd)

	UPropertyInputRotation() {}

	virtual void CreateControls( WxPropertyWindow_Base* InItem, UClass* InBaseClass, wxRect InRC, const TCHAR* InValue );
	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx );
	virtual void SendToObjects( WxPropertyWindow_Base* InItem );
};

class UPropertyInputInteger : public UPropertyInputNumeric
{
	DECLARE_CLASS_INTRINSIC(UPropertyInputInteger,UPropertyInputNumeric,0,UnrealEd);
	virtual UBOOL Supports(WxPropertyWindow_Base* Item, INT Index);
	virtual void SendToObjects(WxPropertyWindow_Base* Item);
};

class UPropertyInputCurves : public UPropertyInputProxy
{
	DECLARE_CLASS_INTRINSIC(UPropertyInputCurves,UPropertyInputProxy,0,UnrealEd);
	wxDialog* CurveWindow = NULL;

	virtual UBOOL Supports(WxPropertyWindow_Base* Item, INT Index);
	virtual void CreateButtons(WxPropertyWindow_Base* Item, wxRect Bounds);
	virtual void ButtonClick(WxPropertyWindow_Base* Item, ePropButton Button);
	virtual void BeginDestroy();
};

/*-----------------------------------------------------------------------------
	UPropertyInputCombo
-----------------------------------------------------------------------------*/

class UPropertyInputCombo : public UPropertyInputArrayItemBase
{
	DECLARE_CLASS_INTRINSIC(UPropertyInputCombo,UPropertyInputArrayItemBase,0,UnrealEd)

	UPropertyInputCombo() {}
	wxComboBox* ComboBox = NULL;

	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx );
	virtual void CreateControls( WxPropertyWindow_Base* InItem, UClass* InBaseClass, wxRect InRC, const TCHAR* InValue );
	virtual void DeleteControls();
	virtual void SendToObjects( WxPropertyWindow_Base* InItem );
	virtual void ParentResized( WxPropertyWindow_Base* InItem, wxRect InRC );
	virtual void ButtonClick( WxPropertyWindow_Base* InItem, ePropButton InButton );
};

/*-----------------------------------------------------------------------------
	UPropertyInputEditInline
-----------------------------------------------------------------------------*/

class UPropertyInputEditInline : public UPropertyInputArrayItemBase
{
	DECLARE_CLASS_INTRINSIC(UPropertyInputEditInline,UPropertyInputArrayItemBase,0,UnrealEd)

	UPropertyInputEditInline() {}

	virtual UBOOL Supports( WxPropertyWindow_Base* InItem, INT InArrayIdx );
	virtual void ButtonClick( WxPropertyWindow_Base* InItem, ePropButton InButton );
};

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
