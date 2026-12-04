#pragma once

#if UE3_RETAIL_TD
#include "UICompDrawString.h"
#include "EngineUIPrivateClasses.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

enum EEditBoxCharacterSet : BYTE
{
	CHARSET_All,
	CHARSET_NoSpecial,
	CHARSET_AlphaOnly,
	CHARSET_NumericOnly,
	CHARSET_AlphaNumeric,
	CHARSET_MAX
};

class UUIEditBox : public UUIObject, public IUIDataStorePublisher
{
public:
	FUIDataStoreBinding DataSource;
	UUIComp_DrawStringEditbox* StringRenderComponent;
	UUIComp_DrawImage* BackgroundImageComponent;
	FStringNoInit InitialValue;
	BITFIELD bReadOnly:1;
	BITFIELD bPasswordMode:1;
	INT MaxCharacters;
	EEditBoxCharacterSet CharacterSet;
	FScriptDelegate __OnSubmitText__Delegate;

	void Initialize(UUIScene* InOwnerScene, UUIObject* InOwner) override;
	void Render_Widget(FCanvas* Canvas) override;
	void ResolveFacePosition(EUIWidgetFace Face) override;
	UBOOL ProcessInputKey(const FSubscribedInputEventParameters& Event) override;
	UBOOL ProcessInputAxis(const FSubscribedInputEventParameters& Event) override;
	UBOOL ProcessInputChar(INT PlayerIndex, TCHAR Character) override;
	void NotifyValueChanged(INT PlayerIndex, INT NotifyFlags = 0) override;
	void SetValue(const FString& NewText, INT PlayerIndex, UBOOL bSkipNotification);
	FString GetValue(UBOOL bReturnUserText) const;

	UObject* GetUObjectInterfaceUIDataStoreSubscriber() override { return this; }
	void SetDataStoreBinding(const FString& MarkupText, INT BindingIndex) override;
	FString GetDataStoreBinding(INT BindingIndex) const override;
	UBOOL RefreshSubscriberValue(INT BindingIndex) override;
	void NotifyDataStoreValueUpdated(UUIDataStore* SourceDataStore, UBOOL bValuesInvalidated,
		FName PropertyTag, UUIDataProvider* SourceProvider, INT ArrayIndex) override;
	void GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores) override;
	void ClearBoundDataStores() override;
	UBOOL SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT BindingIndex) override;

	INT CalculateCaretPositionFromCursorLocation(INT PlayerIndex);
	DECLARE_FUNCTION(execCalculateCaretPositionFromCursorLocation);
	DECLARE_FUNCTION(execSetValue);
	DECLARE_FUNCTION(execGetValue);
	DECLARE_FUNCTION(execSetDataStoreBinding);
	DECLARE_FUNCTION(execGetDataStoreBinding);
	DECLARE_FUNCTION(execRefreshSubscriberValue);
	DECLARE_FUNCTION(execNotifyDataStoreValueUpdated);
	DECLARE_FUNCTION(execGetBoundDataStores);
	DECLARE_FUNCTION(execClearBoundDataStores);
	DECLARE_FUNCTION(execSaveSubscriberValue);
	DECLARE_CLASS(UUIEditBox, UUIObject, 0, Engine)
	NO_DEFAULT_CONSTRUCTOR(UUIEditBox)

protected:
	void InitializeWidgetComponents() override;
	virtual UBOOL IsCharacterAllowed(TCHAR Character) const;

private:
	UBOOL ProcessEditKey(const FSubscribedInputEventParameters& Event);
	FString GetBoundText() const;
	INT FindWordBoundary(INT Position, UBOOL bForward) const;
	void SubmitText(INT PlayerIndex);
};
#endif
