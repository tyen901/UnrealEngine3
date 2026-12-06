class CheatManager extends Object within PlayerController
	native;

exec function ListDynamicActors();

exec function FreezeFrame(float delay);

exec function WriteToLog(string Param);

exec function KillViewedActor();

exec function Teleport();

exec function BugItGo(coerce float X, coerce float Y, coerce float Z, coerce int Pitch, coerce int Yaw, coerce int Roll);

function BugItGoString(string TheLocation, string TheRotation);

function BugItWorker(Vector TheLocation, Rotator TheRotation);

exec function BugIt(optional string ScreenShotDescription);

private native final function Vector GetFVectorFromString(string InStr);

private native final function Rotator GetFRotatorFromString(string InStr);

exec function ChangeSize(float F);

exec function EndPath();

exec function Amphibious();

exec function Fly();

exec function Walk();

exec function Ghost();

exec function AllAmmo();

exec function God();

exec function AffectedByHitEffects();

exec function SloMo(float T);

exec function SetJumpZ(float F);

exec function SetGravity(float F);

exec function SetSpeed(float F);

exec function KillAll(Class<Actor> aClass);

function KillAllPawns(Class<Pawn> aClass);

exec function KillPawns();

exec function Avatar(name ClassName);

exec function Summon(string ClassName);

exec function Weapon GiveWeapon(string WeaponClassStr);

exec function PlayersOnly();

exec function RememberSpot();

exec function ViewSelf(optional bool bQuiet);

exec function ViewPlayer(string S);

exec function ViewActor(name actorName);

exec function ViewFlag();

exec function ViewBot();

exec function ViewClass(Class<Actor> aClass);

exec function Loaded();

exec function AllWeapons();

function SetLevelStreamingStatus(name PackageName, bool bShouldBeLoaded, bool bShouldBeVisible);

exec function StreamLevelIn(name PackageName);

exec function OnlyLoadLevel(name PackageName);

exec function StreamLevelOut(name PackageName);

exec function ToggleDebugCamera();

exec function TestLevel();
