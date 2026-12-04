class UIMeshWidget extends UIObject
	native(UserInterface)
	placeable
	hidecategories(Object,UIRoot);

var(UIMeshWidget) const export editinline StaticMeshComponent Mesh;

defaultproperties
{
	Begin Object Class=StaticMeshComponent Name=WidgetMesh
	End Object
	Mesh=WidgetMesh

	Begin Object Name=WidgetEventComponent
	End Object
	EventProvider=WidgetEventComponent

	bSupportsPrimaryStyle=false
	bDebugShowBounds=true
	DebugBoundsColor=(R=128,G=0,B=64,A=255)
	bSupports3DPrimitives=true
}
