#include "EnginePrivate.h"
#include "UIEditBox.h"

#if UE3_RETAIL_TD
#include "UIButton.h"
#include "UIScene.h"
#include "UITexture.h"
#include "UIEvent.h"
#include "UIState.h"
#include "UnClient.h"
#include "UnCoreNative.h"

IMPLEMENT_CLASS(UUIEditBox)

static_assert(sizeof(FRenderParameters) == 0x58);
static_assert(sizeof(UUIEditBox) == 0x440);
static_assert(offsetof(UUIEditBox, DataSource) == 0x3e0);
static_assert(offsetof(UUIEditBox, StringRenderComponent) == 0x410);
static_assert(offsetof(UUIEditBox, BackgroundImageComponent) == 0x414);
static_assert(offsetof(UUIEditBox, MaxCharacters) == 0x428);
static_assert(offsetof(UUIEditBox, __OnSubmitText__Delegate) == 0x430);

void UUIEditBox::Initialize(UUIScene* InOwnerScene, UUIObject* InOwner)
{
	if (StringRenderComponent)
	{
		TScriptInterface<IUIDataStoreSubscriber> Subscriber;
		Subscriber.SetObject(this);
		Subscriber.SetInterface(this);
		StringRenderComponent->InitializeComponent(Subscriber);
	}
	Super::Initialize(InOwnerScene, InOwner);
}

void UUIEditBox::Render_Widget(FCanvas* Canvas)
{
	if (BackgroundImageComponent)
	{
		FRenderParameters Parameters{};
		Parameters.DrawX = RenderBounds[UIFACE_Left];
		Parameters.DrawY = RenderBounds[UIFACE_Top];
		Parameters.DrawXL = RenderBounds[UIFACE_Right] - Parameters.DrawX;
		Parameters.DrawYL = RenderBounds[UIFACE_Bottom] - Parameters.DrawY;
		Parameters.Scaling = FVector2D(1.f, 1.f);
		Parameters.TextAlignment[UIORIENT_Horizontal] = UIALIGN_Default;
		Parameters.TextAlignment[UIORIENT_Vertical] = UIALIGN_Default;
		Parameters.ImageExtent = FVector2D(0.f, 0.f);
		Parameters.DrawCoords = FTextureCoordinates(0.f, 0.f, 0.f, 0.f);
		Parameters.SpacingAdjust = FVector2D(0.f, 0.f);
		Parameters.ViewportHeight = GetViewportHeight();
		BackgroundImageComponent->RenderComponent(Canvas, Parameters);
	}
	if (StringRenderComponent)
	{
		StringRenderComponent->RenderString(Canvas);
	}
}

void UUIEditBox::ResolveFacePosition(EUIWidgetFace Face)
{
	Super::ResolveFacePosition(Face);
	if (StringRenderComponent)
	{
		StringRenderComponent->ApplyFormatting(Face);
	}
}

namespace
{
void NotifyEditPress(UUIEditBox& EditBox, FName Name, FScriptDelegate& Delegate, INT PlayerIndex)
{
	if (Delegate.IsCallable(&EditBox))
	{
		struct { UUIScreenObject* EventObject; INT PlayerIndex; } Parms = { &EditBox, PlayerIndex };
		EditBox.ProcessDelegate(Name, &Delegate, &Parms);
	}
}

}

INT UUIEditBox::FindWordBoundary(INT Position, UBOOL bForward) const
{
	const FString& Text = StringRenderComponent->UserText;
	Position = Clamp(Position, 0, Text.Len());
	if (bForward && Position < Text.Len())
	{
		const UBOOL bAlnum = appIsAlnum(Text[Position]);
		while (Position < Text.Len() && appIsAlnum(Text[Position]) == bAlnum)
		{
			++Position;
		}
	}
	else if (!bForward && Position > 0)
	{
		const UBOOL bAlnum = appIsAlnum(Text[Position - 1]);
		while (Position > 0 && appIsAlnum(Text[Position - 1]) == bAlnum)
		{
			--Position;
		}
	}
	return Position;
}

INT UUIEditBox::CalculateCaretPositionFromCursorLocation(INT PlayerIndex)
{
	UUIComp_DrawStringEditbox* const Component = StringRenderComponent;
	if (!Component)
	{
		return INDEX_NONE;
	}
	FVector2D Cursor(0.f, 0.f);
	if (!IsEnabled(PlayerIndex, FALSE) || !GetCursorPosition(Cursor, GetScene()))
	{
		return INDEX_NONE;
	}
	return Component->GetCaretPositionFromLocalX(PixelToWidget(Cursor).X);
}

UBOOL UUIEditBox::ProcessInputKey(const FSubscribedInputEventParameters& Event)
{
	switch (Event.EventType)
	{
	case IE_Pressed:
	case IE_Released:
	case IE_Repeat:
	case IE_DoubleClick:
		if (ProcessEditKey(Event))
		{
			return TRUE;
		}
		break;
	default:
		break;
	}
	return Super::ProcessInputKey(Event);
}

