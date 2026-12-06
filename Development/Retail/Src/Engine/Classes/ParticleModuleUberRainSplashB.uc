class ParticleModuleUberRainSplashB extends ParticleModuleUberBase
	native
	editinlinenew
	collapsecategories
	hidecategories(Object);

var(Lifetime) DistributionFloat.RawDistributionFloat Lifetime;
var(Size) DistributionVector.RawDistributionVector StartSize;
var(Color) DistributionVector.RawDistributionVector ColorOverLife;
var(Color) DistributionFloat.RawDistributionFloat AlphaOverLife;
var(Size) DistributionVector.RawDistributionVector LifeMultiplier;
var(Size) bool MultiplyX;
var(Size) bool MultiplyY;
var(Size) bool MultiplyZ;
var(Rotation) DistributionFloat.RawDistributionFloat StartRotationRate;

defaultproperties
{
	begin object name="DistributionLifetime" class=Engine.DistributionFloatUniform
	end object
	begin object name="DistributionStartSize" class=Engine.DistributionVectorUniform
		Max=(X=1.0000000,Y=1.0000000,Z=1.0000000)
		Min=(X=1.0000000,Y=1.0000000,Z=1.0000000)
	end object
	begin object name="DistributionColorOverLife" class=Engine.DistributionVectorConstantCurve
	end object
	begin object name="DistributionAlphaOverLife" class=Engine.DistributionFloatConstant
		Constant=255.8999939
	end object
	begin object name="DistributionLifeMultiplier" class=Engine.DistributionVectorConstant
	end object
	begin object name="DistributionStartRotationRate" class=Engine.DistributionFloatConstant
	end object
	Lifetime=(Distribution=Distribution=DistributionLifetime,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	StartSize=(Distribution=Distribution=DistributionStartSize,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=6,LookupTable=(1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	ColorOverLife=(Distribution=Distribution=DistributionColorOverLife,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	AlphaOverLife=(Distribution=Distribution=DistributionAlphaOverLife,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(255.8999939,255.8999939,255.8999939,255.8999939),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	LifeMultiplier=(Distribution=Distribution=DistributionLifeMultiplier,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	MultiplyX=true
	MultiplyY=true
	MultiplyZ=true
	StartRotationRate=(Distribution=Distribution=DistributionStartRotationRate,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bSpawnModule=true
	bUpdateModule=true
	bSupported3DDrawMode=true
}
