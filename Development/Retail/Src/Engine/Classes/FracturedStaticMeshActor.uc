class FracturedStaticMeshActor extends Actor
	native
	placeable
	dependson(FracturedStaticMeshComponent)
	hidecategories(Navigation);

var() const editconst export editinline FracturedStaticMeshComponent FracturedStaticMeshComponent;
var array<int> ChunkHealth;

native function FracturedStaticMeshPart SpawnPart(int ChunkIndex, Vector InitialVel, Vector InitialAngVel);

native function FracturedStaticMeshPart SpawnPartMulti(array<int> ChunkIndices, Vector InitialVel, Vector InitialAngVel);

native function RecreatePhysState();

event PostBeginPlay()
{
	super.PostBeginPlay();
	ResetHealth();
}

event ResetHealth()
{
	local int I;
	local FracturedStaticMesh FracMesh;
	local Box ChunkBox;
	local Vector Extent;
	local float MaxArea;

	FracMesh = FracturedStaticMesh(FracturedStaticMeshComponent.StaticMesh);
	ChunkHealth.Length = FracturedStaticMeshComponent.GetNumFragments();
	I = 0;
	while(I < ChunkHealth.Length)
	{
		if(FracturedStaticMeshComponent.IsFragmentVisible(I))
		{
			ChunkBox = FracturedStaticMeshComponent.GetFragmentBox(I);
			Extent = ChunkBox.Max - ChunkBox.Min;
			MaxArea = Extent.X * Extent.Y;
			MaxArea = float(Max(int(MaxArea), int(Extent.X * Extent.Z)));
			MaxArea = float(Max(int(MaxArea), int(Extent.Y * Extent.Z)));
			ChunkHealth[I] = int((FracMesh.FragmentHealthScale * MaxArea) * 0.0010000);
		}
		I++;
	}
}

function array<byte> BreakOffIsolatedIslands(array<byte> FragmentVis, array<int> IgnoreFrags, Vector ChunkDir, array<FracturedStaticMeshPart> DisableCollWithPart)
{
	local FracturedStaticMeshPart BigPart;
	local array<FracturedStaticMeshComponent.FragmentGroup> FragGroups;
	local FracturedStaticMeshComponent.FragmentGroup FragGroup;
	local FracturedStaticMesh FracMesh;
	local Vector ChunkAngVel;
	local int I, GroupIdx, FragIndex;

	FracMesh = FracturedStaticMesh(FracturedStaticMeshComponent.StaticMesh);
	FragGroups = FracturedStaticMeshComponent.GetFragmentGroups(IgnoreFrags, FracMesh.MinConnectionSupportArea);
	GroupIdx = 0;
	while(GroupIdx < FragGroups.Length)
	{
		FragGroup = FragGroups[GroupIdx];
		if(!FragGroup.bGroupIsRooted || (int(Physics) == int(10)) && GroupIdx > 0)
		{
			ChunkAngVel = (0.2500000 * VRand()) * FracMesh.ChunkAngVel;
			ChunkAngVel.Z *= 0.5000000;
			BigPart = SpawnPartMulti(FragGroup.FragmentIndices, (ChunkDir * FracMesh.ChunkLinVel) + Velocity, ChunkAngVel);
			I = 0;
			while(I < DisableCollWithPart.Length)
			{
				BigPart.FracturedStaticMeshComponent.DisableRBCollisionWithSMC(DisableCollWithPart[I].FracturedStaticMeshComponent, true);
				I++;
			}
			BigPart.FracturedStaticMeshComponent.DisableRBCollisionWithSMC(FracturedStaticMeshComponent, true);
			I = 0;
			while(I < FragGroup.FragmentIndices.Length)
			{
				FragIndex = FragGroup.FragmentIndices[I];
				FragmentVis[FragIndex] = 0;
				I++;
			}
			if(FracMesh.bCompositeChunksExplodeOnImpact && FragGroup.FragmentIndices.Length > 1)
			{
				BigPart.FracturedStaticMeshComponent.SetNotifyRigidBodyCollision(true);
				BigPart.FracturedStaticMeshComponent.ScriptRigidBodyCollisionThreshold = 0.1000000;
			}
		}
		GroupIdx++;
	}
	return FragmentVis;
}

