class SeqAct_ChangeCollision extends SequenceAction
	native
	hidecategories(Object);

var() const editconst bool bCollideActors;
var() const editconst bool bBlockActors;
var() const editconst bool bIgnoreEncroachers;
var() Actor.ECollisionType CollisionType;

defaultproperties
{
	ObjClassVersion=5
	ObjName="Change Collision"
	ObjCategory="Actor"
}
