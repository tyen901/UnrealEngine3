class TriggerStreamingLevel extends Trigger;

struct LevelStreamingData
{
	var() bool bShouldBeLoaded;
	var() bool bShouldBeVisible;
	var() bool bShouldBlockOnLoad;
	var() LevelStreaming Level;
};

var() editinline array<LevelStreamingData> Levels;

event Touch(Actor Other, PrimitiveComponent OtherComp, vector HitLocation, vector HitNormal)
{
	local int Index;
	local PlayerController PlayerCon;

	Super.Touch(Other, OtherComp, HitLocation, HitNormal);
	for (Index = 0; Index < Levels.Length; Index++)
	{
		foreach WorldInfo.AllControllers(class'PlayerController', PlayerCon)
		{
			Levels[Index].Level.bShouldBlockOnLoad = Levels[Index].bShouldBlockOnLoad;
			PlayerCon.LevelStreamingStatusChanged(Levels[Index].Level, Levels[Index].bShouldBeLoaded,
				Levels[Index].bShouldBeVisible, Levels[Index].bShouldBlockOnLoad);
		}
	}
}
