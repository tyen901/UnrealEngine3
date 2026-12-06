class MaterialInstanceConstant extends MaterialInstance
	native
	collapsecategories
	hidecategories(Object);

struct native FontParameterValue
{
	var() name ParameterName;
	var() Font FontValue;
	var() int FontPage;
	var Guid ExpressionGUID;

	structdefaultproperties
	{
		ParameterName="None"
		FontValue=none
		FontPage=0
		ExpressionGUID=(A=0,B=0,C=0,D=0)
	}
};

struct native ScalarParameterValue
{
	var() name ParameterName;
	var() float ParameterValue;
	var Guid ExpressionGUID;

	structdefaultproperties
	{
		ParameterName="None"
		ParameterValue=0.0000000
		ExpressionGUID=(A=0,B=0,C=0,D=0)
	}
};

struct native TextureParameterValue
{
	var() name ParameterName;
	var() Texture ParameterValue;
	var Guid ExpressionGUID;

	structdefaultproperties
	{
		ParameterName="None"
		ParameterValue=none
		ExpressionGUID=(A=0,B=0,C=0,D=0)
	}
};

struct native VectorParameterValue
{
	var() name ParameterName;
	var() LinearColor ParameterValue;
	var Guid ExpressionGUID;

	structdefaultproperties
	{
		ParameterName="None"
		ParameterValue=(R=0.0000000,G=0.0000000,B=0.0000000,A=1.0000000)
		ExpressionGUID=(A=0,B=0,C=0,D=0)
	}
};

var() const array<FontParameterValue> FontParameterValues;
var() const array<ScalarParameterValue> ScalarParameterValues;
var() const array<TextureParameterValue> TextureParameterValues;
var() const array<VectorParameterValue> VectorParameterValues;

native function SetParent(MaterialInterface NewParent);

native function SetScalarParameterValue(name ParameterName, float Value);

native function SetTextureParameterValue(name ParameterName, Texture Value);

native function SetVectorParameterValue(name ParameterName, LinearColor Value);

native function SetFontParameterValue(name ParameterName, Font FontValue, int FontPage);

native function ClearParameterValues();
