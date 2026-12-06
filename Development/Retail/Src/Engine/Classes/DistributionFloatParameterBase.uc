class DistributionFloatParameterBase extends DistributionFloatConstant
	abstract
	native
	editinlinenew
	collapsecategories
	hidecategories(Object);

enum DistributionParamMode
{
	DPM_Normal,
	DPM_Abs,
	DPM_Direct
};

var() name ParameterName;
var() float MinInput;
var() float MaxInput;
var() float MinOutput;
var() float MaxOutput;
var() DistributionFloatParameterBase.DistributionParamMode ParamMode;

defaultproperties
{
	MaxInput=1.0000000
	MaxOutput=1.0000000
}
