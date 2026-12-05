class InterpFilter extends Object
	native(Interpolation);

var string Caption;

cpptext
{
	virtual void FilterData(class USeqAct_Interp* InData, TArray<class UInterpGroup*>& OutGroups);
}
