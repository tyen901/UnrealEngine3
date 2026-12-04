class ModelComponent extends PrimitiveComponent
	native
	noexport;

var transient native const noexport Object Model;
var transient native const noexport int ZoneIndex;
var transient native const noexport int ComponentIndex;
var transient native const noexport array<Pointer> Nodes;
var transient native const noexport array<Pointer> Edges;
var transient native const noexport array<Pointer> Elements;

defaultproperties
{
	bUseAsOccluder=true
	bAcceptsDecals=true
	CastShadow=true
	bAcceptsLights=true
	LightingChannels=(bInitialized=true,BSP=true)
	bUsePrecomputedShadows=true
	bCullModulatedShadowOnBackfaces=true
}
