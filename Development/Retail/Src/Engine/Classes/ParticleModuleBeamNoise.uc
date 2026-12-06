class ParticleModuleBeamNoise extends ParticleModuleBeamBase
	native
	editinlinenew
	hidecategories(Object);

var(LowFreq) bool bLowFreq_Enabled;
var(LowFreq) bool bNRScaleEmitterTime;
var(LowFreq) bool bSmooth;
var const bool bNoiseLock;
var(LowFreq) bool bOscillate;
var(LowFreq) bool bUseNoiseTangents;
var(LowFreq) bool bTargetNoise;
var(LowFreq) bool bApplyNoiseScale;
var(LowFreq) int Frequency;
var(LowFreq) int Frequency_LowRange;
var(LowFreq) DistributionVector.RawDistributionVector NoiseRange;
var(LowFreq) DistributionFloat.RawDistributionFloat NoiseRangeScale;
var(LowFreq) DistributionVector.RawDistributionVector NoiseSpeed;
var(LowFreq) float NoiseLockRadius;
var(LowFreq) float NoiseLockTime;
var(LowFreq) float NoiseTension;
var(LowFreq) DistributionFloat.RawDistributionFloat NoiseTangentStrength;
var(LowFreq) int NoiseTessellation;
var(LowFreq) float FrequencyDistance;
var(LowFreq) DistributionFloat.RawDistributionFloat NoiseScale;

defaultproperties
{
	begin object name="DistributionNoiseRange" class=Engine.DistributionVectorConstant
		Constant=(X=50.0000000,Y=50.0000000,Z=50.0000000)
	end object
	begin object name="DistributionNoiseRangeScale" class=Engine.DistributionFloatConstant
		Constant=1.0000000
	end object
	begin object name="DistributionNoiseSpeed" class=Engine.DistributionVectorConstant
		Constant=(X=50.0000000,Y=50.0000000,Z=50.0000000)
	end object
	begin object name="DistributionNoiseTangentStrength" class=Engine.DistributionFloatConstant
		Constant=250.0000000
	end object
	begin object name="DistributionNoiseScale" class=Engine.DistributionFloatConstantCurve
	end object
	NoiseRange=(Distribution=Distribution=DistributionNoiseRange,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(50.0000000,50.0000000,50.0000000,50.0000000,50.0000000,50.0000000,50.0000000,50.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	NoiseRangeScale=(Distribution=Distribution=DistributionNoiseRangeScale,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(1.0000000,1.0000000,1.0000000,1.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	NoiseSpeed=(Distribution=Distribution=DistributionNoiseSpeed,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(50.0000000,50.0000000,50.0000000,50.0000000,50.0000000,50.0000000,50.0000000,50.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	NoiseLockRadius=1.0000000
	NoiseTension=0.5000000
	NoiseTangentStrength=(Distribution=Distribution=DistributionNoiseTangentStrength,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(250.0000000,250.0000000,250.0000000,250.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	NoiseTessellation=1
	NoiseScale=(Distribution=Distribution=DistributionNoiseScale,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
}
