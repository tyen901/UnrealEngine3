class ParticleSystemThumbnailRenderer extends TextureThumbnailRenderer
	native
	config(Editor);

var Texture2D NoImage;
var Texture2D OutOfDate;

cpptext
{
	virtual void GetThumbnailSize(UObject* Object, EThumbnailPrimType PrimType, FLOAT Zoom, DWORD& Width, DWORD& Height);
	virtual void Draw(UObject* Object, EThumbnailPrimType PrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget* Target, FCanvas* Canvas, EThumbnailBackgroundType BackgroundType);
}

defaultproperties
{
	NoImage=Texture2D'EditorMaterials.ParticleSystems.PSysThumbnail_NoImage'
	OutOfDate=Texture2D'EditorMaterials.ParticleSystems.PSysThumbnail_OOD'
}
