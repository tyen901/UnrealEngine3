class UIAction_ChangeState extends UIAction
	native
	abstract;

var() class<UIState> StateType;
var() UIState TargetState;
var bool bStateChangeFailed;

defaultproperties
{
	bAutoTargetOwner=True
	bCallHandler=False
	bAutoActivateOutputLinks=False
	OutputLinks(0)=(LinkDesc="Successful")
	OutputLinks(1)=(LinkDesc="Failed")
	ObjClassVersion=5
}
