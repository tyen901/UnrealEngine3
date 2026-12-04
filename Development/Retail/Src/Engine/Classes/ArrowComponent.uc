class ArrowComponent extends PrimitiveComponent
	native
	noexport
	collapsecategories
	hidecategories(Object)
	editinlinenew;

var() Color ArrowColor;
var() float ArrowSize;

defaultproperties
{
	ArrowColor=(R=255,G=0,B=0,A=255)
	ArrowSize=1
	HiddenGame=true
	AlwaysLoadOnClient=false
	AlwaysLoadOnServer=false
}
