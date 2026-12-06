class CurveEdPreset_SineWave extends CurveEdPresetBase
	native
	editinlinenew
	hidecategories(Object);

var() float Frequency;
var() float Scale;
var() float Offset;

function string GetDisplayName()
{
	local string retval;

	retval = "SineWave";
	return retval;
}

function bool AreSettingsValid(bool bIsSaving)
{
	if((Frequency <= 0.0000000) || Scale == 0.0000000)
	{
		return false;
	}
	return true;
}

function bool GetRequiredKeyInTimes(out array<float> RequiredKeyInTimes)
{
	local bool bRetval;
	local int GenerateCount, PointIndex;
	local float StepSize, Freq, SourceValue;

	bRetval = true;
	GenerateCount = 0;
	if(Frequency == float(0))
	{
		Freq = 1.0000000;
	}
	else
	{
		Freq = Frequency;
	}
	GenerateCount = int((float(4) * Freq) + float(1));
	RequiredKeyInTimes.Insert(0, GenerateCount);
	StepSize = 1.0000000 / float(GenerateCount - 1);
	SourceValue = 0.0000000;
	PointIndex = 0;
	J0x82:
	if(PointIndex < GenerateCount)
	{
		RequiredKeyInTimes[PointIndex] = SourceValue;
		SourceValue += StepSize;
		PointIndex++;
		goto J0x82;
	}
	return bRetval;
}

function bool GenerateCurve(out array<float> RequiredKeyInTimes, out array<CurveEdPresetCurve.PresetGeneratedPoint> GeneratedPoints)
{
	local bool bRetval;
	local int GenerateCount, PointIndex;
	local float Freq, SourceValue;

	bRetval = true;
	if(Frequency == float(0))
	{
		Freq = 1.0000000;
	}
	else
	{
		Freq = Frequency;
	}
	GenerateCount = RequiredKeyInTimes.Length;
	GeneratedPoints.Insert(0, GenerateCount);
	PointIndex = 0;
	J0x4D:
	if(PointIndex < GenerateCount)
	{
		SourceValue = RequiredKeyInTimes[PointIndex];
		GeneratedPoints[PointIndex].KeyIn = SourceValue;
		GeneratedPoints[PointIndex].KeyOut = (Sin(((360.0000000 * 0.0174533) * Freq) * SourceValue) * Scale) + Offset;
		GeneratedPoints[PointIndex].TangentsValid = false;
		GeneratedPoints[PointIndex].IntepMode = 1;
		PointIndex++;
		goto J0x4D;
	}
	return bRetval;
}

defaultproperties
{
	Frequency=1.0000000
	Scale=1.0000000
}
