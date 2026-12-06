class InterpData extends SequenceVariable
	native
	hidecategories(Object);

var float InterpLength;
var float PathBuildTime;
var export array<export InterpGroup> InterpGroups;
var export InterpCurveEdSetup CurveEdSetup;
var editoronly array<InterpFilter> InterpFilters;
var InterpFilter SelectedFilter;
var editoronly transient array<InterpFilter> DefaultFilters;
var float EdSectionStart;
var float EdSectionEnd;

defaultproperties
{
	InterpLength=5.0000000
	begin object name="FilterAll" class=Engine.InterpFilter
		Caption="All"
	end object
	DefaultFilters(0)=FilterAll
	begin object name="FilterCameras" class=Engine.InterpFilter_Classes
		ClassToFilterBy=Class'Engine.CameraActor'
		Caption="Cameras"
	end object
	DefaultFilters(1)=FilterCameras
	begin object name="FilterSkeletalMeshes" class=Engine.InterpFilter_Classes
		ClassToFilterBy=Class'Engine.SkeletalMeshActor'
		Caption="Skeletal Meshes"
	end object
	DefaultFilters(2)=FilterSkeletalMeshes
	EdSectionStart=1.0000000
	EdSectionEnd=2.0000000
	ObjName="Matinee Data"
	ObjColor=(R=255,G=128,B=0,A=255)
}
