#pragma once

#if UE3_RETAIL_TD
#include "UIComponent.h"
#include "UIList.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class IUIListElementCellProvider;
class UUIListString;
class UUITexture;

enum EUIListElementState
{
	ELEMENT_Normal,
	ELEMENT_Active,
	ELEMENT_Selected,
	ELEMENT_UnderCursor,
	ELEMENT_MAX
};

struct FUIListElementCell
{
	INT ContainerElementIndex;
	UUIList* OwnerList;
	UUIListString* ValueString;
	FUIStyleReference CellStyle[ELEMENT_MAX];

	void SetElementState(EUIListElementState State);
	void InitializeCell(INT ItemIndex, UUIList* InOwnerList);
	struct FUIListItem* GetOwnerItem() const;

protected:
	void EnsureValueString();
};

struct FUIListElementCellTemplate : public FUIListElementCell
{
	FName CellDataField;
	FStringNoInit ColumnHeaderText;
	FUIScreenValue_Extent CellSize;
	FLOAT CellPosition;

	void InitializeHeader(UUIList* InOwnerList);
	void RefreshHeader(FName NewCellDataField, const FString& HeaderText);
	void BindCell(const struct FUIListItemDataBinding& Binding, FUIListElementCell& Cell);
};

struct FUIListItemDataBinding
{
	TScriptInterface<IUIListElementCellProvider> DataSourceProvider;
	FName DataSourceTag;
	INT DataSourceIndex;
};

struct FUIListItem
{
	FUIListItemDataBinding DataSource;
	TArray<FUIListElementCell> Cells;
	BYTE ElementState;
};

struct FUIElementCellSchema
{
	TArray<FUIListElementCellTemplate> Cells;
};

class UUIComp_ListComponentBase : public UUIComponent
{
public:
	DECLARE_ABSTRACT_CLASS(UUIComp_ListComponentBase, UUIComponent, 0, Engine)
	DECLARE_WITHIN(UUIList)
};

class UUIComp_ListElementSorter : public UUIComp_ListComponentBase
{
public:
	BITFIELD bAllowCompoundSorting:1;
	BITFIELD bReversePrimarySorting:1;
	BITFIELD bReverseSecondarySorting:1;
	INT InitialSortColumn;
	INT InitialSecondarySortColumn;
	INT PrimarySortColumn;
	INT SecondarySortColumn;

	void ResetSortColumns(UBOOL bResort = TRUE);
	UBOOL ResortItems(UBOOL bCaseSensitive = FALSE);

	DECLARE_CLASS(UUIComp_ListElementSorter, UUIComp_ListComponentBase, 0, Engine)
};

class UUIComp_ListPresenter : public UUIComp_ListComponentBase, public ICustomPropertyItemHandler
{
public:
	FUIElementCellSchema ElementSchema;
	TArrayNoInit<FUIListItem> ListItems;
	BITFIELD bDisablePixelAligning:1;
	BITFIELD bDisplayColumnHeaders:1;
	BITFIELD bReapplyFormatting:1;
	BITFIELD bOnlyDrawEveryOtherElementOverlay:1;
	UUITexture* ColumnHeaderBackground[3];
	UUITexture* ListItemOverlay[4];
	FTextureCoordinates ColumnHeaderBackgroundCoordinates[3];
	FTextureCoordinates ListItemOverlayCoordinates[4];

	UBOOL AddDockingNode(TArray<FUIDockingNode>& Stack, EUIWidgetFace Face);
	void FormatAfterResolvingFace(EUIWidgetFace Face);
	UBOOL ShouldDisplayColumnHeaders() const;
	virtual INT InsertElement(INT InsertionIndex, INT Element);
	virtual INT RemoveElement(INT ItemIndex);
	virtual void RefreshElementSchema();
	virtual void ReapplyFormatting();
	UBOOL SetElementState(INT ItemIndex, EUIListElementState State);
	void GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores) const;

	UObject* GetUObjectInterfaceCustomPropertyItemHandler() override { return this; }
	UBOOL IsCustomPropertyValueIdentical(UProperty* InProperty, const UPropertyValue& NewPropertyValue, INT ArrayIndex) override;
	UBOOL EditorSetPropertyValue(UProperty* InProperty, const UPropertyValue& PropertyValue, INT ArrayIndex) override;

	DECLARE_CLASS(UUIComp_ListPresenter, UUIComp_ListComponentBase, CLASS_HasInstancedProps, Engine)
};
#endif
