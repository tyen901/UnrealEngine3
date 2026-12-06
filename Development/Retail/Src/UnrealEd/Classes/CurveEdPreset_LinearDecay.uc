class CurveEdPreset_LinearDecay extends CurveEdPresetBase
	native
	editinlinenew
	hidecategories(Object);

var() float StartDecay;
var() float StartValue;
var() float EndDecay;
var() float EndValue;

function string GetDisplayName()
{
	local string retval;

	retval = "LinearDecay";
	return retval;
}

function bool AreSettingsValid(bool bIsSaving)
{
	if(StartDecay >= EndDecay)
	{
		return false;
	}
	return true;
}

function bool GetRequiredKeyInTimes(out array<float> RequiredKeyInTimes)
{
	local bool bRetval;
	local int GenerateCount, PointCount;

	bRetval = true;
	GenerateCount = 2;
	if(StartDecay > 0.0000000)
	{
		GenerateCount += 1;
	}
	if(EndDecay < 1.0000000)
	{
		GenerateCount += 1;
	}
	RequiredKeyInTimes.Insert(0, GenerateCount);
	RequiredKeyInTimes[PointCount] = 0.0000000;
	PointCount++;
	if(StartDecay != 0.0000000)
	{
		RequiredKeyInTimes[PointCount] = StartDecay;
		PointCount++;
	}
	RequiredKeyInTimes[PointCount] = EndDecay;
	PointCount++;
	if(EndDecay < 1.0000000)
	{
		RequiredKeyInTimes[PointCount] = 1.0000000;
		PointCount++;
	}
	return bRetval;
}

function bool GenerateCurve(out array<float> RequiredKeyInTimes, out array<CurveEdPresetCurve.PresetGeneratedPoint> GeneratedPoints)
{
	local bool bRetval;
	local int GenerateCount, PointCount;
	local float CurrentKeyIn, Difference, Alpha;

	bRetval = true;
	GenerateCount = RequiredKeyInTimes.Length;
	GeneratedPoints.Insert(0, GenerateCount);
	Difference = EndDecay - StartDecay;
	PointCount = 0;
	J0x39:
	if(PointCount < RequiredKeyInTimes.Length)
	{
		CurrentKeyIn = RequiredKeyInTimes[PointCount];
		GeneratedPoints[PointCount].KeyIn = CurrentKeyIn;
		GeneratedPoints[PointCount].TangentsValid = false;
		GeneratedPoints[PointCount].IntepMode = 1;
		if(CurrentKeyIn < StartDecay)
		{
			GeneratedPoints[PointCount].KeyOut = StartValue;
			goto J0x145;
		}
		if(CurrentKeyIn > EndDecay)
		{
			GeneratedPoints[PointCount].KeyOut = EndValue;
			goto J0x145;
		}
		Alpha = (CurrentKeyIn - StartDecay) / Difference;
		GeneratedPoints[PointCount].KeyOut = Lerp(StartValue, EndValue, Alpha);
		J0x145:
		PointCount++;
		goto J0x39;
	}
	return bRetval;
}

defaultproperties
{
	StartValue=1.0000000
	EndDecay=1.0000000
}
