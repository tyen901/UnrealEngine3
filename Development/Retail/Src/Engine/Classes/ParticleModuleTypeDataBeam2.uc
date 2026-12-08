class ParticleModuleTypeDataBeam2 extends ParticleModuleTypeDataBase
	native
	editinlinenew
	hidecategories(Object);

enum EBeam2Method
{
	PEB2M_Distance,
	PEB2M_Target,
	PEB2M_Branch
};

enum EBeamTaperMethod
{
	PEBTM_None,
	PEBTM_Full,
	PEBTM_Partial
};

struct BeamTargetData
{
	var() name TargetName;
	var() float TargetPercentage;

	structdefaultproperties
	{
		TargetName="None"
		TargetPercentage=0.0000000
	}
};

var(Beam) ParticleModuleTypeDataBeam2.EBeam2Method BeamMethod;
var(Taper) ParticleModuleTypeDataBeam2.EBeamTaperMethod TaperMethod;
var(Beam) int TextureTile;
var(Beam) float TextureTileDistance;
var(Beam) int Sheets;
var(Beam) int MaxBeamCount;
var(Beam) float Speed;
var(Beam) int InterpolationPoints;
var(Beam) bool bAlwaysOn;
var(Rendering) bool RenderGeometry;
var(Rendering) bool RenderDirectLine;
var(Rendering) bool RenderLines;
var(Rendering) bool RenderTessellation;
var(Branching) name BranchParentName;
var(Distance) DistributionFloat.RawDistributionFloat Distance;
var(Taper) DistributionFloat.RawDistributionFloat TaperFactor;
var(Taper) DistributionFloat.RawDistributionFloat TaperScale;

defaultproperties
{
	begin object class=Engine.DistributionVectorConstant name=DistributionNoiseSpeed
		Constant=(X=50.0,Y=50.0,Z=50.0)
	end object
	begin object name="DistributionDistance" class=Engine.DistributionFloatConstant
		Constant=25.0000000
	end object
	begin object name="DistributionTaperFactor" class=Engine.DistributionFloatConstant
		Constant=1.0000000
	end object
	begin object name="DistributionTaperScale" class=Engine.DistributionFloatConstant
		Constant=1.0000000
	end object
	BeamMethod=PEB2M_Target
	TextureTile=1
	Sheets=1
	Speed=10.0000000
	RenderGeometry=true
	Distance=(Distribution=DistributionDistance,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(25.0000000,25.0000000,25.0000000,25.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	TaperFactor=(Distribution=DistributionTaperFactor,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(1.0000000,1.0000000,1.0000000,1.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	TaperScale=(Distribution=DistributionTaperScale,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(1.0000000,1.0000000,1.0000000,1.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
}
