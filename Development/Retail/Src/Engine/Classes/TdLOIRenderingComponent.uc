class TdLOIRenderingComponent extends PrimitiveComponent
	native;

var() Texture2D Sprite;
var() bool bIsScreenSizeScaled;
var() float ScreenSize;
var transient StaticMeshActor ActualOwner;

defaultproperties
{
	Sprite=Texture2D'TdEditorResources.LoiIcon'
	ScreenSize=0.1
	HiddenGame=True
}