UBOOL UUIEditBox::ProcessInputAxis(const FSubscribedInputEventParameters& Event)
{
	static const FName SelectWithMouse(TEXT("MouseSelect"));
	if (Event.InputAliasName != SelectWithMouse)
	{
		return Super::ProcessInputAxis(Event);
	}

	const INT Position = CalculateCaretPositionFromCursorLocation(Event.PlayerIndex);
	if (Position != INDEX_NONE)
	{
		StringRenderComponent->SetCaretPosition(Position, TRUE);
	}
	return TRUE;
}

UBOOL UUIEditBox::ProcessEditKey(const FSubscribedInputEventParameters& Event)
{
	UUIComp_DrawStringEditbox* const Component = StringRenderComponent;
	if (!Component)
	{
		return FALSE;
	}
	static const FName Clicked(TEXT("Clicked"));
	static const FName Submit(TEXT("SubmitText"));
	static const FName Char(TEXT("Char"));
	static const FName Backspace(TEXT("Backspace"));
	static const FName Delete(TEXT("DeleteCharacter"));
	static const FName Left(TEXT("MoveCursorLeft"));
	static const FName Right(TEXT("MoveCursorRight"));
	static const FName Home(TEXT("MoveCursorToLineStart"));
	static const FName End(TEXT("MoveCursorToLineEnd"));
	const FName Alias = Event.InputAliasName;
	const INT PlayerIndex = Event.PlayerIndex;
	ULocalPlayer* const Player = GetPlayerOwner(PlayerIndex);
	FViewport* const Viewport = Player && Player->ViewportClient ? Player->ViewportClient->Viewport : NULL;
	const UBOOL bSelect = Viewport && ::IsShiftDown(Viewport);
	const INT Length = Component->GetUserTextLength();

	if (Alias == Clicked || (bReadOnly && Alias == Submit))
	{
		UClass* const Pressed = UUIState_Pressed::StaticClass();
		switch (Event.EventType)
		{
		case IE_Pressed:
		case IE_DoubleClick:
			NotifyEditPress(*this, ENGINE_OnPressed, __OnPressed__Delegate, PlayerIndex);
			if (Event.EventType == IE_DoubleClick)
			{
				if (bPasswordMode)
				{
					Component->SetSelectionRange(0, Length);
				}
				else
				{
					const FString& Text = Component->UserText;
					const INT Caret = Component->StringCaret.CaretPosition;
					INT Start = FindWordBoundary(Caret, FALSE);
					INT Stop = FindWordBoundary(Caret, TRUE);
					while (Start < Stop && appIsWhitespace(Text[Start]))
					{
						++Start;
					}
					if (Caret < Length && appIsWhitespace(Text[Caret]))
					{
						while (Stop > Start + 1 && appIsWhitespace(Text[Stop - 1]))
						{
							--Stop;
						}
					}
					Component->SetSelectionRange(Start, Stop);
					Component->SetCaretPosition(Stop, TRUE);
				}
				NotifyEditPress(*this, ENGINE_OnDoubleClick, __OnDoubleClick__Delegate, PlayerIndex);
			}
			else
			{
				const INT Caret = CalculateCaretPositionFromCursorLocation(PlayerIndex);
				if (HasActiveStateOfClass(UUIState_Focused::StaticClass(), PlayerIndex, NULL))
				{
					Component->SetCaretPosition(Caret, bSelect);
				}
				else
				{
					Component->SetCaretPosition(Caret, FALSE);
					Component->SetSelectionRange(0, Length);
				}
			}
			ActivateStateByClass(Pressed, PlayerIndex);
			if (Event.EventType == IE_DoubleClick)
			{
				ActivateEventByClass(PlayerIndex, UUIEvent_OnDoubleClick::StaticClass(), this, FALSE, NULL, NULL);
			}
			return TRUE;

		case IE_Repeat:
			NotifyEditPress(*this, ENGINE_OnPressRepeat, __OnPressRepeat__Delegate, PlayerIndex);
			return TRUE;

		case IE_Released:
		{
			NotifyEditPress(*this, ENGINE_OnPressRelease, __OnPressRelease__Delegate, PlayerIndex);
			if (HasActiveStateOfClass(Pressed, PlayerIndex, NULL))
			{
				static const FName LeftMouse(TEXT("LeftMouseButton"));
				static const FName RightMouse(TEXT("RightMouseButton"));
				static const FName MiddleMouse(TEXT("MiddleMouseButton"));
				const UBOOL bMouse = Event.InputKeyName == LeftMouse || Event.InputKeyName == RightMouse
					|| Event.InputKeyName == MiddleMouse;
				FVector2D Cursor(0.f, 0.f);
				if (!bMouse || !GetCursorPosition(Cursor, GetScene()) || ContainsPoint(Cursor))
				{
					struct { UUIScreenObject* EventObject; INT PlayerIndex; UBOOL ReturnValue; } Parms =
						{ this, PlayerIndex, FALSE };
					if (__OnClicked__Delegate.IsCallable(this))
					{
						ProcessDelegate(ENGINE_OnClicked, &__OnClicked__Delegate, &Parms);
					}
					if (!Parms.ReturnValue)
					{
						ActivateEventByClass(PlayerIndex, UUIEvent_OnClick::StaticClass(), this, FALSE, NULL, NULL);
					}
				}
				DeactivateStateByClass(Pressed, PlayerIndex);
			}
			return TRUE;
		}
		default:
			return FALSE;
		}
	}

	if (Event.EventType == IE_Released || Event.EventType == IE_DoubleClick)
	{
		return FALSE;
	}
	const INT OldCaret = Component->StringCaret.CaretPosition;
	if (Alias == Submit)
	{
		SubmitText(PlayerIndex);
		return TRUE;
	}
	if (Alias == Left || Alias == Right || Alias == Home || Alias == End)
	{
		INT NewCaret = OldCaret;
		if (Alias == Home || Alias == End)
		{
			NewCaret = Alias == Home ? 0 : Length;
		}
		else if ((Alias == Left && OldCaret > 0) || (Alias == Right && OldCaret < Length))
		{
			NewCaret = !bPasswordMode && Viewport && ::IsCtrlDown(Viewport)
				? FindWordBoundary(OldCaret, Alias == Right) : OldCaret + (Alias == Right ? 1 : -1);
		}
		if (NewCaret != OldCaret || Alias == Home || Alias == End)
		{
			Component->SetCaretPosition(NewCaret, bSelect);
		}
		return TRUE;
	}
	if (bReadOnly)
	{
		return FALSE;
	}
	if (Alias == Backspace || Alias == Delete)
	{
		INT Start = INDEX_NONE;
		INT Stop = INDEX_NONE;
		if (!Component->GetSelectionRange(Start, Stop))
		{
			Start = Alias == Backspace ? Max(0, OldCaret - 1) : OldCaret;
			Stop = Alias == Backspace ? OldCaret : Min(Length, OldCaret + 1);
		}
		if (Start != Stop)
		{
			const FString& Text = Component->UserText;
			SetValue(Text.Left(Start) + Text.Mid(Stop), PlayerIndex, FALSE);
			Component->SetCaretPosition(Start, FALSE);
		}
		return TRUE;
	}
	return Alias == Char;
}

