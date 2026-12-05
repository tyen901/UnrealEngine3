class SkeletalMeshThumbnailRenderer extends DefaultSizedThumbnailRenderer
	native
	config(Editor);

cpptext
{
	virtual void Draw(UObject* Object, EThumbnailPrimType PrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget* Target, FCanvas* Canvas, EThumbnailBackgroundType BackgroundType);
}
