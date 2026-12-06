class KAssetSpawnable extends KAsset
	notplaceable
	hidecategories(Navigation);

defaultproperties
{
	begin object name="MyLightEnvironment"
	end object
	LightEnvironment=MyLightEnvironment
	begin object name="KAssetSkelMeshComponent"
		LightEnvironment=DynamicLightEnvironmentComponent'Engine.Default__KAssetSpawnable.MyLightEnvironment'
	end object
	SkeletalMeshComponent=KAssetSkelMeshComponent
	bNoDelete=false
	Components(0)=MyLightEnvironment
	Components(1)=KAssetSkelMeshComponent
	CollisionComponent=KAssetSkelMeshComponent
}