void UUIEditBox::NotifyValueChanged(INT PlayerIndex, INT NotifyFlags)
{
	if (PlayerIndex == INDEX_NONE)
	{
		PlayerIndex = GetBestPlayerIndex();
	}
	Super::NotifyValueChanged(PlayerIndex, NotifyFlags);
	const FString Value = GetValue(TRUE);
	TArray<UUIEvent*> Events;
	ActivateEventByClass(PlayerIndex, UUIEvent_TextValueChanged::StaticClass(), this, FALSE, NULL, &Events);
	for (INT Index = 0; Index < Events.Num(); ++Index)
	{
		TArray<FString*> LinkedValues;
		Events(Index)->GetStringVars(LinkedValues, TEXT("Value"));
		for (INT LinkIndex = 0; LinkIndex < LinkedValues.Num(); ++LinkIndex)
		{
			*LinkedValues(LinkIndex) = Value;
		}
	}
}

void UUIEditBox::SubmitText(INT PlayerIndex)
{
	if (PlayerIndex == INDEX_NONE)
	{
		PlayerIndex = GetBestPlayerIndex();
	}
	UBOOL bClearValue = FALSE;
	if (__OnSubmitText__Delegate.IsCallable(this))
	{
		static const FName OnSubmitText(TEXT("OnSubmitText"));
		struct { UUIEditBox* Sender; INT PlayerIndex; UBOOL ReturnValue; } Parms =
			{ this, PlayerIndex, FALSE };
		ProcessDelegate(OnSubmitText, &__OnSubmitText__Delegate, &Parms);
		bClearValue = Parms.ReturnValue;
	}

	TArray<UUIEvent*> Events;
	ActivateEventByClass(PlayerIndex, UUIEvent_SubmitTextData::StaticClass(), this, FALSE, NULL, &Events);
	for (INT Index = 0; Index < Events.Num(); ++Index)
	{
		UUIEvent_SubmitTextData* const Event = CastChecked<UUIEvent_SubmitTextData>(Events(Index));
		Event->Value = GetValue(TRUE);
		Event->PopulateLinkedVariableValues();
		bClearValue |= Event->bClearValue;
	}
	if (bClearValue)
	{
		SetValue(TEXT(""), PlayerIndex, FALSE);
	}
}

