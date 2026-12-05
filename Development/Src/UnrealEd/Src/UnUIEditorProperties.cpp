#include "RetailEditorFrame.h"
#include "ResourceIDs.h"
#include "Properties.h"
#include "RetailPropertyUtils.h"
#include "PropertyWindowManager.h"
#include "UIObject.h"
#include "UIState.h"
#include "UITexture.h"

namespace
{
constexpr INT PlayerCount = 4;
constexpr INT PlayerInputCellWidth = 30;
constexpr INT PlayerInputCheckboxHeight = 13;

struct FScopedPropertyEdit
{
	explicit FScopedPropertyEdit(WxPropertyWindow_Base& InItem, UObject* InObject = NULL)
		: Window(InItem.FindPropertyWindow()), Property(InItem.Property), Object(InObject)
	{
		++Window->RefreshLock;
		Window->NotifyPreChange(Property);
		if (Object)
		{
			Object->PreEditChange(Property);
			Object->Modify();
		}
	}

	~FScopedPropertyEdit()
	{
		if (Object)
		{
			FPropertyChangedEvent Event(Property);
			Object->PostEditChangeProperty(Event);
			Object->MarkPackageDirty();
		}
		Window->NotifyPostChange(Property);
		--Window->RefreshLock;
	}

	WxPropertyWindow* Window;
	UProperty* Property;
	UObject* Object;
};

UBOOL IsInputMask(const WxPropertyWindow_Base& Item)
{
	static const FName PlayerInputMaskName(TEXT("PlayerInputMask"));
	return Item.Property && Item.Property->GetClass() == UByteProperty::StaticClass()
		&& Item.Property->GetFName() == PlayerInputMaskName;
}

UBOOL IsTextureProperty(const UProperty* Property)
{
	const UObjectProperty* ObjectProperty = ConstCast<UObjectProperty>(Property);
	return ObjectProperty && ObjectProperty->PropertyClass
		&& ObjectProperty->PropertyClass->IsChildOf(UUITexture::StaticClass());
}

void DrawValue(wxDC& DC, const wxRect& Bounds, const TCHAR* Value)
{
	const wxString Text(Value);
	INT TextWidth, TextHeight;
	DC.GetTextExtent(Text, &TextWidth, &TextHeight);
	DC.DrawText(Text, Bounds.x, Bounds.y + (Bounds.height - TextHeight) / 2);
}

void DrawInputMask(wxDC& DC, const wxRect& Bounds, const BYTE* Mask)
{
	INT X = Bounds.x;
	const INT Y = Bounds.y + (Bounds.height - PlayerInputCheckboxHeight) / 2;
	for (INT Index = 0; Index <= PlayerCount; ++Index)
	{
		const UBOOL bAny = Index == PlayerCount;
		const UBOOL bChecked = Mask && (bAny ? *Mask == MAXBYTE : *Mask != MAXBYTE && (*Mask & (1 << Index)));
		const wxBitmap& Check = Mask
			? (bChecked ? GPropertyWindowManager->CheckBoxOnB : GPropertyWindowManager->CheckBoxOffB)
			: GPropertyWindowManager->CheckBoxUnknownB;
		DC.DrawBitmap(Check, X, Y, true);
		X += Check.GetWidth() + 1;
		const FString Text = bAny ? FString(TEXT("Any")) : FString::Printf(TEXT("%d"), Index + 1);
		DrawValue(DC, wxRect(X, Bounds.y, Bounds.width, Bounds.height), *Text);
		X += PlayerInputCellWidth;
	}
}

void ChangePlayerInput(UUIScreenObject& Object, FName EventName, BYTE Value)
{
	struct FPlayerInputParameters
	{
		BYTE Value;
		UBOOL bRecurse;
	} Parameters = { Value, Object.IsA(UUIObject::StaticClass()) };
	Object.ProcessEvent(Object.FindFunctionChecked(EventName), &Parameters);
}

USurface* TextureSurface(const BYTE* Address)
{
	UUITexture* Texture = Address ? *reinterpret_cast<UUITexture* const*>(Address) : NULL;
	return Texture ? Texture->ImageTexture : NULL;
}

void AssignTexture(WxPropertyWindow_Base& Item, USurface* Surface)
{
	UPropertyValue Value = {};
	Value.ObjectValue = Surface;
	const TArray<UObject*>& Objects = Item.FindObjectItemParent()->Objects;
	for (INT ObjectIndex = 0; ObjectIndex < Objects.Num(); ++ObjectIndex)
	{
		UObject* Object = Objects(ObjectIndex);
		ICustomPropertyItemHandler* Handler = InterfaceCast<ICustomPropertyItemHandler>(Object);
		if (Handler && !Handler->IsCustomPropertyValueIdentical(Item.Property, Value, Item.ArrayIndex))
		{
			FScopedPropertyEdit Change(Item, Object);
			Handler->EditorSetPropertyValue(Item.Property, Value, Item.ArrayIndex);
		}
	}
	Item.Refresh();
}

UBOOL WidgetSupportsState(WxPropertyWindow_Base& Item, UClass* StateClass)
{
	if (StateClass->HasAnyClassFlags(CLASS_Abstract))
		return FALSE;

	UUIState* State = StateClass->GetDefaultObject<UUIState>();
	static const FName IsWidgetClassSupported(TEXT("IsWidgetClassSupported"));
	const TArray<UObject*>& Objects = Item.FindObjectItemParent()->Objects;
	for (INT ObjectIndex = 0; ObjectIndex < Objects.Num(); ++ObjectIndex)
	{
		UObject* Object = Objects(ObjectIndex);
		UUIScreenObject* Widget = CastChecked<UUIScreenObject>(Object);
		struct FIsWidgetClassSupportedParameters
		{
			UClass* WidgetClass;
			UBOOL ReturnValue;
		} Parameters = { Widget->GetClass(), FALSE };
		State->ProcessEvent(State->FindFunctionChecked(IsWidgetClassSupported), &Parameters);
		if (!Parameters.ReturnValue)
			return FALSE;
	}
	return TRUE;
}

void ChangeStateObject(WxPropertyWindow_Base& Item, UClass* StateClass)
{
	const TArray<UObject*>& Objects = Item.FindObjectItemParent()->Objects;
	for (INT ObjectIndex = 0; ObjectIndex < Objects.Num(); ++ObjectIndex)
	{
		UObject* Object = Objects(ObjectIndex);
		if (BYTE* Address = Item.GetBase(reinterpret_cast<BYTE*>(Object)))
		{
			FScopedPropertyEdit Change(Item, Object);
			UPropertyValue Value = {};
			Value.ObjectValue = StateClass
				? ConstructObject<UUIState>(StateClass, Object, NAME_None, RF_Transactional | RF_Public)
				: NULL;
			Item.Property->SetPropertyValue(Address, Value);
		}
	}
	Item.Refresh();
}
}

