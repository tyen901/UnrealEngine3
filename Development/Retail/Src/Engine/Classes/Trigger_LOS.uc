class Trigger_LOS extends Trigger
	placeable
	hidecategories(Navigation);

simulated event Tick(float DeltaTime)
{
	local array<SequenceEvent> losEvents;
	local SeqEvent_LOS Evt;
	local PlayerController Player;
	local int Idx;
	local Vector cameraLoc;
	local Rotator cameraRot;
	local float cameraDist;

	if(FindEventsOfClass(Class'Engine.SeqEvent_LOS', losEvents))
	{
		foreach WorldInfo.AllControllers(Class'Engine.PlayerController', Player)
		{
			if(Player.Pawn != none)
			{
				Player.GetPlayerViewPoint(cameraLoc, cameraRot);
				cameraDist = PointDistToLine(Location, Vector(cameraRot), cameraLoc);
				Idx = 0;
				J0x89:
				if(Idx < losEvents.Length)
				{
					Evt = SeqEvent_LOS(losEvents[Idx]);
					if((((cameraDist <= Evt.ScreenCenterDistance) && VSize(Player.Pawn.Location - Location) <= Evt.TriggerDistance) && (Normal(Location - cameraLoc) Dot Vector(cameraRot)) > 0.0000000) && Evt.bCheckForObstructions! || Player.LineOfSightTo(self, cameraLoc))
					{
						losEvents[Idx].CheckActivate(self, Player.Pawn, false);
					}
					Idx++;
					goto J0x89;
				}
			}
		}
	}
}

defaultproperties
{
	begin object name="CollisionCylinder"
	end object
	CylinderComponent=CollisionCylinder
	begin object name="Sprite"
	end object
	Components(0)=Sprite
	Components(1)=CollisionCylinder
	CollisionComponent=CollisionCylinder
	SupportedEvents(0)=Class'Engine.SeqEvent_LOS'
}
