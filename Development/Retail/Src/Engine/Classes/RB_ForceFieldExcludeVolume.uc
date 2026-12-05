class RB_ForceFieldExcludeVolume extends Volume
	native(ForceField)
	placeable;

/** Used to identify which force fields this excluder applies to, ie if the channel ID matches then the excluder
excludes this force field*/
var()	int ForceFieldChannel;

cpptext
{
	virtual void InitRBPhys();
	virtual void TermRBPhys(FRBPhysScene* Scene);
}

defaultproperties
{
	Begin Object Name=BrushComponent0
        BlockNonZeroExtent=False
    End Object
	ForceFieldChannel=1
}
