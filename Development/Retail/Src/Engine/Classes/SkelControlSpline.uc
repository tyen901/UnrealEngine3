class SkelControlSpline extends SkelControlBase
	native
	hidecategories(Object);

enum ESplineControlRotMode
{
	SCR_NoChange,
	SCR_AlongSpline,
	SCR_Interpolate
};

var(Spline) int SplineLength;
var(Spline) Object.EAxis SplineBoneAxis;
var(Spline) SkelControlSpline.ESplineControlRotMode BoneRotMode;
var(Spline) bool bInvertSplineBoneAxis;
var(Spline) float EndSplineTension;
var(Spline) float StartSplineTension;

defaultproperties
{
	SplineLength=2
	SplineBoneAxis=AXIS_X
	EndSplineTension=10.0000000
	StartSplineTension=10.0000000
}
