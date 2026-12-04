class DynamicSMActor_Spawnable extends DynamicSMActor
	notplaceable
	hidecategories(Navigation);



defaultproperties
{
	Begin Object Name=StaticMeshComponent0
		LightEnvironment=MyLightEnvironment
	End Object

	StaticMeshComponent=StaticMeshComponent0
	LightEnvironment=MyLightEnvironment
	bCollideActors=True
	bBlockActors=True
	Components(0)=MyLightEnvironment
	Components(1)=StaticMeshComponent0
	CollisionComponent=StaticMeshComponent0
}
