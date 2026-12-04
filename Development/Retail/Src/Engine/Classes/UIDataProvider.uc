class UIDataProvider extends UIRoot
	native(UIPrivate)
	transient
	abstract;

enum EProviderAccessType
{
	ACCESS_ReadOnly,
	ACCESS_WriteAll
};

struct UIDataProviderField
{
	var alwaysinit name FieldTag;
	var alwaysinit EUIDataProviderFieldType FieldType;
	var alwaysinit array<UIDataProvider> FieldProviders;

	structdefaultproperties
	{
		FieldType=DATATYPE_Property
	}
};

var EProviderAccessType WriteAccessType;
var array<delegate<OnDataProviderPropertyChange> > ProviderChangedNotifies;

delegate OnDataProviderPropertyChange(UIDataProvider SourceProvider, name PropTag);

event NotifyPropertyChanged(optional name PropTag)
{
	local int Index;
	local delegate<OnDataProviderPropertyChange> Subscriber;

	for (Index=0; Index<ProviderChangedNotifies.Length; Index++)
	{
		Subscriber=ProviderChangedNotifies[Index];
		Subscriber(Self, PropTag);
	}
}

protected final function AddPropertyNotificationChangeRequest(delegate<OnDataProviderPropertyChange> InDelegate)
{
	local int NewIndex;

	NewIndex=ProviderChangedNotifies.Length;
	ProviderChangedNotifies.Length=NewIndex+1;
	ProviderChangedNotifies[NewIndex]=InDelegate;
}

protected final function RemovePropertyNotificationChangeRequest(delegate<OnDataProviderPropertyChange> InDelegate)
{
	local int Index;

	Index=ProviderChangedNotifies.Find(InDelegate);
	if (Index!=INDEX_NONE)
	{
		ProviderChangedNotifies.Remove(Index,1);
	}
}

event GetSupportedScriptFields(out array<UIDataProviderField> out_Fields);
event bool GetFieldValue(string FieldName, out UIProviderScriptFieldValue FieldValue, optional int ArrayIndex=INDEX_NONE);
event bool SetFieldValue(string FieldName, const out UIProviderScriptFieldValue FieldValue, optional int ArrayIndex=INDEX_NONE);
event string GenerateScriptMarkupString(name DataTag);
event string GenerateFillerData(string DataTag);

native function bool GetFieldValueFromScript(string FieldName, out UIProviderFieldValue FieldValue, optional int ArrayIndex=INDEX_NONE);
