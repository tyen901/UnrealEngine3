class SeqVar_ObjectList extends SeqVar_Object
	native(Sequence);

var() array<Object> ObjList;

cpptext
{
	virtual void OnCreated() override;
	virtual void OnExport() override;
	virtual UObject** GetObjectRef(INT Index) override;
	virtual FString GetValueStr() override;

#if WITH_EDITOR
	virtual void DrawExtraInfo(FCanvas* Canvas, const FVector& CircleCenter) override;
#endif

	virtual UBOOL SupportsProperty(UProperty* Property) override { return FALSE; }
}

function Object GetObjectValue()
{
	return ObjList.Length > 0 ? ObjList[0] : None;
}

function SetObjectValue(Object NewValue)
{
	ObjList[0] = NewValue;
}

defaultproperties
{
	ObjName="Object List"
	ObjColor=(B=102,G=0,R=102,A=255)
}
