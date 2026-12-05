class UIAction_FindOnlineGames extends UIAction
	native;

var() name DataStoreName;

defaultproperties
{
	bAutoTargetOwner=True
	bAutoActivateOutputLinks=False
	OutputLinks(0)=(LinkDesc="Failure")
	OutputLinks(1)=(LinkDesc="Success")
	ObjName="Find Online Games"
	ObjCategory="Online"
}