UBOOL UUIEditBox::IsCharacterAllowed(TCHAR Character) const
{
	const UBOOL bNumericPunctuation = Character == TEXT('.') ||
		Character == TEXT('-') || Character == TEXT('+');
	switch (CharacterSet)
	{
	case CHARSET_All:
		return Character >= TEXT(' ') && Character != 0x7f;
	case CHARSET_NoSpecial:
		return iswpunct(Character) == 0;
	case CHARSET_AlphaOnly:
		return appIsAlpha(Character);
	case CHARSET_NumericOnly:
		return appIsDigit(Character) || bNumericPunctuation;
	case CHARSET_AlphaNumeric:
		return appIsAlnum(Character) || bNumericPunctuation;
	default:
		return FALSE;
	}
}

UBOOL UUIEditBox::ProcessInputChar(INT PlayerIndex, TCHAR Character)
{
	UUIComp_DrawStringEditbox* const Component = StringRenderComponent;
	if (!Component)
	{
		return FALSE;
	}

	const FString& Text = Component->UserText;
	const INT AvailableCharacters = MaxCharacters > 0 ? MaxCharacters - Text.Len() : MAXINT;
	INT SelectionStart = INDEX_NONE;
	INT SelectionEnd = INDEX_NONE;
	if (IsCharacterAllowed(Character))
	{
		if (!bReadOnly)
		{
			if (Component->GetSelectionRange(SelectionStart, SelectionEnd))
			{
				SetValue(Text.Left(SelectionStart) + FString::Chr(Character) + Text.Mid(SelectionEnd),
					PlayerIndex, FALSE);
				Component->SetCaretPosition(Component->StringCaret.CaretPosition + 1, FALSE);
			}
			else if (AvailableCharacters > 0)
			{
				const INT CaretPosition = Component->StringCaret.CaretPosition;
				SetValue(Text.Left(CaretPosition) + FString::Chr(Character) + Text.Mid(CaretPosition),
					PlayerIndex, FALSE);
				Component->SetCaretPosition(CaretPosition + 1, FALSE);
			}
		}
		return TRUE;
	}

	enum EEditControlCharacter
	{
		EditControl_SelectAll = 1,
		EditControl_Copy = 3,
		EditControl_Paste = 22,
		EditControl_Cut = 24
	};
	switch (Character)
	{
	case EditControl_SelectAll:
		Component->SetCaretPosition(Text.Len(), FALSE);
		Component->SetSelectionRange(0, Text.Len());
		return TRUE;

	case EditControl_Copy:
	case EditControl_Cut:
		if (!bPasswordMode && Component->GetSelectionRange(SelectionStart, SelectionEnd))
		{
			appClipboardCopy(*Text.Mid(SelectionStart, SelectionEnd - SelectionStart));
			if (Character == EditControl_Cut && !bReadOnly)
			{
				SetValue(Text.Left(SelectionStart) + Text.Mid(SelectionEnd), PlayerIndex, FALSE);
				Component->SetCaretPosition(SelectionStart, FALSE);
			}
		}
		return TRUE;

	case EditControl_Paste:
		if (!bReadOnly)
		{
			const FString PasteText = appClipboardPaste();
			if (Component->GetSelectionRange(SelectionStart, SelectionEnd))
			{
				if (PasteText.Len() - (SelectionEnd - SelectionStart) < AvailableCharacters)
				{
					SetValue(Text.Left(SelectionStart) + PasteText + Text.Mid(SelectionEnd),
						PlayerIndex, FALSE);
					Component->SetCaretPosition(SelectionStart + PasteText.Len(), FALSE);
				}
			}
			else if (PasteText.Len() <= AvailableCharacters)
			{
				const INT CaretPosition = Component->StringCaret.CaretPosition;
				SetValue(Text.Left(CaretPosition) + PasteText + Text.Mid(CaretPosition),
					PlayerIndex, FALSE);
				Component->SetCaretPosition(CaretPosition + PasteText.Len(), FALSE);
			}
		}
		return TRUE;

	default:
		return FALSE;
	}
}

void UUIEditBox::SetValue(const FString& NewText, INT PlayerIndex, UBOOL bSkipNotification)
{
	if (StringRenderComponent && StringRenderComponent->SetUserText(NewText) && !bSkipNotification)
	{
		NotifyValueChanged(PlayerIndex, FALSE);
	}
}

FString UUIEditBox::GetValue(UBOOL bReturnUserText) const
{
	if (bReturnUserText && StringRenderComponent)
	{
		return StringRenderComponent->GetValue(TRUE);
	}
	return GetBoundText();
}

FString UUIEditBox::GetBoundText() const
{
	FUIProviderFieldValue Value;
	return DataSource.ResolvedDataStore && DataSource.GetBindingValue(Value) ? Value.StringValue : FString();
}

void UUIEditBox::InitializeWidgetComponents()
{
	if (StringRenderComponent)
	{
		StyleSubscribers.AddUniqueItem(TScriptInterface<IUIStyleResolver>(StringRenderComponent));
	}
	if (BackgroundImageComponent)
	{
		StyleSubscribers.AddUniqueItem(TScriptInterface<IUIStyleResolver>(BackgroundImageComponent));
	}
}

