class CustomPropertyItemBindings extends Object
	native
	config(Editor);

struct native PropertyItemCustomProxy
{
	var() config string PropertyPathName;
	var() config string PropertyItemClassName;
	var() config bool bReplaceArrayHeaders;
	var() config bool bIgnoreArrayElements;
	var transient Class PropertyItemClass;

	structdefaultproperties
	{
		PropertyPathName=""
		PropertyItemClassName=""
		bReplaceArrayHeaders=false
		bIgnoreArrayElements=false
		PropertyItemClass=none
	}
};

struct native PropertyTypeCustomProxy
{
	var() config name PropertyName;
	var() config string PropertyObjectClassPathName;
	var() config string PropertyItemClassName;
	var() config bool bReplaceArrayHeaders;
	var() config bool bIgnoreArrayElements;
	var transient Class PropertyItemClass;

	structdefaultproperties
	{
		PropertyName="None"
		PropertyObjectClassPathName=""
		PropertyItemClassName=""
		bReplaceArrayHeaders=false
		bIgnoreArrayElements=false
		PropertyItemClass=none
	}
};

struct native PropertyItemCustomClass
{
	var() config string PropertyPathName;
	var() config string PropertyItemClassName;
	var() config bool bReplaceArrayHeaders;
	var() config bool bIgnoreArrayElements;
	var native transient Pointer WxPropertyItemClass;

	structdefaultproperties
	{
		PropertyPathName=""
		PropertyItemClassName=""
		bReplaceArrayHeaders=false
		bIgnoreArrayElements=false
	}
};

struct native PropertyTypeCustomClass
{
	var() config name PropertyName;
	var() config string PropertyObjectClassPathName;
	var() config string PropertyItemClassName;
	var() config bool bReplaceArrayHeaders;
	var() config bool bIgnoreArrayElements;
	var native transient Pointer WxPropertyItemClass;

	structdefaultproperties
	{
		PropertyName="None"
		PropertyObjectClassPathName=""
		PropertyItemClassName=""
		bReplaceArrayHeaders=false
		bIgnoreArrayElements=false
	}
};

var() config array<config PropertyItemCustomClass> CustomPropertyClasses;
var() config array<config PropertyTypeCustomClass> CustomPropertyTypeClasses;
var() config array<config PropertyItemCustomProxy> CustomPropertyDrawProxies;
var() config array<config PropertyItemCustomProxy> CustomPropertyInputProxies;
var() config array<config PropertyTypeCustomProxy> CustomPropertyTypeDrawProxies;
var() config array<config PropertyTypeCustomProxy> CustomPropertyTypeInputProxies;
