class TextureRenderTarget2D extends TextureRenderTarget
	native(Texture)
	hidecategories(Object)
	hidecategories(Texture);

var() const int SizeX;
var() const int SizeY;
var const EPixelFormat Format;
var() TextureAddress AddressX;
var() TextureAddress AddressY;
var const LinearColor ClearColor;

static native noexport final function TextureRenderTarget2D Create(
	int InSizeX, int InSizeY, optional EPixelFormat InFormat,
	optional LinearColor InClearColor, optional bool bOnlyRenderOnce);

defaultproperties
{
	Format=PF_A8R8G8B8
	ClearColor=(R=0,G=1,B=0,A=1)
}