void UUIEditBox::SetDataStoreBinding(const FString& MarkupText, INT BindingIndex)
{
	if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
	{
		SetDefaultDataStoreBinding(MarkupText, BindingIndex);
	}
	else if (DataSource.MarkupString != MarkupText)
	{
		Modify(FALSE);
		DataSource.MarkupString = MarkupText;
		RefreshSubscriberValue(BindingIndex);
	}
}

FString UUIEditBox::GetDataStoreBinding(INT BindingIndex) const
{
	return BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX
		? GetDefaultDataStoreBinding(BindingIndex) : FString(DataSource.MarkupString);
}

UBOOL UUIEditBox::RefreshSubscriberValue(INT BindingIndex)
{
	if (__OnRefreshSubscriberValue__Delegate.IsCallable(this))
	{
		struct
		{
			UUIObject* Sender;
			INT BindingIndex;
			UBOOL ReturnValue;
		} Parms = { this, BindingIndex, FALSE };
		ProcessDelegate(ENGINE_OnRefreshSubscriberValue, &__OnRefreshSubscriberValue__Delegate, &Parms);
		if (Parms.ReturnValue)
		{
			return TRUE;
		}
	}
	if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
	{
		return RefreshDefaultDataStoreBinding(BindingIndex);
	}
	if (!StringRenderComponent || !IsInitialized())
	{
		return FALSE;
	}
	if (!DataSource.MarkupString.Len() && !DataSource.ResolvedDataStore)
	{
		SetValue(InitialValue, GetBestPlayerIndex(), FALSE);
	}
	else
	{
		const TScriptInterface<IUIDataStoreSubscriber> Subscriber(this);
		FUIProviderFieldValue Value;
		if (DataSource.ResolveMarkup(Subscriber) && DataSource.GetBindingValue(Value))
		{
			StringRenderComponent->SetValue(Value.StringValue);
		}
		else
		{
			StringRenderComponent->SetValue(DataSource.MarkupString);
		}
	}
	return TRUE;
}

void UUIEditBox::NotifyDataStoreValueUpdated(UUIDataStore* SourceDataStore, UBOOL, FName PropertyTag,
	UUIDataProvider*, INT)
{
	if (DataSource.ResolvedDataStore == SourceDataStore &&
		(PropertyTag == NAME_None || DataSource.DataStoreField == PropertyTag))
	{
		RefreshSubscriberValue(DataSource.BindingIndex);
	}
}

void UUIEditBox::GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores)
{
	GetDefaultBoundDataStores(OutBoundDataStores);
	if (DataSource.ResolvedDataStore)
	{
		OutBoundDataStores.AddUniqueItem(DataSource.ResolvedDataStore);
	}
	if (StringRenderComponent)
	{
		StringRenderComponent->GetResolvedDataStores(OutBoundDataStores);
	}
}

void UUIEditBox::ClearBoundDataStores()
{
	TArray<FUIDataStoreBinding*> Bindings;
	GetDataStoreBindings(Bindings);
	for (INT Index = 0; Index < Bindings.Num(); ++Index)
	{
		Bindings(Index)->ClearDataBinding();
	}

	TArray<UUIDataStore*> BoundDataStores;
	GetBoundDataStores(BoundDataStores);
	const TScriptInterface<IUIDataStoreSubscriber> Subscriber(this);
	for (INT Index = 0; Index < BoundDataStores.Num(); ++Index)
	{
		BoundDataStores(Index)->eventSubscriberDetached(Subscriber);
	}
}

UBOOL UUIEditBox::SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT BindingIndex)
{
	FUIProviderFieldValue Value;
	Value.PropertyTag = DataSource.DataStoreField;
	Value.PropertyType = DATATYPE_Property;
	Value.StringValue = GetValue(TRUE);
	GetBoundDataStores(OutBoundDataStores);
	return DataSource.SetBindingValue(Value);
}

void UUIEditBox::execCalculateCaretPositionFromCursorLocation(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(PlayerIndex);
	P_FINISH;
	*static_cast<INT*>(Result) = CalculateCaretPositionFromCursorLocation(PlayerIndex);
}

void UUIEditBox::execSetValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(NewText);
	P_GET_INT_OPTX(PlayerIndex, INDEX_NONE);
	P_GET_UBOOL_OPTX(bSkipNotification, FALSE);
	P_FINISH;
	SetValue(NewText, PlayerIndex, bSkipNotification);
}

void UUIEditBox::execGetValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bReturnUserText, FALSE);
	P_FINISH;
	*(FString*)Result = GetValue(bReturnUserText);
}
void UUIEditBox::execSetDataStoreBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(MarkupText);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	SetDataStoreBinding(MarkupText, BindingIndex);
}

