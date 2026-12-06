class CurveEdPresetBase extends Object
	abstract
	native;

function string GetDisplayName()
{
	local string retval;

	retval = "*** ERROR ***";
	return retval;
}

function bool AreSettingsValid(bool bIsSaving)
{
	return true;
}

function bool GetRequiredKeyInTimes(out array<float> RequiredKeyInTimes)
{
	return false;
}

function bool GenerateCurve(out array<float> RequiredKeyInTimes, out array<CurveEdPresetCurve.PresetGeneratedPoint> GeneratedPoints)
{
	local bool bRetval;

	bRetval = true;
	return bRetval;
}

event FetchDisplayName(out string OutName)
{
	OutName = GetDisplayName();
}

event bool CheckAreSettingsValid(bool bIsSaving)
{
	return AreSettingsValid(bIsSaving);
}

event bool FetchRequiredKeyInTimes(out array<float> RequiredKeyInTimes)
{
	return GetRequiredKeyInTimes(RequiredKeyInTimes);
}

event bool GenerateCurveData(out array<float> RequiredKeyInTimes, out array<CurveEdPresetCurve.PresetGeneratedPoint> GeneratedPoints)
{
	return GenerateCurve(RequiredKeyInTimes, GeneratedPoints);
}
