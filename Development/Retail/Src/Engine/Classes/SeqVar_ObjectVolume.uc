class SeqVar_ObjectVolume extends SeqVar_Object
	native(Sequence);

var float LastUpdateTime;
var array<Object> ContainedObjects;
var() array<class<Object> > ExcludeClassList;
var() bool bCollidingOnly;

cpptext
{
	virtual UObject** GetObjectRef(INT Index) override;

#if WITH_EDITOR
	virtual void DrawExtraInfo(FCanvas* Canvas, const FVector& CircleCenter) override;
#endif

	virtual UBOOL SupportsProperty(UProperty* Property) override { return FALSE; }
}

defaultproperties
{
	ExcludeClassList=(class'Trigger',class'Volume')
	bCollidingOnly=True
	ObjName="Object Volume"
}
