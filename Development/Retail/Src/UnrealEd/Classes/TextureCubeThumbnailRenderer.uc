class TextureCubeThumbnailRenderer extends TextureThumbnailRenderer
	native;

cpptext
{
	virtual void GetThumbnailSize(UObject* Object, EThumbnailPrimType PrimType, FLOAT Zoom, DWORD& Width, DWORD& Height);
	virtual void Draw(UObject* Object, EThumbnailPrimType PrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget* Target, FCanvas* Canvas, EThumbnailBackgroundType BackgroundType);
}