void UUIEditBox::execGetDataStoreBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<FString*>(Result) = GetDataStoreBinding(BindingIndex);
}

void UUIEditBox::execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = RefreshSubscriberValue(BindingIndex);
}

void UUIEditBox::execNotifyDataStoreValueUpdated(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIDataStore, SourceDataStore);
	P_GET_UBOOL(bValuesInvalidated);
	P_GET_NAME(PropertyTag);
	P_GET_OBJECT(UUIDataProvider, SourceProvider);
	P_GET_INT(ArrayIndex);
	P_FINISH;
	NotifyDataStoreValueUpdated(SourceDataStore, bValuesInvalidated, PropertyTag, SourceProvider, ArrayIndex);
}

void UUIEditBox::execGetBoundDataStores(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutBoundDataStores);
	P_FINISH;
	GetBoundDataStores(OutBoundDataStores);
}

void UUIEditBox::execClearBoundDataStores(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	ClearBoundDataStores();
}

void UUIEditBox::execSaveSubscriberValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutBoundDataStores);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SaveSubscriberValue(OutBoundDataStores, BindingIndex);
}

namespace
{
const Native* FindEditBoxNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUIEditBoxexecSaveSubscriberValue"), static_cast<Native>(&UUIEditBox::execSaveSubscriberValue) },
		{ TEXT("intUUIEditBoxexecClearBoundDataStores"), static_cast<Native>(&UUIEditBox::execClearBoundDataStores) },
		{ TEXT("intUUIEditBoxexecGetBoundDataStores"), static_cast<Native>(&UUIEditBox::execGetBoundDataStores) },
		{ TEXT("intUUIEditBoxexecNotifyDataStoreValueUpdated"), static_cast<Native>(&UUIEditBox::execNotifyDataStoreValueUpdated) },
		{ TEXT("intUUIEditBoxexecRefreshSubscriberValue"), static_cast<Native>(&UUIEditBox::execRefreshSubscriberValue) },
		{ TEXT("intUUIEditBoxexecGetDataStoreBinding"), static_cast<Native>(&UUIEditBox::execGetDataStoreBinding) },
		{ TEXT("intUUIEditBoxexecSetDataStoreBinding"), static_cast<Native>(&UUIEditBox::execSetDataStoreBinding) },
		{ TEXT("intUUIEditBoxexecCalculateCaretPositionFromCursorLocation"), static_cast<Native>(&UUIEditBox::execCalculateCaretPositionFromCursorLocation) },
		{ TEXT("intUUIEditBoxexecGetValue"), static_cast<Native>(&UUIEditBox::execGetValue) },
		{ TEXT("intUUIEditBoxexecSetValue"), static_cast<Native>(&UUIEditBox::execSetValue) },
	};
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailUIEditBoxRegistrant(INT& Lookup)
{
	UUIEditBox::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindEditBoxNative);
}

IMPLEMENT_CLASS(UUINumericEditBox)

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(UUINumericEditBox) == 0x4e0);
static_assert(offsetof(UUINumericEditBox, IncrementStyle) == 0x43c);
static_assert(offsetof(UUINumericEditBox, DecrementStyle) == 0x45c);
static_assert(offsetof(UUINumericEditBox, IncrementButton) == 0x47c);
static_assert(offsetof(UUINumericEditBox, DecrementButton) == 0x480);
static_assert(offsetof(UUINumericEditBox, NumericValue) == 0x484);
static_assert(offsetof(UUINumericEditBox, DecimalPlaces) == 0x498);
static_assert(offsetof(UUINumericEditBox, IncButton_Position) == 0x49c);
static_assert(offsetof(UUINumericEditBox, DecButton_Position) == 0x4b8);
#endif

void UUINumericEditBox::Initialize(UUIScene* InOwnerScene, UUIObject* InOwner)
{
	static const FName IncrementStyleName(TEXT("IncrementStyle"));
	static const FName DecrementStyleName(TEXT("DecrementStyle"));
	auto InitializeButton = [this](UUINumericEditBoxButton*& Button, const TCHAR* NameKey, FName StyleTag)
	{
		if (!Button)
		{
			const FString Name = Localize(TEXT("UINumericEditBox"), NameKey, TEXT("Engine"), NULL, TRUE);
			Button = CastChecked<UUINumericEditBoxButton>(CreateWidget(this,
				UUINumericEditBoxButton::StaticClass(), NULL, FName(*Name)));
			Button->BackgroundImageComponent->SetStyleResolverTag(StyleTag);
		}
		InsertChild(Button, INDEX_NONE, TRUE);
	};

	InitializeButton(IncrementButton, TEXT("IncrementButtonName"), IncrementStyleName);
	InitializeButton(DecrementButton, TEXT("DecrementButtonName"), DecrementStyleName);
	Super::Initialize(InOwnerScene, InOwner);

	auto SetButtonBounds = [](UUINumericEditBoxButton& Button, FLOAT Top, FLOAT Bottom,
		FUIScreenValue_Bounds& SavedPosition)
	{
		Button.Position.SetValue(UIFACE_Left, 0.75f, EVALPOS_PercentageOwner);
		Button.Position.SetValue(UIFACE_Right, 0.25f, EVALPOS_PercentageOwner);
		Button.Position.SetValue(UIFACE_Top, Top, EVALPOS_PercentageOwner);
		Button.Position.SetValue(UIFACE_Bottom, Bottom, EVALPOS_PercentageOwner);
		SavedPosition = Button.Position;
	};
	SetButtonBounds(*IncrementButton, 0.f, 0.45f, IncButton_Position);
	SetButtonBounds(*DecrementButton, 0.55f, 0.45f, DecButton_Position);
	RefreshNumericValue();
}

