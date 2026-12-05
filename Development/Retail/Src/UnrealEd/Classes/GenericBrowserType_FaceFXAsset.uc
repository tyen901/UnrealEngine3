class GenericBrowserType_FaceFXAsset extends GenericBrowserType
	native;

cpptext
{
	virtual void Init();
	virtual UBOOL ShowObjectEditor(UObject* Object);
	virtual void InvokeCustomCommand(INT Command, TArray<UObject*>& Objects);
}

defaultproperties
{
	Description="FaceFX Asset"
}
