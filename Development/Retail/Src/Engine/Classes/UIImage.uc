class UIImage extends UIObject
	native(UserInterface)
	placeable
	implements(UIDataStorePublisher);

var(Data) UIDataStoreBinding ImageDataSource;
var(Image) const export editinline noclear UIComp_DrawImage ImageComponent;

final public function SetValue(Surface NewImage)
{
	ImageComponent.SetImage(NewImage);
}

native final public function SetDataStoreBinding(string MarkupText, optional int BindingIndex);

native final public function string GetDataStoreBinding(optional int BindingIndex);

native final public function bool RefreshSubscriberValue(optional int BindingIndex);

native final public function NotifyDataStoreValueUpdated(
	UIDataStore SourceDataStore,
	bool bValuesInvalidated,
	name PropertyTag,
	UIDataProvider SourceProvider,
	int ArrayIndex
);

native final public function GetBoundDataStores(out array<UIDataStore> out_BoundDataStores);

native final public function ClearBoundDataStores();

native final public function bool SaveSubscriberValue(
	out array<UIDataStore> out_BoundDataStores,
	optional int BindingIndex
);

defaultproperties
{
	ImageDataSource=(RequiredFieldType=DATATYPE_Property,BindingIndex=INDEX_NONE)
	PrimaryStyle=(DefaultStyleTag=DefaultImageStyle,RequiredStyleClass=class'UIStyle_Image')
	bSupportsPrimaryStyle=false
	Position=(Value[2]=50,Value[3]=50,ScaleType[2]=EVALPOS_PixelOwner,ScaleType[3]=EVALPOS_PixelOwner)

	Begin Object Class=UIComp_DrawImage Name=ImageComponentTemplate
	End Object
	ImageComponent=ImageComponentTemplate
}