void UUINumericEditBox::ResolveFacePosition(EUIWidgetFace Face)
{
	Super::ResolveFacePosition(Face);
	if (IncrementButton)
	{
		IncrementButton->Position = IncButton_Position;
	}
	if (DecrementButton)
	{
		DecrementButton->Position = DecButton_Position;
	}
}

void UUINumericEditBox::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	static const FName IncreaseBoundsName(TEXT("IncButton_Position"));
	static const FName DecreaseBoundsName(TEXT("DecButton_Position"));
	if (Event.Property && (Event.Property->GetFName() == IncreaseBoundsName
		|| Event.Property->GetFName() == DecreaseBoundsName))
	{
		RequestSceneUpdate(FALSE, TRUE, FALSE, FALSE);
	}
	Super::PostEditChangeProperty(Event);
}

void UUINumericEditBox::OnStyleResolved(UUIStyle* Style, const FName& StylePropertyName,
	INT StyleIndex, UBOOL bChanged)
{
	static const FName IncrementStyleName(TEXT("IncrementStyle"));
	static const FName DecrementStyleName(TEXT("DecrementStyle"));
	UUINumericEditBoxButton* Button = StylePropertyName == IncrementStyleName ? IncrementButton
		: StylePropertyName == DecrementStyleName ? DecrementButton : NULL;
	if (Button && Button->BackgroundImageComponent)
	{
		UUIScene* Scene = GetScene();
		if (Scene && Scene->SceneClient)
		{
			Button->BackgroundImageComponent->ImageStyle.ResolvedStyle = Style;
			Button->BackgroundImageComponent->NotifyResolveStyle(Scene->SceneClient->ActiveSkin,
				FALSE, NULL, NAME_None);
		}
	}
	Super::OnStyleResolved(Style, StylePropertyName, StyleIndex, bChanged);
}

UBOOL UUINumericEditBox::ProcessInputKey(const FSubscribedInputEventParameters& Event)
{
	static const FName IncrementAlias(TEXT("IncrementNumericValue"));
	static const FName DecrementAlias(TEXT("DecrementNumericValue"));
	static const FName ClickedAlias(TEXT("Clicked"));
	UUINumericEditBoxButton* Button = Event.InputAliasName == IncrementAlias ? IncrementButton
		: Event.InputAliasName == DecrementAlias ? DecrementButton : NULL;
	if (!Button)
	{
		return Super::ProcessInputKey(Event);
	}

	switch (Event.EventType)
	{
	case IE_Pressed:
	case IE_Repeat:
	case IE_DoubleClick:
		if (Event.InputAliasName == IncrementAlias)
		{
			IncrementValue(Button, Event.PlayerIndex);
		}
		else
		{
			DecrementValue(Button, Event.PlayerIndex);
		}
		break;
	case IE_Released:
		break;
	default:
		return Super::ProcessInputKey(Event);
	}
	FSubscribedInputEventParameters ButtonEvent = Event;
	ButtonEvent.InputAliasName = ClickedAlias;
	return Button->ProcessInputKey(ButtonEvent);
}

FString UUINumericEditBox::FormatValue() const
{
	const FLOAT Value = GetNumericValue();
	return NumericValue.bIntRange ? FString::Printf(TEXT("%i"), static_cast<INT>(Value))
		: FString::Printf(TEXT("%.*f"), DecimalPlaces > 0 ? DecimalPlaces : 4, Value);
}

UBOOL UUINumericEditBox::SetNumericValue(FLOAT NewValue, UBOOL)
{
	if (!NumericValue.SetCurrentValue(NewValue, TRUE))
	{
		return FALSE;
	}
	if (StringRenderComponent)
	{
		StringRenderComponent->SetUserText(FormatValue());
	}
	return TRUE;
}

UBOOL UUINumericEditBox::RefreshNumericValue()
{
	const FString Text = GetValue(TRUE);
	const UBOOL bNumeric = Text.IsNumeric();
	if (bNumeric)
	{
		const FLOAT Value = appAtof(*Text);
		if (Value == GetNumericValue())
		{
			return TRUE;
		}
		NumericValue.SetCurrentValue(Value, TRUE);
	}
	SetNumericValue(GetNumericValue(), bNumeric);
	return bNumeric;
}

