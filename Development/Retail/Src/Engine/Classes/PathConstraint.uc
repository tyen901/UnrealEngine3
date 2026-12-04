class PathConstraint extends Object
	native(AI);

var const PathConstraint NextConstraint;

cpptext
{
	virtual UBOOL EvaluatePath(UReachSpec* Spec, APawn* Pawn, INT& out_BestPathWeight);
}
