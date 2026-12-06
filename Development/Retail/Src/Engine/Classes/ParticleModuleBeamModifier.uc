class ParticleModuleBeamModifier extends ParticleModuleBeamBase
	native
	editinlinenew
	hidecategories(Object);

enum BeamModifierType
{
	PEB2MT_Source,
	PEB2MT_Target
};

struct native BeamModifierOptions
{
	var() bool bModify;
	var() bool bScale;
	var() bool bLock;

	structdefaultproperties
	{
		bModify=false
		bScale=false
		bLock=false
	}
};

var(Modifier) ParticleModuleBeamModifier.BeamModifierType ModifierType;
var(Position) BeamModifierOptions PositionOptions;
var(Position) DistributionVector.RawDistributionVector Position;
var(Tangent) BeamModifierOptions TangentOptions;
var(Tangent) DistributionVector.RawDistributionVector Tangent;
var(Tangent) bool bAbsoluteTangent;
var(Strength) BeamModifierOptions StrengthOptions;
var(Strength) DistributionFloat.RawDistributionFloat Strength;

defaultproperties
{
	begin object name="DistributionPosition" class=Engine.DistributionVectorConstant
	end object
	begin object name="DistributionTangent" class=Engine.DistributionVectorConstant
	end object
	begin object name="DistributionStrength" class=Engine.DistributionFloatConstant
	end object
	Position=(Distribution=Distribution=DistributionPosition,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	Tangent=(Distribution=Distribution=DistributionTangent,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	Strength=(Distribution=Distribution=DistributionStrength,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
}
