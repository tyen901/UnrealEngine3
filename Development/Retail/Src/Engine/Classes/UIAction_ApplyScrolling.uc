class UIAction_ApplyScrolling extends UIAction;

var() bool bFullPage;
var() bool bIncreaseScroll;
var() EUIOrientation ScrollOrientation;

defaultproperties
{
	ScrollOrientation=UIORIENT_Vertical
	bAutoTargetOwner=true
	OutputLinks(0)=(LinkDesc="Succeeded")
	OutputLinks(1)=(LinkDesc="Failed")
	ObjName="Apply Scrolling"
}