event TakeDamage(int Damage, Controller EventInstigator, Vector HitLocation, Vector Momentum, Class<DamageType> DamageType, optional TraceHitInfo HitInfo, optional Actor DamageCauser)
{
	local array<byte> FragmentVis;
	local Vector ChunkDir, ChunkMiddle, LocalEffectPos;
	local FracturedStaticMesh FracMesh;
	local FracturedStaticMeshPart FracPart;
	local array<FracturedStaticMeshPart> NoCollParts;
	local int I, TotalVisible;
	local array<int> IgnoreFrags;
	local Box ChunkBox;
	local Rotator LocalEffectRot;

	super.TakeDamage(Damage, EventInstigator, HitLocation, Momentum, DamageType, HitInfo, DamageCauser);
	if(((!DamageType.default.bCausesFracture || HitInfo.Item == FracturedStaticMeshComponent.GetCoreFragmentIndex()) || !FracturedStaticMeshComponent.IsFragmentVisible(HitInfo.Item)) || !FracturedStaticMeshComponent.IsFragmentDestroyable(HitInfo.Item))
	{
		return;
	}
	ChunkHealth[HitInfo.Item] -= int(1.0000000);
	if(ChunkHealth[HitInfo.Item] <= 0)
	{
		FracMesh = FracturedStaticMesh(FracturedStaticMeshComponent.StaticMesh);
		FragmentVis = FracturedStaticMeshComponent.GetVisibleFragments();
		if(int(Physics) == int(10))
		{
			I = 0;
			while(I < FragmentVis.Length)
			{
				if(int(FragmentVis[I]) != int(0))
				{
					TotalVisible++;
				}
				I++;
			}
			if(TotalVisible == 1)
			{
				return;
			}
		}
		FragmentVis[HitInfo.Item] = 0;
		ChunkDir = FracturedStaticMeshComponent.GetFragmentAverageExteriorNormal(HitInfo.Item);
		if((VSize(ChunkDir) < 0.0100000) || (Momentum Dot ChunkDir) > -0.2000000)
		{
			ChunkDir + Normal(Momentum);
		}
		ChunkDir.Z = float(Max(int(ChunkDir.Z), 0));
		ChunkDir.Z /= FracMesh.ChunkLinHorizontalScale;
		ChunkDir = Normal(ChunkDir);
		FracPart = SpawnPart(HitInfo.Item, (ChunkDir * FracMesh.ChunkLinVel) + Velocity, VRand() * FracMesh.ChunkAngVel);
		FracPart.FracturedStaticMeshComponent.DisableRBCollisionWithSMC(FracturedStaticMeshComponent, true);
		if(FracMesh.FragmentDestroyEffect != none)
		{
			ChunkBox = FracturedStaticMeshComponent.GetFragmentBox(HitInfo.Item);
			ChunkMiddle = 0.5000000 * (ChunkBox.Min + ChunkBox.Max);
			LocalEffectPos = InverseTransformVector(FracturedStaticMeshComponent.LocalToWorld, ChunkMiddle);
			LocalEffectRot = Rotator(InverseTransformNormal(FracturedStaticMeshComponent.LocalToWorld, ChunkDir));
			FracPart.ParticleComponent.SetTranslation(LocalEffectPos);
			FracPart.ParticleComponent.SetRotation(LocalEffectRot);
			FracPart.ParticleComponent.SetScale(FracMesh.FragmentDestroyEffectScale);
			FracPart.ParticleComponent.SetTemplate(FracMesh.FragmentDestroyEffect);
			FracPart.AttachComponent(FracPart.ParticleComponent);
		}
		if((FracturedStaticMeshComponent.GetCoreFragmentIndex() == -1) && !FracMesh.bFixIsolatedChunks)
		{
			IgnoreFrags[0] = HitInfo.Item;
			NoCollParts[0] = FracPart;
			FragmentVis = BreakOffIsolatedIslands(FragmentVis, IgnoreFrags, ChunkDir, NoCollParts);
		}
		FracturedStaticMeshComponent.SetVisibleFragments(FragmentVis);
		if(int(Physics) == int(10))
		{
			RecreatePhysState();
		}
		TriggerEventClass(Class'Engine.SeqEvent_Death', none);
	}
}

