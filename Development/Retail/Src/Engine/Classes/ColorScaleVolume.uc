class ColorScaleVolume extends Volume
	placeable
	hidecategories(Navigation, Object, Movement, Display, Collision, Brush, Attachment, Volume);

var() Vector ColorScale;
var() float InterpTime;

event Touch(Actor Other, PrimitiveComponent OtherComp, Vector HitLocation, Vector HitNormal)
{
	local Pawn P;
	local PlayerController PC;

	super(Actor).Touch(Other, OtherComp, HitLocation, HitNormal);
	P = Pawn(Other);
	if(P != none)
	{
		PC = PlayerController(P.Controller);
		if((PC != none) && PC.PlayerCamera != none)
		{
			PC.PlayerCamera.SetDesiredColorScale(ColorScale, InterpTime);
		}
	}
}

event UnTouch(Actor Other)
{
	local Pawn P;
	local PlayerController PC;
	local Vector DesiredColorScale;
	local float DesiredInterpTime;
	local int Idx;
	local ColorScaleVolume CSV;

	super(Actor).UnTouch(Other);
	P = Pawn(Other);
	if(P != none)
	{
		PC = PlayerController(P.Controller);
		if((PC != none) && PC.PlayerCamera != none)
		{
			DesiredColorScale = WorldInfo.DefaultColorScale;
			DesiredInterpTime = 1.0000000;
			Idx = P.Touching.Length;
			while(Idx >= 0)
			{
				CSV = ColorScaleVolume(P.Touching[Idx]);
				if((CSV != none) && CSV != self)
				{
					DesiredColorScale = CSV.ColorScale;
					DesiredInterpTime = CSV.InterpTime;
					break;
				}
				Idx--;
			}
			PC.PlayerCamera.SetDesiredColorScale(DesiredColorScale, DesiredInterpTime);
		}
	}
}

defaultproperties
{
	Begin Object Name=BrushComponent0
	End Object
	ColorScale=(X=1.0,Y=1.0,Z=1.0)
	InterpTime=1.0
	BrushComponent=BrushComponent0
	Components=(BrushComponent0)
	CollisionComponent=BrushComponent0
}