class UPlayerInputMask_CustomDrawProxy : public UPropertyDrawProxy
{
	DECLARE_CLASS_INTRINSIC(UPlayerInputMask_CustomDrawProxy,UPropertyDrawProxy,0,UnrealEd)

	UBOOL Supports(WxPropertyWindow_Base* Item, INT) override { return IsInputMask(*Item); }
	void Draw(wxDC* DC, wxRect Bounds, BYTE* Data, UProperty*, INT, UPropertyInputProxy*) override
	{
		DrawInputMask(*DC, Bounds, Data);
	}
	void DrawUnknown(wxDC* DC, wxRect Bounds) override
	{
		DrawInputMask(*DC, Bounds, NULL);
	}
};

class UPlayerInputMask_CustomInputProxy : public UPropertyInputProxy
{
	DECLARE_CLASS_INTRINSIC(UPlayerInputMask_CustomInputProxy,UPropertyInputProxy,0,UnrealEd)

	UBOOL Supports(WxPropertyWindow_Base* Item, INT) override { return IsInputMask(*Item); }
	UBOOL LeftClick(WxPropertyWindow_Base* Item, INT X, INT) override
	{
		if (Item->FindPropertyWindow()->bReadOnly)
			return TRUE;

		const INT Offset = X - Item->FindPropertyWindow()->SplitterPos;
		if (Offset <= 0 || Offset >= (PlayerCount + 1) * PlayerInputCellWidth)
			return FALSE;

		const BYTE Mask = appAtoi(*Item->GetPropertyText());
		const BYTE Index = Offset / PlayerInputCellWidth;
		static const FName Enable(TEXT("EnablePlayerInput"));
		static const FName Disable(TEXT("DisablePlayerInput"));
		static const FName SetMask(TEXT("SetInputMask"));

		{
			FScopedPropertyEdit Change(*Item);
			const TArray<UObject*>& Objects = Item->FindObjectItemParent()->Objects;
			for (INT ObjectIndex = 0; ObjectIndex < Objects.Num(); ++ObjectIndex)
			{
				UObject* Object = Objects(ObjectIndex);
				if (UUIScreenObject* Widget = Cast<UUIScreenObject>(Object))
				{
					Widget->PreEditChange(Item->Property);
					Widget->Modify();
					if (Index == PlayerCount)
						ChangePlayerInput(*Widget, SetMask, Mask == MAXBYTE ? 1 : MAXBYTE);
					else
						ChangePlayerInput(*Widget, Mask == MAXBYTE || !(Mask & (1 << Index)) ? Enable : Disable, Index);
					FPropertyChangedEvent Event(Item->Property);
					Widget->PostEditChangeProperty(Event);
					Widget->MarkPackageDirty();
				}
			}
		}
		Item->Refresh();
		return TRUE;
	}
	void DoubleClick(WxPropertyWindow_Base* Item, UObject* Object, BYTE* Data, const TCHAR* Value, UBOOL bForceValue) override
	{
		if (Data && !Item->FindPropertyWindow()->bReadOnly)
		{
			FString Text = Value;
			if (!bForceValue)
			{
				Item->Property->ExportTextItem(Text, Data, NULL, NULL, 0);
				Text = appStricmp(*Text, TEXT("True")) && appStricmp(*Text, GTrue) ? TEXT("True") : TEXT("False");
			}
			ImportText(Item->FindPropertyWindow(), Item->Property, *Text, Data, Object);
		}
	}
};

