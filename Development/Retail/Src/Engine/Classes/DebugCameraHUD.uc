class DebugCameraHUD extends HUD
	transient
	config(Game)
	notplaceable
	hidecategories(Navigation);

simulated event PostBeginPlay()
{
	super.PostBeginPlay();
}

event PostRender()
{
	local DebugCameraController DCC;
	local float XL, YL, Y;
	local string myText;
	local Vector CamLoc, ZeroVec;
	local Rotator CamRot;
	local TraceHitInfo HitInfo;
	local Actor HitActor;
	local Vector HitLoc, HitNormal;

	super.PostRender();
	DCC = DebugCameraController(self.PlayerOwner);
	if(DCC != none)
	{
		Canvas.SetDrawColor(0, 0, 255, 255);
		myText = "DebugCameraHUD";
		Canvas.Font = Class'Engine.Engine'.static.GetSmallFont();
		Canvas.StrLen(myText, XL, YL);
		Y = YL;
		YL += (float(2) * Y);
		Canvas.SetPos(4.0000000, YL);
		Canvas.DrawText(myText, true);
		Canvas.SetDrawColor(128, 128, 128, 255);
		CamLoc = DCC.PlayerCamera.CameraCache.POV.Location;
		CamRot = DCC.PlayerCamera.CameraCache.POV.Rotation;
		YL += Y;
		Canvas.SetPos(4.0000000, YL);
		Canvas.DrawText((("CamLoc:" $ string(CamLoc)) @ "CamRot:") $ string(CamRot));
		HitActor = Trace(HitLoc, HitNormal, ((Vector(CamRot) * float(5000)) * float(20)) + CamLoc, CamLoc, true, ZeroVec, HitInfo);
		if(HitActor != none)
		{
			YL += Y;
			Canvas.SetPos(4.0000000, YL);
			Canvas.DrawText((("HitLoc:" $ string(HitLoc)) @ "HitNorm:") $ string(HitNormal));
			YL += Y;
			Canvas.SetPos(4.0000000, YL);
			Canvas.DrawText(("HitActor: '" $ string(HitActor.Name)) $ "'");
			YL += Y;
			Canvas.SetPos(4.0000000, YL);
			if(HitInfo.Material != none)
			{
				Canvas.DrawText("HitMaterial:" $ string(HitInfo.Material.Name));
			}
			else
			{
				Canvas.DrawText("HitMaterial: NONE");
			}
			DrawDebugLine(HitLoc, HitLoc + (HitNormal * float(30)), 255, 255, 231);
		}
		else
		{
			YL += Y;
			Canvas.SetPos(4.0000000, YL);
			Canvas.DrawText("Not trace hit");
		}
	}
}

defaultproperties
{
	bHidden=false
}
