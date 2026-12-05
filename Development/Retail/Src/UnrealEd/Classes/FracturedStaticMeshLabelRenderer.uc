class FracturedStaticMeshLabelRenderer extends StaticMeshLabelRenderer
	native;

cpptext
{
	virtual void BuildLabelList(UObject* Object, TArray<FString>& Labels);
}
