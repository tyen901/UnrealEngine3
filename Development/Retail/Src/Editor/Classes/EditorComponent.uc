class EditorComponent extends PrimitiveComponent
	native
	noexport;

var const bool bDrawGrid;
var const bool bDrawPivot;
var const bool bDrawBaseInfo;
var const bool bDrawWorldBox;
var const bool bDrawColoredOrigin;
var const bool bDrawKillZ;
var const color GridColorHi;
var const color GridColorLo;
var const float PerspectiveGridSize;
var const color PivotColor;
var const float PivotSize;
var const color BaseBoxColor;

defaultproperties
{
	bDrawGrid=true
	bDrawPivot=true
	bDrawBaseInfo=true
	bDrawWorldBox=true
	bDrawKillZ=true
	GridColorHi=(B=127,A=0)
	GridColorLo=(B=63,A=0)
	PerspectiveGridSize=262143.0
	PivotColor=(R=255,A=0)
	PivotSize=0.02
	BaseBoxColor=(G=255,A=0)
	DepthPriorityGroup=SDPG_UnrealEdBackground
}
