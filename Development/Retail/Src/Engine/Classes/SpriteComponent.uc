class SpriteComponent extends PrimitiveComponent
	native
	collapsecategories
	hidecategories(Object)
	editinlinenew;

var() Texture2D Sprite;
var() bool bIsScreenSizeScaled;
var() float ScreenSize;

cpptext
{
	virtual FPrimitiveSceneProxy* CreateSceneProxy();
	virtual void UpdateBounds();
}

defaultproperties
{
	Sprite=Texture2D'EngineResources.S_Actor'
	ScreenSize=0.1
}
