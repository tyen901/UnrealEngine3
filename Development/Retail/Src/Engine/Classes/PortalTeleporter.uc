class PortalTeleporter extends SceneCapturePortalActor
	native
	abstract
	notplaceable
	hidecategories(Navigation);

var() PortalTeleporter SisterPortal;
var() int TextureResolutionX, TextureResolutionY;
var PortalMarker MyMarker;
var() bool bMovablePortal;
var bool bAlwaysTeleportNonPawns, bCanTeleportVehicles;

native final function bool TransformActor(Actor A);
native final function Vector TransformVectorDir(Vector V);
native final function Vector TransformHitLocation(Vector HitLocation);
native final function TextureRenderTarget2D CreatePortalTexture();

simulated function bool StopsProjectile(Projectile P)
{
	return !TransformActor(P);
}

defaultproperties
{
	Begin Object Name=StaticMeshComponent2
		HiddenGame=false
		CollideActors=true
	End Object
	CollisionComponent=StaticMeshComponent2
	bCollideActors=true
	bBlockActors=true
	bWorldGeometry=true
	bMovable=false
	bAlwaysTeleportNonPawns=true
	TextureResolutionX=256
	TextureResolutionY=256
}