class UUITexture_CustomDrawProxy : public UPropertyDrawProxy
{
	DECLARE_CLASS_INTRINSIC(UUITexture_CustomDrawProxy,UPropertyDrawProxy,0,UnrealEd)

	UBOOL Supports(WxPropertyWindow_Base* Item, INT) override { return IsTextureProperty(Item->Property); }
	void Draw(wxDC* DC, wxRect Bounds, BYTE* Data, UProperty*, INT, UPropertyInputProxy*) override
	{
		const USurface* Surface = TextureSurface(Data);
		const FString Text = Surface ? Surface->GetPathName() : LocalizeUnrealEd(TEXT("None"));
		DrawValue(*DC, Bounds, *Text);
	}
};

class UUITexture_CustomInputProxy : public UPropertyInputText
{
	DECLARE_CLASS_INTRINSIC(UUITexture_CustomInputProxy,UPropertyInputText,0,UnrealEd)

	UBOOL Supports(WxPropertyWindow_Base* Item, INT) override { return IsTextureProperty(Item->Property); }

	void CreateControls(WxPropertyWindow_Base* Item, UClass* Class, wxRect Bounds, const TCHAR*) override
	{
		TArray<USurface*> Surfaces;
		const TArray<UObject*>& Objects = Item->FindObjectItemParent()->Objects;
		for (INT ObjectIndex = 0; ObjectIndex < Objects.Num(); ++ObjectIndex)
		{
			UObject* Object = Objects(ObjectIndex);
			const BYTE* Address = Item->GetBase(reinterpret_cast<BYTE*>(Object));
			if (Address && *reinterpret_cast<UUITexture* const*>(Address))
				Surfaces.AddUniqueItem(TextureSurface(Address));
		}

		const FString Text = Surfaces.Num() > 1 ? LocalizeUnrealEd(TEXT("MultiplePropertyValues"))
			: Surfaces.Num() == 1 && Surfaces(0) ? Surfaces(0)->GetPathName()
			: LocalizeUnrealEd(TEXT("None"));
		Super::CreateControls(Item, Class, Bounds, *Text);
	}

