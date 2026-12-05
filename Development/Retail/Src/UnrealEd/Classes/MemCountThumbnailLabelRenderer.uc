class MemCountThumbnailLabelRenderer extends ThumbnailLabelRenderer
	native;

var ThumbnailLabelRenderer AggregatedLabelRenderer;

cpptext
{
	virtual void BuildLabelList(UObject* Object, TArray<FString>& Labels);
	virtual void GetThumbnailLabelSize(UObject* Object, UFont* Font, FRenderTarget* Target, FCanvas* Canvas, DWORD& Width, DWORD& Height);
}
