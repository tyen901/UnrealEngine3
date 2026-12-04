class Texture2DComposite extends Texture
	native(Texture)
	hidecategories(Object);

struct native SourceTexture2DRegion
{
	var int OffsetX;
	var int OffsetY;
	var int SizeX;
	var int SizeY;
	var Texture2D Texture2D;
};

var array<SourceTexture2DRegion> SourceRegions;
var int MaxTextureSize;

native final function bool SourceTexturesFullyStreamedIn();
native final function UpdateCompositeTexture(int NumMipsToGenerate);
native final function ResetSourceRegions();

defaultproperties
{
	NeverStream=True
}
