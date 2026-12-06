class GeomModifier_Lathe extends GeomModifier_Edit
	native
	hidecategories(Object, GeomModifier);

var(Settings) int TotalSegments;
var(Settings) int Segments;
var(Settings) Object.EAxis Axis;

defaultproperties
{
	TotalSegments=16
	Segments=4
	Axis=AXIS_Z
	Description="Lathe"
}
