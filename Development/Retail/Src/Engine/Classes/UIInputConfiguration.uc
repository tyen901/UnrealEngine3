class UIInputConfiguration extends UIRoot
	native(UserInterface)
	config(Input)
	hidecategories(Object, UIRoot);

var const config array<UIInputAliasClassMap> WidgetInputAliases;
var const config array<UIAxisEmulationDefinition> AxisEmulationDefinitions;

native final function LoadInputAliasClasses();
