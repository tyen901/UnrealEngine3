class UIAction_ApplyScrolling extends UIAction
	dependson(UIRoot);

var() EUIOrientation ScrollOrientation;
var() bool bIncreaseScroll;
var() bool bFullPage;

defaultproperties
{
	ScrollOrientation=UIORIENT_Vertical
	bAutoTargetOwner=true
	OutputLinks(0)=(LinkDesc="Succeeded")
	OutputLinks(1)=(LinkDesc="Failed")
	ObjName="Apply Scrolling"
}
