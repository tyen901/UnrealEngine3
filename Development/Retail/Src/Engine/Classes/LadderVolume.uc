class LadderVolume extends PhysicsVolume
	native
	placeable
	hidecategories(Navigation, Object, Movement, Display);

cpptext
{
#if WITH_EDITOR
	FVector FindTop(FVector Point);
	FVector FindCenter();
	virtual INT AddMyMarker(AActor* Scout);
#endif
}

var Rotator WallDir;
var Vector LookDir;
var Vector ClimbDir;
var const Ladder LadderList;
var() bool bNoPhysicalLadder;
var() bool bAutoPath;
var() bool bAllowLadderStrafing;
var Pawn PendingClimber;

simulated event PostBeginPlay()
{
	local Ladder L;
	local Ladder M;
	local Vector Dir;

	Super.PostBeginPlay();
	WallDir = Rotation;
	LookDir = vector(WallDir);
	if (!bAutoPath && LookDir.Z != 0.0)
	{
		ClimbDir = vect(0.0, 0.0, 1.0);
		L = LadderList;
		while (L != None)
		{
			M = LadderList;
			while (M != None)
			{
				if (M != L)
				{
					Dir = Normal((M.Location - L.Location));
					if ((Dir dot ClimbDir) < 0.0)
					{
						Dir *= -1.0;
					}
					ClimbDir += Dir;
				}
				M = M.LadderList;
			}
			L = L.LadderList;
		}
		ClimbDir = Normal(ClimbDir);
		if ((ClimbDir dot vect(0,0,1)) < 0.0)
		{
			ClimbDir *= -1.0;
		}
	}
}

function bool InUse(Pawn Ignored)
{
	local Pawn StillClimbing;

	foreach TouchingActors(class'Pawn', StillClimbing)
	{
		if (((StillClimbing != Ignored) && StillClimbing.bCollideActors) && StillClimbing.bBlockActors)
		{
			return true;
		}
	}
	if (PendingClimber != None)
	{
		if (((((PendingClimber.Controller == None) || (!PendingClimber.bCollideActors)) || (!PendingClimber.bBlockActors)) || (Ladder(PendingClimber.Controller.MoveTarget) == None)) || (Ladder(PendingClimber.Controller.MoveTarget).MyLadder != self))
		{
			PendingClimber = None;
		}
	}
	return (PendingClimber != None) && (PendingClimber != Ignored);
}

simulated event PawnEnteredVolume(Pawn P)
{
	local Rotator PawnRot;

	Super.PawnEnteredVolume(P);
	if (!P.CanGrabLadder())
	{
		return;
	}
	PawnRot = P.Rotation;
	PawnRot.Pitch = 0;
	if (((vector(PawnRot) dot LookDir) > 0.9) || ((AIController(P.Controller) != None) && (Ladder(P.Controller.MoveTarget) != None)))
	{
		P.ClimbLadder(self);
	}
	else if ((!P.bDeleteMe) && (P.Controller != None))
	{
		Spawn(class'PotentialClimbWatcher', P);
	}
}

simulated event PawnLeavingVolume(Pawn P)
{
	local Controller C;

	if (P.OnLadder != self)
	{
		return;
	}
	Super.PawnLeavingVolume(P);
	P.OnLadder = None;
	P.EndClimbLadder(self);
	if (P == PendingClimber)
	{
		PendingClimber = None;
	}
	if (!InUse(P))
	{
		foreach WorldInfo.AllControllers(class'Controller', C)
		{
			if ((C.bPreparingMove && (Ladder(C.MoveTarget) != None)) && (Ladder(C.MoveTarget).MyLadder == self))
			{
				C.bPreparingMove = false;
				PendingClimber = C.Pawn;
				return;
			}
		}
	}
}

simulated event PhysicsChangedFor(Actor Other)
{
	if (((((Other.Physics == PHYS_Falling) || (Other.Physics == PHYS_Ladder)) || Other.bDeleteMe) || (Pawn(Other) == None)) || (Pawn(Other).Controller == None))
	{
		return;
	}
	Spawn(class'PotentialClimbWatcher', Other);
}

defaultproperties
{
	Begin Object Class=ArrowComponent Name=Arrow
		ArrowColor=(B=150,G=100,R=150,A=255)
		ArrowSize=5
	End Object

	ClimbDir=(X=0,Y=0,Z=1)
	bAutoPath=True
	bAllowLadderStrafing=True
	BrushComponent=BrushComponent0
	Components(0)=BrushComponent0
	Components(1)=Arrow
	RemoteRole=ROLE_SimulatedProxy
	CollisionComponent=BrushComponent0
}
