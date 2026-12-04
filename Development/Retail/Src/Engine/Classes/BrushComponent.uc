class BrushComponent extends PrimitiveComponent
	native
	noexport
	collapsecategories
	dependson(KMeshProps)
	editinlinenew;

struct KCachedConvexData_Mirror
{
	var array<int> CachedConvexElements;
};

var const Model Brush;
var KMeshProps.KAggregateGeom BrushAggGeom;
var native private const transient noimport pointer BrushPhysDesc;
var native private const transient noimport KCachedConvexData_Mirror CachedPhysBrushData;
var private const int CachedPhysBrushDataVersion;

defaultproperties
{
	HiddenGame=True
	bUseAsOccluder=True
	AlwaysLoadOnClient=False
	AlwaysLoadOnServer=False
}
