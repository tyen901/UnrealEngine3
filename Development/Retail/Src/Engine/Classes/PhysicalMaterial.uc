class PhysicalMaterial extends Object
	native(Physics)
	collapsecategories
	hidecategories(Object);

var transient int MaterialIndex;
var() float Friction;
var() float Restitution;
var() bool bForceConeFriction;
var(Advanced) bool bEnableAnisotropicFriction;
var(Advanced) vector AnisoFrictionDir;
var(Advanced) float FrictionV;
var() float Density;
var() float AngularDamping;
var() float LinearDamping;
var() float MagneticResponse;
var() float WindResponse;
var(Impact) float ImpactThreshold;
var(Impact) float ImpactReFireDelay;
var(Impact) ParticleSystem ImpactEffect;
var(Impact) SoundCue ImpactSound;
var(Slide) float SlideThreshold;
var(Slide) float SlideReFireDelay;
var(Slide) ParticleSystem SlideEffect;
var(Slide) SoundCue SlideSound;
var(Parent) PhysicalMaterial Parent;
var(PhysicalProperties) export editinline PhysicalMaterialPropertyBase PhysicalMaterialProperty;

cpptext
{
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
	virtual UBOOL Rename(const TCHAR* InName = NULL, UObject* NewOuter = NULL, ERenameFlags Flags = REN_None);
}

function PhysicalMaterialPropertyBase GetPhysicalMaterialProperty(class<PhysicalMaterialPropertyBase> DesiredClass)
{
	if (PhysicalMaterialProperty != None && ClassIsChildOf(PhysicalMaterialProperty.Class, DesiredClass))
	{
		return PhysicalMaterialProperty;
	}
	if (Parent != None)
	{
		return Parent.GetPhysicalMaterialProperty(DesiredClass);
	}
	return None;
}

defaultproperties
{
	Friction=0.7
	Restitution=0.3
	Density=1.0
	LinearDamping=0.01
}
