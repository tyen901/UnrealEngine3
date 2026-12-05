class InterpFilter_Classes extends InterpFilter
	native(Interpolation);

var editoronly class<Object> ClassToFilterBy;

cpptext
{
	virtual void FilterData(class USeqAct_Interp* InData, TArray<class UInterpGroup*>& OutGroups);
}