event Explode()
{
	local array<byte> FragmentVis;
	local int I;
	local Vector SpawnDir;
	local FracturedStaticMesh FracMesh;
	local FracturedStaticMeshPart FracPart;

	FracMesh = FracturedStaticMesh(FracturedStaticMeshComponent.StaticMesh);
	FragmentVis = FracturedStaticMeshComponent.GetVisibleFragments();
	I = 0;
	while(I < FragmentVis.Length)
	{
		if((int(FragmentVis[I]) != int(0)) && I != FracturedStaticMeshComponent.GetCoreFragmentIndex())
		{
			SpawnDir = FracturedStaticMeshComponent.GetFragmentAverageExteriorNormal(I);
			FracPart = SpawnPart(I, ((0.5000000 * SpawnDir) * FracMesh.ChunkLinVel) + Velocity, (0.5000000 * VRand()) * FracMesh.ChunkAngVel);
			FracPart.FracturedStaticMeshComponent.SetRBChannel(7);
			FragmentVis[I] = 0;
		}
		I++;
	}
	if(int(Physics) == int(10))
	{
		Destroy();
	}
	else
	{
		FracturedStaticMeshComponent.SetVisibleFragments(FragmentVis);
	}
}

event BreakOffPartsInRadius(Vector Origin, float Radius, float RBStrength)
{
	local int I;
	local array<byte> FragmentVis;
	local array<int> IgnoreFrags;
	local array<FracturedStaticMeshPart> NoCollParts;
	local Vector PartVel, FracCenter, ToFracCenter, ApproxExploDir;
	local FracturedStaticMesh FracMesh;
	local FracturedStaticMeshPart FracPart;
	local Box FracBox;
	local float ChunkDist, VelScale;

	FracMesh = FracturedStaticMesh(FracturedStaticMeshComponent.StaticMesh);
	FragmentVis = FracturedStaticMeshComponent.GetVisibleFragments();
	I = 0;
	while(I < FragmentVis.Length)
	{
		if((int(FragmentVis[I]) != int(0)) && I != FracturedStaticMeshComponent.GetCoreFragmentIndex())
		{
			FracBox = FracturedStaticMeshComponent.GetFragmentBox(I);
			FracCenter = 0.5000000 * (FracBox.Max + FracBox.Min);
			ToFracCenter = FracCenter - Origin;
			ChunkDist = VSize(ToFracCenter);
			if(ChunkDist < Radius)
			{
				VelScale = 1.0000000 - (ChunkDist / Radius);
				PartVel = (ToFracCenter / ChunkDist) * ((RBStrength * VelScale) * FracMesh.ExplosionVelScale);
				FracPart = SpawnPart(I, PartVel, VRand() * FracMesh.ChunkAngVel);
				FracPart.FracturedStaticMeshComponent.DisableRBCollisionWithSMC(FracturedStaticMeshComponent, true);
				FracPart.FracturedStaticMeshComponent.SetRBChannel(7);
				NoCollParts[NoCollParts.Length] = FracPart;
				IgnoreFrags[IgnoreFrags.Length] = I;
				FragmentVis[I] = 0;
			}
		}
		I++;
	}
	if(FracturedStaticMeshComponent.GetCoreFragmentIndex() == -1)
	{
		ApproxExploDir = Normal(FracturedStaticMeshComponent.Bounds.Origin - Origin);
		FragmentVis = BreakOffIsolatedIslands(FragmentVis, IgnoreFrags, ApproxExploDir, NoCollParts);
	}
	FracturedStaticMeshComponent.SetVisibleFragments(FragmentVis);
	if(int(Physics) == int(10))
	{
		RecreatePhysState();
	}
}

defaultproperties
{
	Begin Object Class=Engine.FracturedStaticMeshComponent Name=FracturedStaticMeshComponent0
		WireframeColor=(B=255,G=128,R=0,A=255)
		bAllowApproximateOcclusion=true
		bAcceptsDecals=false
		bForceDirectLightMap=true
		bCastDynamicShadow=false
	End Object
	FracturedStaticMeshComponent=FracturedStaticMeshComponent0
	bNoDelete=true
	bWorldGeometry=true
	bRouteBeginPlayEvenIfStatic=false
	bGameRelevant=true
	bMovable=false
	bCollideActors=true
	bBlockActors=true
	bEdShouldSnap=true
	Components=(FracturedStaticMeshComponent0)
	CollisionComponent=FracturedStaticMeshComponent0
	SupportedEvents=(Class'Engine.SeqEvent_Touch',Class'Engine.SeqEvent_Destroyed',Class'Engine.SeqEvent_TakeDamage',Class'Engine.SeqEvent_Death')
}
