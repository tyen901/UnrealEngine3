class GenericBrowserType extends Object
	abstract
	native
	hidecategories(Object, GenericBrowserType);

struct native GenericBrowserTypeInfo
{
	var const Class Class;
	var const Color BorderColor;
	var native const QWord RequiredFlags;
	var native const Pointer ContextMenu;
	var GenericBrowserType BrowserType;
	var native Pointer IsSupportedCallback;

	structdefaultproperties
	{
		Class=none
		BorderColor=(R=0,G=0,B=0,A=0)
		BrowserType=none
	}
};

var string Description;
var native array<GenericBrowserTypeInfo> SupportInfo;
var Color BorderColor;
