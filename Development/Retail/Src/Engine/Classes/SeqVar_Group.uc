class SeqVar_Group extends SeqVar_Object
	native(Sequence);

var() name GroupName;
var transient bool bCachedList;
var transient array<Object> Actors;

cpptext
{
	virtual FString GetValueStr() override;
	virtual UObject** GetObjectRef(INT Index) override;
}

defaultproperties
{
	ObjName="Group"
}
