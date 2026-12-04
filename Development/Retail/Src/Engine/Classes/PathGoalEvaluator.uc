class PathGoalEvaluator extends Object
	native(AI);

var const PathGoalEvaluator NextEvaluator;
var const NavigationPoint GeneratedGoal;
var const int MaxPathVisits;

cpptext
{
	virtual UBOOL InitialAbortCheck(ANavigationPoint* Start, APawn* Pawn);
	virtual UBOOL EvaluateGoal(ANavigationPoint*& PossibleGoal, APawn* Pawn);
	virtual UBOOL DetermineFinalGoal(ANavigationPoint*& out_GoalNav);
}

defaultproperties
{
	MaxPathVisits=768
}