	void CreateButtons(WxPropertyWindow_Base* Item, wxRect Bounds) override
	{
		if (!Item->FindPropertyWindow()->bReadOnly)
		{
			AddButton(Item, PB_Clear, Bounds);
			AddButton(Item, PB_Browse, Bounds);
			AddButton(Item, PB_Use, Bounds);
		}
	}

	void SendToObjects(WxPropertyWindow_Base* Item) override
	{
		if (!TextCtrl || !TextCtrl->IsModified())
			return;
		const FString Text(TextCtrl->GetValue().c_str());
		if (!appStricmp(*Text, *LocalizeUnrealEd(TEXT("None"))) || !appStricmp(*Text, TEXT("None")))
			AssignTexture(*Item, NULL);
		else if (USurface* Surface = FindObject<USurface>(ANY_PACKAGE, *Text))
			AssignTexture(*Item, Surface);
		TextCtrl->DiscardEdits();
	}

	void ButtonClick(WxPropertyWindow_Base* Item, ePropButton Button) override
	{
		if (Button != PB_Clear && Button != PB_Use)
		{
			Super::ButtonClick(Item, Button);
			return;
		}

		USurface* Surface = Button == PB_Use
			? Cast<USurface>(GEditor->GetSelectedObjects()->GetTop(USurface::StaticClass())) : NULL;
		if (Button == PB_Use && !Surface)
			return;

		AssignTexture(*Item, Surface);
		if (TextCtrl)
		{
			const FString Text = Surface ? Surface->GetPathName() : LocalizeUnrealEd(TEXT("None"));
			TextCtrl->ChangeValue(*Text);
			TextCtrl->DiscardEdits();
		}
	}
};

class UUIState_CustomInputProxy : public UPropertyInputProxy
{
	DECLARE_CLASS_INTRINSIC(UUIState_CustomInputProxy,UPropertyInputProxy,0,UnrealEd)

	UBOOL Supports(WxPropertyWindow_Base* Item, INT) override
	{
		const UObjectProperty* Property = Cast<UObjectProperty>(Item->Property);
		return Property && !(Property->PropertyFlags & CPF_EditConst) && Item->bEditInline
			&& Property->PropertyClass->IsChildOf(UUIState::StaticClass());
	}

	void ButtonClick(WxPropertyWindow_Base* Item, ePropButton Button) override
	{
		if (Button == PB_Clear)
		{
			Item->Collapse();
			ChangeStateObject(*Item, NULL);
			return;
		}
		if (Button != PB_NewObject && Button != PB_Use)
		{
			Super::ButtonClick(Item, Button);
			return;
		}

		const UObjectProperty* Property = CastChecked<UObjectProperty>(Item->Property);
		if (Button == PB_NewObject)
		{
			wxMenu Menu;
			Item->ClassMap.Empty();
			INT ID = ID_PROP_CLASSBASE_START;
			for (TObjectIterator<UClass> It; It; ++It)
			{
				if (It->IsChildOf(Property->PropertyClass) && WidgetSupportsState(*Item, *It))
				{
					Menu.Append(ID, *It->GetName());
					Item->ClassMap.Set(ID++, *It);
				}
			}
			if (Item->ClassMap.Num())
				Item->PopupMenu(&Menu);
		}
		else if (UObject* Selected = GEditor->GetSelectedObjects()->GetTop(Property->PropertyClass))
		{
			if (WidgetSupportsState(*Item, Selected->GetClass()))
			{
				const FString Reference = FString::Printf(TEXT("%s'%s'"), *Selected->GetClass()->GetName(),
					*Selected->GetPathName());
				SendTextToObjects(Item, Reference);
			}
		}
	}

