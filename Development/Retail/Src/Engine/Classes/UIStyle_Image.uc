class UIStyle_Image extends UIStyle_Data
	native(UserInterface);

var(UIStyle_Image) Surface DefaultImage;
var(UIStyle_Image) TextureCoordinates Coordinates;
var(UIStyle_Image) UIImageAdjustmentData AdjustmentType[2];

defaultproperties
{
	DefaultImage=Texture2D'EngineResources.DefaultTexture'
	AdjustmentType(0)=(ProtectedRegion=(ScaleType[0]=EVALPOS_PixelOwner,ScaleType[1]=EVALPOS_PixelOwner),AdjustmentType=ADJUST_Normal,Alignment=UIALIGN_Left)
	AdjustmentType(1)=(ProtectedRegion=(ScaleType[0]=EVALPOS_PixelOwner,ScaleType[1]=EVALPOS_PixelOwner),AdjustmentType=ADJUST_Normal,Alignment=UIALIGN_Left)
	UIEditorControlClass="WxStyleImagePropertiesGroup"
}
