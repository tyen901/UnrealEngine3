class DecalManager extends Actor
	native(Decal)
	config(Game)
	hidecategories(Navigation);

struct native ActiveDecalInfo
{
	var export editinline DecalComponent Decal;
	var float LifetimeRemaining;

	structdefaultproperties
	{
		Decal=None
		LifetimeRemaining=0.0
	}
};

var protected export editinline DecalComponent DecalTemplate;
var export editinline array<DecalComponent> PoolDecals;
var globalconfig int MaxActiveDecals;
var globalconfig bool bLogPoolOverflow;
var globalconfig bool bLogPoolOverflowList;
var globalconfig float DecalLifeSpan;
var array<ActiveDecalInfo> ActiveDecals;

cpptext
{
	virtual void TickSpecial(FLOAT DeltaTime);
}

native static final function bool AreDynamicDecalsEnabled();

event DecalFinished(DecalComponent Decal)
{
	Decal.ResetToDefaults();
	PoolDecals[PoolDecals.Length] = Decal;
}

function bool CanSpawnDecals()
{
	return AreDynamicDecalsEnabled();
}

function ResetPool()
{
	local int Idx;

	for (Idx = 0; Idx < ActiveDecals.Length; Idx++)
	{
		ActiveDecals[Idx].LifetimeRemaining = 0.0;
	}
}

function DecalComponent SpawnDecal(
	MaterialInterface DecalMaterial,
	Vector DecalLocation,
	Rotator DecalOrientation,
	float Width,
	float Height,
	float Thickness,
	bool bNoClip,
	optional float DecalRotation = (FRand() * 360.0),
	optional PrimitiveComponent HitComponent,
	optional bool bProjectOnTerrain = true,
	optional bool bProjectOnSkeletalMeshes,
	optional name HitBone,
	optional int HitNodeIndex = INDEX_NONE,
	optional int HitLevelIndex = INDEX_NONE,
	optional float InDecalLifeSpan = DecalLifeSpan)
{
	local int I;
	local DecalComponent Result;
	local ActiveDecalInfo DecalInfo;

	if (!CanSpawnDecals())
	{
		return None;
	}

	while (PoolDecals.Length > 0)
	{
		I = PoolDecals.Length - 1;
		Result = PoolDecals[I];
		PoolDecals.Remove(I, 1);
		if (Result != None && !Result.IsPendingKill())
		{
			break;
		}
		Result = None;
	}

	if (Result == None)
	{
		if (MaxActiveDecals > 0 && ActiveDecals.Length >= MaxActiveDecals)
		{
			Result = ActiveDecals[0].Decal;
			Result.ResetToDefaults();
			ActiveDecals.Remove(0, 1);
		}
		else
		{
			Result = new(self) DecalTemplate.Class(DecalTemplate);
		}
	}

	Result.Location = DecalLocation;
	Result.Orientation = DecalOrientation;
	Result.DecalRotation = DecalRotation;
	Result.Width = Width;
	Result.Height = Height;
	Result.FarPlane = Thickness * 0.5;
	Result.NearPlane = -Result.FarPlane;
	Result.bNoClip = bNoClip;
	Result.HitComponent = HitComponent;
	Result.HitBone = HitBone;
	Result.HitNodeIndex = HitNodeIndex;
	Result.HitLevelIndex = HitLevelIndex;
	Result.DecalMaterial = DecalMaterial;
	Result.bProjectOnTerrain = bProjectOnTerrain;
	Result.bProjectOnSkeletalMeshes = bProjectOnSkeletalMeshes;
	AttachComponent(Result);

	DecalInfo.Decal = Result;
	DecalInfo.LifetimeRemaining = InDecalLifeSpan;
	ActiveDecals.AddItem(DecalInfo);

	return Result;
}

defaultproperties
{
	Begin Object Class=DecalComponent Name=BaseDecal
	End Object
	DecalTemplate=BaseDecal
	MaxActiveDecals=100
	DecalLifeSpan=30.0
	TickGroup=TG_DuringAsyncWork
}
