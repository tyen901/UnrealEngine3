#pragma once

#if UE3_RETAIL_TD
#include "UIComponent.h"
#include "UIContextMenu.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class IUIListElementCellProvider;
class UUIListString;
class UUITexture;
struct FRenderParameters;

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
	UBOOL SortByColumn(INT ColumnIndex, UBOOL bSecondary, UBOOL bCaseSensitive);
	DECLARE_FUNCTION(execResortItems);
	DECLARE_FUNCTION(execSortItems);
	DECLARE_FUNCTION(execResetSortColumns);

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
	virtual void Render_List(FCanvas* Canvas);
	virtual void Render_ListItem(FCanvas* Canvas, INT ItemIndex, FRenderParameters& Parameters);
	void RefreshListFormatting();
	void UpdateVisibleElementCount(const FVector2D& ClientRegion);
	UBOOL ShouldDisplayColumnHeaders() const;
	TScriptInterface<IUIListElementCellProvider> GetCellSchemaProvider() const;
	DECLARE_FUNCTION(execFindElementIndex);
	DECLARE_FUNCTION(execGetCellSchemaProvider);
	DECLARE_FUNCTION(execShouldAdjustListBounds);
	DECLARE_FUNCTION(execShouldRenderColumnHeaders);
	DECLARE_FUNCTION(execEnableColumnHeaderRendering);
	virtual INT InsertElement(INT InsertionIndex, INT Element);
	virtual INT RemoveElement(INT ItemIndex);
	UBOOL SwapElements(INT FirstItem, INT SecondItem);
	virtual void RefreshElementSchema();
	void RefreshSchemaFromTags(const TMap<FName, FString>& Tags);
	void ClearElementSchema();
	virtual void ReapplyFormatting();
	UBOOL SetElementState(INT ItemIndex, EUIListElementState State);
	void GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores) const;

	UObject* GetUObjectInterfaceCustomPropertyItemHandler() override { return this; }
	UBOOL IsCustomPropertyValueIdentical(UProperty* InProperty, const UPropertyValue& NewPropertyValue, INT ArrayIndex) override;
	UBOOL EditorSetPropertyValue(UProperty* InProperty, const UPropertyValue& PropertyValue, INT ArrayIndex) override;

	DECLARE_CLASS(UUIComp_ListPresenter, UUIComp_ListComponentBase, CLASS_HasInstancedProps, Engine)
};

class UUIComp_ListPresenterCascade : public UUIComp_ListPresenter
{
public:
	DECLARE_CLASS(UUIComp_ListPresenterCascade, UUIComp_ListPresenter, CLASS_HasInstancedProps, Engine)
};

class UUIComp_ContextMenuListPresenter : public UUIComp_ListPresenterCascade
{
public:
	void RefreshElementSchema() override;
	DECLARE_CLASS(UUIComp_ContextMenuListPresenter, UUIComp_ListPresenterCascade, CLASS_HasInstancedProps, Engine)
	DECLARE_WITHIN(UUIContextMenu)
};
#endif
