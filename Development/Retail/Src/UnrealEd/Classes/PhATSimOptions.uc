class PhATSimOptions extends Object
	hidecategories(Object)
	config(Editor)
	native;

var(Anim) transient AnimSet PreviewAnimSet;
var(Anim) transient float PhysicsBlend;
var(Anim) transient bool bBlendOnPoke;
var(Simulation) config bool bDrawContacts;
var(Advanced) config bool bPromptOnBoneDelete;
var(Advanced) config bool bShowConstraintsAsPoints;
var(Advanced) config bool bShowNamesInHierarchy;
var(Anim) config float PokePauseTime;
var(Anim) config float PokeBlendTime;
var(Anim) transient float AngularSpringScale;
var(Anim) transient float AngularDampingScale;
var(Simulation) config float SimSpeed;
var(Simulation) config float FloorGap;
var(Simulation) config float GravScale;
var(MouseSpring) config float HandleLinearDamping;
var(MouseSpring) config float HandleLinearStiffness;
var(MouseSpring) config float HandleAngularDamping;
var(MouseSpring) config float HandleAngularStiffness;
var(Poking) config float PokeStrength;
var(Lighting) config float SkyBrightness;
var(Lighting) config float Brightness;
var(Snap) config float AngularSnap;
var(Snap) config float LinearSnap;

defaultproperties
{
	PhysicsBlend=1.0
	bPromptOnBoneDelete=true
	bShowNamesInHierarchy=true
	PokePauseTime=0.5
	PokeBlendTime=0.5
	AngularSpringScale=1.0
	AngularDampingScale=1.0
	SimSpeed=1.0
	FloorGap=25.0
	GravScale=1.0
	PokeStrength=100.0
	SkyBrightness=0.25
	Brightness=1.0
	AngularSnap=15.0
	LinearSnap=2.0
}
