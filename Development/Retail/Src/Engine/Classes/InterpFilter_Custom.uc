class InterpFilter_Custom extends InterpFilter
	native(Interpolation);

var editoronly array<InterpGroup> GroupsToInclude;

cpptext
{
	virtual void FilterData(class USeqAct_Interp* InData, TArray<class UInterpGroup*>& OutGroups);
}
