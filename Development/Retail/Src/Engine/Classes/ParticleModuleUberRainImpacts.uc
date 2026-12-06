class ParticleModuleUberRainImpacts extends ParticleModuleUberBase
	native
	editinlinenew
	collapsecategories
	hidecategories(Object);

var(Lifetime) DistributionFloat.RawDistributionFloat Lifetime;
var(Size) DistributionVector.RawDistributionVector StartSize;
var(Rotation) DistributionVector.RawDistributionVector StartRotation;
var(Rotation) bool bInheritParent;
var(Size) bool MultiplyX;
var(Size) bool MultiplyY;
var(Size) bool MultiplyZ;
var(Location) bool bIsUsingCylinder;
var(Location) bool bPositive_X;
var(Location) bool bPositive_Y;
var(Location) bool bPositive_Z;
var(Location) bool bNegative_X;
var(Location) bool bNegative_Y;
var(Location) bool bNegative_Z;
var(Location) bool bSurfaceOnly;
var(Location) bool bVelocity;
var(Location) bool bRadialVelocity;
var(Size) DistributionVector.RawDistributionVector LifeMultiplier;
var(Location) DistributionFloat.RawDistributionFloat PC_VelocityScale;
var(Location) DistributionVector.RawDistributionVector PC_StartLocation;
var(Location) DistributionFloat.RawDistributionFloat PC_StartRadius;
var(Location) DistributionFloat.RawDistributionFloat PC_StartHeight;
var(Location) ParticleModuleLocationPrimitiveCylinder.CylinderHeightAxis PC_HeightAxis;
var(Color) DistributionVector.RawDistributionVector ColorOverLife;
var(Color) DistributionFloat.RawDistributionFloat AlphaOverLife;

defaultproperties
{
	begin object name="DistributionLifetime" class=Engine.DistributionFloatUniform
	end object
	begin object name="DistributionStartSize" class=Engine.DistributionVectorUniform
		Max=(X=1.0000000,Y=1.0000000,Z=1.0000000)
		Min=(X=1.0000000,Y=1.0000000,Z=1.0000000)
	end object
	begin object name="DistributionStartRotation" class=Engine.DistributionVectorUniform
		Max=(X=360.0000000,Y=360.0000000,Z=360.0000000)
	end object
	begin object name="DistributionLifeMultiplier" class=Engine.DistributionVectorConstant
	end object
	begin object name="DistributionPC_VelocityScale" class=Engine.DistributionFloatConstant
		Constant=1.0000000
	end object
	begin object name="DistributionPC_StartLocation" class=Engine.DistributionVectorConstant
	end object
	begin object name="DistributionPC_StartRadius" class=Engine.DistributionFloatConstant
		Constant=50.0000000
	end object
	begin object name="DistributionPC_StartHeight" class=Engine.DistributionFloatConstant
		Constant=50.0000000
	end object
	begin object name="DistributionColorOverLife" class=Engine.DistributionVectorConstantCurve
	end object
	begin object name="DistributionAlphaOverLife" class=Engine.DistributionFloatConstant
		Constant=255.8999939
	end object
	Lifetime=(Distribution=Distribution=DistributionLifetime,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	StartSize=(Distribution=Distribution=DistributionStartSize,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=6,LookupTable=(1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	StartRotation=(Distribution=Distribution=DistributionStartRotation,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=6,LookupTable=(0.0000000,360.0000000,0.0000000,0.0000000,0.0000000,360.0000000,360.0000000,360.0000000,0.0000000,0.0000000,0.0000000,360.0000000,360.0000000,360.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	MultiplyX=true
	MultiplyY=true
	MultiplyZ=true
	bIsUsingCylinder=true
	bPositive_X=true
	bPositive_Y=true
	bPositive_Z=true
	bNegative_X=true
	bNegative_Y=true
	bNegative_Z=true
	bRadialVelocity=true
	LifeMultiplier=(Distribution=Distribution=DistributionLifeMultiplier,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	PC_VelocityScale=(Distribution=Distribution=DistributionPC_VelocityScale,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(1.0000000,1.0000000,1.0000000,1.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	PC_StartLocation=(Distribution=Distribution=DistributionPC_StartLocation,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	PC_StartRadius=(Distribution=Distribution=DistributionPC_StartRadius,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(50.0000000,50.0000000,50.0000000,50.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	PC_StartHeight=(Distribution=Distribution=DistributionPC_StartHeight,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(50.0000000,50.0000000,50.0000000,50.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	PC_HeightAxis=PMLPC_HEIGHTAXIS_Z
	ColorOverLife=(Distribution=Distribution=DistributionColorOverLife,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	AlphaOverLife=(Distribution=Distribution=DistributionAlphaOverLife,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(255.8999939,255.8999939,255.8999939,255.8999939),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bSpawnModule=true
	bUpdateModule=true
	bSupported3DDrawMode=true
}
