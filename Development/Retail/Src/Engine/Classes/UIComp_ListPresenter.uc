class UIComp_ListPresenter extends UIComp_ListComponentBase
	native(UIPrivate)
	noteditinlinenew
	implements(CustomPropertyItemHandler)
	dependson(UIRoot);

struct native UIListElementCell
{
	var const native transient int ContainerElementIndex;
	var const transient UIList OwnerList;
	var transient UIListString ValueString;
	var UIStyleReference CellStyle[4];
};

struct native UIListElementCellTemplate extends UIListElementCell
{
	var(UIListElementCellTemplate) editconst name CellDataField;
	var(UIListElementCellTemplate) editconst string ColumnHeaderText;
	var(UIListElementCellTemplate) UIScreenValue_Extent CellSize;
	var float CellPosition;
};

struct native UIListItemDataBinding
{
	var UIListElementCellProvider DataSourceProvider;
	var name DataSourceTag;
	var int DataSourceIndex;
};

struct native UIListItem
{
	var const UIListItemDataBinding DataSource;
	var(UIListItem) transient editconst array<UIListElementCell> Cells;
	var(UIListItem) transient editconst noimport EUIListElementState ElementState;
};

struct native UIElementCellSchema
{
	var(UIElementCellSchema) array<UIListElementCellTemplate> Cells;
};

var(UIComp_ListPresenter) const UIElementCellSchema ElementSchema;
var transient array<UIListItem> ListItems;
var(Presentation) bool bDisablePixelAligning;
var(UIComp_ListPresenter) bool bDisplayColumnHeaders;
var transient bool bReapplyFormatting;
var(UIComp_ListPresenter) bool bOnlyDrawEveryOtherElementOverlay;
var(Image) const editinline export UITexture ColumnHeaderBackground[3];
var(Image) const editinline export UITexture ListItemOverlay[4];
var(Image) TextureCoordinates ColumnHeaderBackgroundCoordinates[3];
var(Image) TextureCoordinates ListItemOverlayCoordinates[4];

native final function int FindElementIndex(int DataSourceIndex);
native final function UIListElementCellProvider GetCellSchemaProvider();
native final function bool ShouldAdjustListBounds(optional EUIOrientation Orientation);
native final function bool ShouldRenderColumnHeaders();
native final function EnableColumnHeaderRendering(optional bool bShouldRenderColHeaders=true);

defaultproperties
{
	bDisplayColumnHeaders=true
	bReapplyFormatting=true
	Begin Object Class=UITexture Name=NormalOverlayTemplate
	End Object
	ListItemOverlay(0)=NormalOverlayTemplate
	Begin Object Class=UITexture Name=ActiveOverlayTemplate
	End Object
	ListItemOverlay(1)=ActiveOverlayTemplate
	Begin Object Class=UITexture Name=SelectionOverlayTemplate
	End Object
	ListItemOverlay(2)=SelectionOverlayTemplate
	Begin Object Class=UITexture Name=HoverOverlayTemplate
	End Object
	ListItemOverlay(3)=HoverOverlayTemplate
}
