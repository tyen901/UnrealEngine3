class CylinderComponent extends PrimitiveComponent
	native
	noexport
	collapsecategories
	editinlinenew;

var() export const float CollisionHeight;
var() export const float CollisionRadius;
var() const Color CylinderColor;
var const bool bDrawBoundingBox;
var const bool bDrawNonColliding;

native final function SetCylinderSize(float NewRadius, float NewHeight);

defaultproperties
{
	CollisionHeight=22.0
	CollisionRadius=22.0
	CylinderColor=(R=223,G=149,B=157,A=255)
	bDrawBoundingBox=true
	HiddenGame=true
	bCastDynamicShadow=false
	BlockZeroExtent=true
	BlockNonZeroExtent=true
}
