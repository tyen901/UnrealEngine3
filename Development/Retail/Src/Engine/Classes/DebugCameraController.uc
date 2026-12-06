class DebugCameraController extends PlayerController
	config(Game)
	notplaceable
	hidecategories(Navigation);

var PlayerController OryginalControllerRef;
var Player OryginalPlayer;
var bool bIsFrozenRendering;
var export editinline DrawFrustumComponent DrawFrustum;

simulated event PostBeginPlay()
{
	super.PostBeginPlay();
	if(myHUD != none)
	{
		myHUD.Destroy();
	}
	myHUD = Spawn(Class'Engine.DebugCameraHUD', self);
}

function OnActivate(PlayerController PC)
{
	if(self.DrawFrustum == none)
	{
		self.DrawFrustum = new (PC.PlayerCamera) Class'Engine.DrawFrustumComponent';
	}
	self.DrawFrustum.SetHidden(false);
	PC.SetHidden(false);
	PC.PlayerCamera.SetHidden(false);
	self.DrawFrustum.FrustumAngle = PC.PlayerCamera.CameraCache.POV.FOV;
	self.DrawFrustum.SetAbsolute(true, true, false);
	self.DrawFrustum.SetTranslation(PC.PlayerCamera.CameraCache.POV.Location);
	self.DrawFrustum.SetRotation(PC.PlayerCamera.CameraCache.POV.Rotation);
	PC.PlayerCamera.AttachComponent(self.DrawFrustum);
	ConsoleCommand("show camfrustums");
}

function OnDeactivate(PlayerController PC)
{
	self.DrawFrustum.SetHidden(true);
	ConsoleCommand("show camfrustums");
	PC.PlayerCamera.DetachComponent(self.DrawFrustum);
	PC.SetHidden(true);
	PC.PlayerCamera.SetHidden(true);
}

exec function SetFreezeRendering()
{
	ConsoleCommand("FreezeRendering");
	bIsFrozenRendering = bIsFrozenRendering!;
}

exec function MoreSpeed()
{
	self.bRun = 2;
}

exec function NormalSpeed()
{
	self.bRun = 0;
}

function DisableDebugCamera()
{
	if(OryginalControllerRef != none)
	{
		if(bIsFrozenRendering == true)
		{
			ConsoleCommand("FreezeRendering");
			bIsFrozenRendering = false;
		}
		if(OryginalPlayer != none)
		{
			self.OnDeactivate(OryginalControllerRef);
			OryginalPlayer.SwitchController(OryginalControllerRef);
			OryginalControllerRef = none;
		}
	}
}

defaultproperties
{
	InputClass=Class'Engine.DebugCameraInput'
	begin object name="CollisionCylinder"
	end object
	CylinderComponent=CollisionCylinder
	bHidden=false
	bHiddenEd=false
	begin object name="Sprite"
	end object
	Components(0)=Sprite
	Components(1)=CollisionCylinder
	CollisionComponent=CollisionCylinder
}
