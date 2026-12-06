class GeomModifier_Extrude extends GeomModifier_Edit
	native
	hidecategories(Object, GeomModifier);

var(Settings) int Length;
var(Settings) int Segments;

defaultproperties
{
	Length=16
	Segments=1
	Description="Extrude"
}
