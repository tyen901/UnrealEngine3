class SkeletalMeshActorMAT extends SkeletalMeshActor
	native(Anim)
	placeable;

var transient array<AnimNodeSlot> SlotNodes;

native function MAT_BeginAnimControl(array<AnimSet> InAnimSets);
native function MAT_SetAnimPosition(name SlotName, int ChannelIndex, name InAnimSeqName,
	float InPosition, bool bFireNotifies, bool bLooping);
native function MAT_SetAnimWeights(array<AnimSlotInfo> SlotInfos);
native function MAT_FinishAnimControl();
native function MAT_SetMorphWeight(name MorphNodeName, float MorphWeight);
native function MAT_SetSkelControlScale(name SkelControlName, float Scale);

simulated event BeginAnimControl(array<AnimSet> InAnimSets)
{
	MAT_BeginAnimControl(InAnimSets);
}

simulated event SetAnimPosition(name SlotName, int ChannelIndex, name InAnimSeqName,
	float InPosition, bool bFireNotifies, bool bLooping)
{
	MAT_SetAnimPosition(SlotName, ChannelIndex, InAnimSeqName, InPosition, bFireNotifies, bLooping);
}

simulated event SetAnimWeights(array<AnimSlotInfo> SlotInfos)
{
	MAT_SetAnimWeights(SlotInfos);
}

simulated event FinishAnimControl()
{
	MAT_FinishAnimControl();
}

event SetMorphWeight(name MorphNodeName, float MorphWeight)
{
	MAT_SetMorphWeight(MorphNodeName, MorphWeight);
}

event SetSkelControlScale(name SkelControlName, float Scale)
{
	MAT_SetSkelControlScale(SkelControlName, Scale);
}

defaultproperties
{
	Begin Object Name=SkeletalMeshComponent0
		Animations=None
	End Object
}
