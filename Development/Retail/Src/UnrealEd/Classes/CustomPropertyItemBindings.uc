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

defaultproperties
{
	CustomPropertyClasses(0)=(PropertyPathName="Engine.UIRoot:UIStyleOverride.DrawColor",PropertyItemClassName="WxCustomPropertyItem_ConditionalItem",bReplaceArrayHeaders=false,bIgnoreArrayElements=false)
	CustomPropertyClasses(1)=(PropertyPathName="Engine.UIRoot:UIStyleOverride.Opacity",PropertyItemClassName="WxCustomPropertyItem_ConditionalItem",bReplaceArrayHeaders=false,bIgnoreArrayElements=false)
	CustomPropertyClasses(2)=(PropertyPathName="Engine.UIRoot:UIStyleOverride.Padding",PropertyItemClassName="WxCustomPropertyItem_ConditionalItem",bReplaceArrayHeaders=true,bIgnoreArrayElements=true)
	CustomPropertyClasses(3)=(PropertyPathName="Engine.UIRoot:UITextStyleOverride.DrawFont",PropertyItemClassName="WxCustomPropertyItem_ConditionalItem",bReplaceArrayHeaders=false,bIgnoreArrayElements=false)
	CustomPropertyClasses(4)=(PropertyPathName="Engine.UIRoot:UITextStyleOverride.TextAttributes",PropertyItemClassName="WxCustomPropertyItem_ConditionalItem",bReplaceArrayHeaders=false,bIgnoreArrayElements=false)
	CustomPropertyClasses(5)=(PropertyPathName="Engine.UIRoot:UITextStyleOverride.TextAlignment",PropertyItemClassName="WxCustomPropertyItem_ConditionalItem",bReplaceArrayHeaders=true,bIgnoreArrayElements=true)
	CustomPropertyClasses(6)=(PropertyPathName="Engine.UIRoot:UITextStyleOverride.ClipMode",PropertyItemClassName="WxCustomPropertyItem_ConditionalItem",bReplaceArrayHeaders=false,bIgnoreArrayElements=false)
	CustomPropertyClasses(7)=(PropertyPathName="Engine.UIRoot:UITextStyleOverride.ClipAlignment",PropertyItemClassName="WxCustomPropertyItem_ConditionalItem",bReplaceArrayHeaders=false,bIgnoreArrayElements=false)
	CustomPropertyClasses(8)=(PropertyPathName="Engine.UIRoot:UITextStyleOverride.AutoScaling",PropertyItemClassName="WxCustomPropertyItem_ConditionalItem",bReplaceArrayHeaders=false,bIgnoreArrayElements=false)
	CustomPropertyClasses(9)=(PropertyPathName="Engine.UIRoot:UITextStyleOverride.DrawScale",PropertyItemClassName="WxCustomPropertyItem_ConditionalItem",bReplaceArrayHeaders=true,bIgnoreArrayElements=true)
	CustomPropertyClasses(10)=(PropertyPathName="Engine.UIRoot:UITextStyleOverride.SpacingAdjust",PropertyItemClassName="WxCustomPropertyItem_ConditionalItem",bReplaceArrayHeaders=true,bIgnoreArrayElements=true)
	CustomPropertyClasses(11)=(PropertyPathName="Engine.UIRoot:UIImageStyleOverride.Coordinates",PropertyItemClassName="WxCustomPropertyItem_ConditionalItem",bReplaceArrayHeaders=false,bIgnoreArrayElements=false)
	CustomPropertyClasses(12)=(PropertyPathName="Engine.UIRoot:UIImageStyleOverride.Formatting",PropertyItemClassName="WxCustomPropertyItem_ConditionalItem",bReplaceArrayHeaders=true,bIgnoreArrayElements=true)
	CustomPropertyClasses(13)=(PropertyPathName="UnrealEd.MaterialEditorInstanceConstant:VectorParameterValues",PropertyItemClassName="WxPropertyWindow_MaterialInstanceConstantParameters",bReplaceArrayHeaders=true,bIgnoreArrayElements=false)
	CustomPropertyClasses(14)=(PropertyPathName="UnrealEd.MaterialEditorInstanceConstant:StaticSwitchParameterValues",PropertyItemClassName="WxPropertyWindow_MaterialInstanceConstantParameters",bReplaceArrayHeaders=true,bIgnoreArrayElements=false)
	CustomPropertyClasses(15)=(PropertyPathName="UnrealEd.MaterialEditorInstanceConstant:StaticComponentMaskParameterValues",PropertyItemClassName="WxPropertyWindow_MaterialInstanceConstantParameters",bReplaceArrayHeaders=true,bIgnoreArrayElements=false)
	CustomPropertyClasses(16)=(PropertyPathName="UnrealEd.MaterialEditorInstanceConstant:ScalarParameterValues",PropertyItemClassName="WxPropertyWindow_MaterialInstanceConstantParameters",bReplaceArrayHeaders=true,bIgnoreArrayElements=false)
	CustomPropertyClasses(17)=(PropertyPathName="UnrealEd.MaterialEditorInstanceConstant:TextureParameterValues",PropertyItemClassName="WxPropertyWindow_MaterialInstanceConstantParameters",bReplaceArrayHeaders=true,bIgnoreArrayElements=false)
	CustomPropertyClasses(18)=(PropertyPathName="UnrealEd.MaterialEditorInstanceConstant:EditorVectorParameterValue.ParameterValue",PropertyItemClassName="WxCustomPropertyItem_MaterialInstanceConstantParameter",bReplaceArrayHeaders=false,bIgnoreArrayElements=false)
	CustomPropertyClasses(19)=(PropertyPathName="UnrealEd.MaterialEditorInstanceConstant:EditorStaticSwitchParameterValue.ParameterValue",PropertyItemClassName="WxCustomPropertyItem_MaterialInstanceConstantParameter",bReplaceArrayHeaders=false,bIgnoreArrayElements=false)
	CustomPropertyClasses(20)=(PropertyPathName="UnrealEd.MaterialEditorInstanceConstant:EditorStaticComponentMaskParameterValue.ParameterValue",PropertyItemClassName="WxCustomPropertyItem_MaterialInstanceConstantParameter",bReplaceArrayHeaders=false,bIgnoreArrayElements=false)
	CustomPropertyClasses(21)=(PropertyPathName="UnrealEd.MaterialEditorInstanceConstant:EditorScalarParameterValue.ParameterValue",PropertyItemClassName="WxCustomPropertyItem_MaterialInstanceConstantParameter",bReplaceArrayHeaders=false,bIgnoreArrayElements=false)
	CustomPropertyClasses(22)=(PropertyPathName="UnrealEd.MaterialEditorInstanceConstant:EditorTextureParameterValue.ParameterValue",PropertyItemClassName="WxCustomPropertyItem_MaterialInstanceConstantParameter",bReplaceArrayHeaders=false,bIgnoreArrayElements=false)
	CustomPropertyDrawProxies(0)=(PropertyPathName="Engine.UIScreenObject:PlayerInputMask",PropertyItemClassName="UnrealEd.PlayerInputMask_CustomDrawProxy",bReplaceArrayHeaders=false,bIgnoreArrayElements=false,PropertyItemClass=none)
	CustomPropertyInputProxies(0)=(PropertyPathName="Engine.UIScreenObject:PlayerInputMask",PropertyItemClassName="UnrealEd.PlayerInputMask_CustomInputProxy",bReplaceArrayHeaders=false,bIgnoreArrayElements=false,PropertyItemClass=none)
	CustomPropertyInputProxies(1)=(PropertyPathName="Engine.UIScreenObject:InactiveStates.InactiveStates",PropertyItemClassName="UnrealEd.UIState_CustomInputProxy",bReplaceArrayHeaders=false,bIgnoreArrayElements=false,PropertyItemClass=none)
	CustomPropertyInputProxies(2)=(PropertyPathName="Engine.UIScreenObject:InitialState",PropertyItemClassName="UnrealEd.UIStateClass_CustomInputProxy",bReplaceArrayHeaders=false,bIgnoreArrayElements=false,PropertyItemClass=none)
	CustomPropertyTypeDrawProxies(0)=(PropertyName="ObjectProperty",PropertyObjectClassPathName="Engine.UITexture",PropertyItemClassName="UnrealEd.UITexture_CustomDrawProxy",bReplaceArrayHeaders=false,bIgnoreArrayElements=false,PropertyItemClass=none)
	CustomPropertyTypeInputProxies(0)=(PropertyName="ObjectProperty",PropertyObjectClassPathName="Engine.UITexture",PropertyItemClassName="UnrealEd.UITexture_CustomInputProxy",bReplaceArrayHeaders=false,bIgnoreArrayElements=false,PropertyItemClass=none)
}
