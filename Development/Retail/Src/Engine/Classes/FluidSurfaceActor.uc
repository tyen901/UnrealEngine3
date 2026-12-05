class FluidSurfaceActor extends Actor
	native(Fluid)
	placeable;

var() const editinline FluidSurfaceComponent Fluid;

defaultproperties
{
	Begin Object Class=FluidSurfaceComponent Name=NewFluidComponent
	End Object
	Fluid=NewFluidComponent
	Components(0)=NewFluidComponent
	bMovable=false
}