	void EditInlineNewObject(WxPropertyWindow_Base* Item, UClass* NewClass) override
	{
		const FString Current = Item->GetPropertyText();
		if (Current.Len() && appStricmp(*Current, TEXT("None")) != 0
			&& !appMsgf(AMT_YesNo, *LocalizeUnrealEd(TEXT("EditInlineNewAreYouSure"))))
			return;

		const UBOOL bExpanded = Item->bExpanded;
		Item->Collapse();
		ChangeStateObject(*Item, NewClass);
		if (bExpanded)
			Item->Expand();
	}

};

class UUIStateClass_CustomInputProxy : public UPropertyInputCombo
{
	DECLARE_CLASS_INTRINSIC(UUIStateClass_CustomInputProxy,UPropertyInputCombo,0,UnrealEd)

	UBOOL Supports(WxPropertyWindow_Base* Item, INT Index) override
	{
		const UClassProperty* Property = Cast<UClassProperty>(Item->Property);
		return Property && Super::Supports(Item, Index) && Property->MetaClass->IsChildOf(UUIState::StaticClass());
	}

	void CreateControls(WxPropertyWindow_Base* Item, UClass* Class, wxRect Bounds, const TCHAR* Value) override
	{
		Super::CreateControls(Item, Class, Bounds, Value);
		const UClassProperty* Property = CastChecked<UClassProperty>(Item->Property);
		ComboBox->Clear();
		if (!(Property->PropertyFlags & CPF_NoClear))
			ComboBox->Append(TEXT("None"));

		BYTE* Address = Item->GetReadAddress(Item, Item->bSingleSelectOnly);
		UPropertyValue Current = {};
		Property->GetPropertyValue(Address, Current);
		for (TObjectIterator<UClass> It; It; ++It)
		{
			if (It->IsChildOf(Property->MetaClass)
				&& !It->HasAnyClassFlags(CLASS_Hidden | CLASS_HideDropDown) && WidgetSupportsState(*Item, *It))
			{
				ComboBox->Append(*It->GetName(), *It);
			}
		}
		if (Address)
		{
			for (INT Index = 0; Index < (INT)ComboBox->GetCount(); ++Index)
			{
				if (ComboBox->GetClientData(Index) == Current.ClassValue)
				{
					ComboBox->Select(Index);
					break;
				}
			}
		}
	}

	void SendToObjects(WxPropertyWindow_Base* Item) override
	{
		if (!ComboBox)
			return;
		const INT Selection = ComboBox->GetSelection();
		if (Selection == wxNOT_FOUND)
			return;

		UClass* Selected = static_cast<UClass*>(ComboBox->GetClientData(Selection));
		const TArray<UObject*>& Objects = Item->FindObjectItemParent()->Objects;
		for (INT ObjectIndex = 0; ObjectIndex < Objects.Num(); ++ObjectIndex)
		{
			UObject* Object = Objects(ObjectIndex);
			if (BYTE* Address = Item->GetBase(reinterpret_cast<BYTE*>(Object)))
			{
				UPropertyValue Value = {};
				if (Item->Property->GetPropertyValue(Address, Value) && Value.ClassValue != Selected)
				{
					FScopedPropertyEdit Change(*Item, Object);
					Value.ClassValue = Selected;
					Item->Property->SetPropertyValue(Address, Value);
				}
			}
		}
	}
};

