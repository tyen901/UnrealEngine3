class UIPropertyDataProvider extends UIDataProvider
	native(UIPrivate)
	abstract;

var const array<class<Property> > ComplexPropertyTypes;

event bool GetCustomPropertyValue(out UIProviderScriptFieldValue PropertyValue, optional int ArrayIndex=INDEX_NONE);

defaultproperties
{
	ComplexPropertyTypes(0)=class'StructProperty'
	ComplexPropertyTypes(1)=class'MapProperty'
	ComplexPropertyTypes(2)=class'ArrayProperty'
	ComplexPropertyTypes(3)=class'DelegateProperty'
}
