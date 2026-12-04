class SeqAct_PlayFaceFXAnim extends SequenceAction
	native(Sequence);

var() FaceFXAnimSet FaceFXAnimSetRef;
var() string FaceFXGroupName;
var() string FaceFXAnimName;

defaultproperties
{
	InputLinks(0)=(LinkDesc="Play")
	ObjName="Play FaceFX Anim"
	ObjCategory="Sound"
}
