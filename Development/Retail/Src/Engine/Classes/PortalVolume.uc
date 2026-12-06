class PortalVolume extends Volume
	native
	placeable
	hidecategories(Navigation, Object, Movement, Display, Advanced, Attachment, Collision, Volume);

var array<PortalTeleporter> Portals;

defaultproperties
{
	Begin Object Name=BrushComponent0
		CollideActors=false
		BlockNonZeroExtent=false
	End Object
	BrushComponent=BrushComponent0
	bCollideActors=false
	Components=(BrushComponent0)
	CollisionComponent=BrushComponent0
	SupportedEvents=(Class'Engine.SeqEvent_Touch')
}
