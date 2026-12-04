class SeqCond_GetServerType extends SequenceCondition
	native(Sequence);

defaultproperties
{
	OutputLinks(0)=(LinkDesc="Standalone")
	OutputLinks(1)=(LinkDesc="Dedicated Server")
	OutputLinks(2)=(LinkDesc="Listen Server")
	ObjName="Server Type"
}
