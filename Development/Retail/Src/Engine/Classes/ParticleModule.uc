class ParticleModule extends Object
	abstract
	native
	editinlinenew
	hidecategories(Object);

enum EModuleType
{
	EPMT_General,
	EPMT_TypeData,
	EPMT_Beam,
	EPMT_Trail,
	EPMT_Spawn,
	EPMT_Required
};

enum EParticleSourceSelectionMethod
{
	EPSSM_Random,
	EPSSM_Sequential
};

struct native transient ParticleCurvePair
{
	var init string CurveName;
	var init Object CurveObject;

	structdefaultproperties
	{
		CurveName=""
		CurveObject=none
	}
};

var bool bSpawnModule;
var bool bUpdateModule;
var bool bCurvesAsColor;
var(Cascade) bool b3DDrawMode;
var bool bSupported3DDrawMode;
var bool bEnabled;
var bool bEditable;
var bool LODDuplicate;
var(Cascade) Color ModuleEditorColor;
var const byte LODValidity;
var array<name> IdenticalIgnoreProperties;

defaultproperties
{
	bEnabled=true
	bEditable=true
	LODDuplicate=true
	IdenticalIgnoreProperties(0)="bSpawnModule"
	IdenticalIgnoreProperties(1)="bUpdateModule"
	IdenticalIgnoreProperties(2)="bCurvesAsColor"
	IdenticalIgnoreProperties(3)="b3DDrawMode"
	IdenticalIgnoreProperties(4)="bSupported3DDrawMode"
	IdenticalIgnoreProperties(5)="bEditable"
	IdenticalIgnoreProperties(6)="ModuleEditorColor"
	IdenticalIgnoreProperties(7)="IdenticalIgnoreProperties"
	IdenticalIgnoreProperties(8)="LODValidity"
}