class UCustomInputProxy_Base : public UPropertyInputProxy
{
	DECLARE_CLASS_INTRINSIC(UCustomInputProxy_Base,UPropertyInputProxy,0,UnrealEd)

	wxPanel* CustomPanel = NULL;

	void CreateControls(WxPropertyWindow_Base* Item, UClass* Class, wxRect Bounds, const TCHAR* Value) override
	{
		Super::CreateControls(Item, Class, Bounds, Value);
		CustomPanel = new wxPanel(Item, wxID_ANY);
		CustomPanel->Connect(wxEVT_CHAR, wxKeyEventHandler(WxPropertyWindow_Base::OnChar), NULL, Item);
		CreateCustomControls(*CustomPanel, *Item);
	}
	void DeleteControls() override
	{
		Super::DeleteControls();
		if (CustomPanel)
		{
			CustomPanel->Destroy();
			CustomPanel = NULL;
		}
	}
	INT GetRequiredHeight() const override
	{
		return CustomPanel && CustomPanel->GetSizer()
			? PROP_CategoryHeight + CustomPanel->GetSizer()->GetMinSize().GetHeight() : 0;
	}
	void ParentResized(WxPropertyWindow_Base* Item, wxRect Bounds) override
	{
		Super::ParentResized(Item, Bounds);
		if (CustomPanel && CustomPanel->GetSizer())
		{
			CustomPanel->SetSize(Item->IndentX, Bounds.y + PROP_CategoryHeight,
				Bounds.x + Bounds.width - Item->IndentX, Bounds.height - PROP_CategoryHeight);
			CustomPanel->Layout();
		}
	}
	virtual void CreateCustomControls(wxPanel&, WxPropertyWindow_Base&) {}
};

IMPLEMENT_CLASS(UUITexture_CustomDrawProxy);
IMPLEMENT_CLASS(UUITexture_CustomInputProxy);
IMPLEMENT_CLASS(UPlayerInputMask_CustomDrawProxy);
IMPLEMENT_CLASS(UPlayerInputMask_CustomInputProxy);
IMPLEMENT_CLASS(UUIState_CustomInputProxy);
IMPLEMENT_CLASS(UUIStateClass_CustomInputProxy);
IMPLEMENT_CLASS(UCustomInputProxy_Base);

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(UUITexture_CustomDrawProxy) == 0x3c);
static_assert(sizeof(UUITexture_CustomInputProxy) == 0x58);
static_assert(sizeof(UPlayerInputMask_CustomDrawProxy) == 0x3c);
static_assert(sizeof(UPlayerInputMask_CustomInputProxy) == 0x4c);
static_assert(sizeof(UUIState_CustomInputProxy) == 0x4c);
static_assert(sizeof(UUIStateClass_CustomInputProxy) == 0x50);
static_assert(sizeof(UCustomInputProxy_Base) == 0x50);
#endif

namespace UE3::RetailUnrealEd
{
UClass* StaticClassUITexture_CustomDrawProxy() { return UUITexture_CustomDrawProxy::StaticClass(); }
UClass* StaticClassUITexture_CustomInputProxy() { return UUITexture_CustomInputProxy::StaticClass(); }
UClass* StaticClassPlayerInputMask_CustomDrawProxy() { return UPlayerInputMask_CustomDrawProxy::StaticClass(); }
UClass* StaticClassPlayerInputMask_CustomInputProxy() { return UPlayerInputMask_CustomInputProxy::StaticClass(); }
UClass* StaticClassUIState_CustomInputProxy() { return UUIState_CustomInputProxy::StaticClass(); }
UClass* StaticClassUIStateClass_CustomInputProxy() { return UUIStateClass_CustomInputProxy::StaticClass(); }
UClass* StaticClassCustomInputProxy_Base() { return UCustomInputProxy_Base::StaticClass(); }
}