void UUINumericEditBox::IncrementValue(UUIScreenObject*, INT PlayerIndex)
{
	const FLOAT Previous = GetNumericValue();
	if (RefreshNumericValue() && Previous < NumericValue.MaxValue)
	{
		SetNumericValue(Previous + NumericValue.GetNudgeValue(), FALSE);
		SubmitText(PlayerIndex);
	}
}

void UUINumericEditBox::DecrementValue(UUIScreenObject*, INT PlayerIndex)
{
	const FLOAT Previous = GetNumericValue();
	if (RefreshNumericValue() && Previous > NumericValue.MinValue)
	{
		SetNumericValue(Previous - NumericValue.GetNudgeValue(), FALSE);
		SubmitText(PlayerIndex);
	}
}

void UUINumericEditBox::SubmitText(INT PlayerIndex)
{
	if (RefreshNumericValue())
	{
		TArray<UUIEvent*> Events;
		ActivateEventByClass(PlayerIndex, UUIEvent_SubmitTextData::StaticClass(), this, FALSE, NULL, &Events);
		for (INT Index = 0; Index < Events.Num(); ++Index)
		{
			UUIEvent_SubmitTextData* Event = CastChecked<UUIEvent_SubmitTextData>(Events(Index));
			Event->Value = GetValue(TRUE);
			Event->PopulateLinkedVariableValues();
		}
	}
	if (StringRenderComponent)
	{
		StringRenderComponent->SetCaretPosition(StringRenderComponent->GetUserTextLength(), FALSE);
	}
}

UBOOL UUINumericEditBox::RefreshSubscriberValue(INT BindingIndex)
{
	if (__OnRefreshSubscriberValue__Delegate.IsCallable(this))
	{
		struct { UUIObject* Sender; INT BindingIndex; UBOOL ReturnValue; } Parms = {this, BindingIndex, FALSE};
		ProcessDelegate(ENGINE_OnRefreshSubscriberValue, &__OnRefreshSubscriberValue__Delegate, &Parms);
		if (Parms.ReturnValue)
		{
			return TRUE;
		}
	}
	if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
	{
		return RefreshDefaultDataStoreBinding(BindingIndex);
	}

	FUIProviderFieldValue Value;
	if (!DataSource.ResolveMarkup(TScriptInterface<IUIDataStoreSubscriber>(this))
		|| !DataSource.GetBindingValue(Value) || Value.PropertyType != DATATYPE_RangeProperty)
	{
		return FALSE;
	}
	NumericValue = Value.RangeValue;
	return SetNumericValue(GetNumericValue(), TRUE);
}

UBOOL UUINumericEditBox::SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT)
{
	FUIProviderFieldValue Value;
	Value.PropertyTag = DataSource.DataStoreField;
	Value.PropertyType = DATATYPE_RangeProperty;
	Value.StringValue = GetValue(TRUE);
	Value.RangeValue = NumericValue;
	GetBoundDataStores(OutBoundDataStores);
	return DataSource.SetBindingValue(Value);
}

void UUINumericEditBox::execGetNumericValue(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetNumericValue();
}

void UUINumericEditBox::execSetNumericValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(NewValue);
	P_GET_UBOOL_OPTX(bForceRefreshString, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetNumericValue(NewValue, bForceRefreshString);
}

void UUINumericEditBox::execIncrementValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScreenObject, Sender);
	P_GET_INT(PlayerIndex);
	P_FINISH;
	IncrementValue(Sender, PlayerIndex);
}

void UUINumericEditBox::execDecrementValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScreenObject, Sender);
	P_GET_INT(PlayerIndex);
	P_FINISH;
	DecrementValue(Sender, PlayerIndex);
}

namespace
{
const Native* FindNumericEditBoxNative(const TCHAR* Key)
{
	static const struct
	{
		const TCHAR* Key;
		Native Function;
	} Bindings[] =
	{
		{ TEXT("intUUINumericEditBoxexecGetNumericValue"), static_cast<Native>(&UUINumericEditBox::execGetNumericValue) },
		{ TEXT("intUUINumericEditBoxexecSetNumericValue"), static_cast<Native>(&UUINumericEditBox::execSetNumericValue) },
		{ TEXT("intUUINumericEditBoxexecDecrementValue"), static_cast<Native>(&UUINumericEditBox::execDecrementValue) },
		{ TEXT("intUUINumericEditBoxexecIncrementValue"), static_cast<Native>(&UUINumericEditBox::execIncrementValue) },
	};
	for (const auto& Binding : Bindings)
	{
		if (appStrcmp(Key, Binding.Key) == 0)
		{
			return &Binding.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailUINumericEditBoxRegistrant(INT& Lookup)
{
	UUINumericEditBox::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindNumericEditBoxNative);
}
#endif
