class SoundLabelRenderer extends ThumbnailLabelRenderer
	native;

cpptext
{
	virtual void BuildLabelList(UObject* Object, TArray<FString>& Labels);
}
