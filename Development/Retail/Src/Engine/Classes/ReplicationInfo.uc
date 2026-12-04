class ReplicationInfo extends Info
	native(ReplicationInfo)
	abstract;

cpptext
{
	INT* GetOptimizedRepList(BYTE* Recent, FPropertyRetirement* Retire, INT* Ptr, UPackageMap* Map, UActorChannel* Channel);
}

defaultproperties
{
	bAlwaysRelevant=True
	Components.Remove(Sprite)
	RemoteRole=ROLE_SimulatedProxy
}
