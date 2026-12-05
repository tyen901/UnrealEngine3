class DistributionFloatSoundParameter extends DistributionFloatParameterBase
	native(Sound)
	collapsecategories
	hidecategories(Object)
	editinlinenew;

cpptext
{
	virtual UBOOL GetParamValue(UObject* Data, FName ParamName, FLOAT& OutValue);
}
