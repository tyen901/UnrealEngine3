class UIContainer extends UIObject
	native(UserInterface)
	notplaceable
	hidedropdown;

var(Presentation) export editinline UIComp_AutoAlignment AutoAlignment;

defaultproperties
{
	DefaultStates(0)=class'UIState_Enabled'
	DefaultStates(1)=class'UIState_Disabled'
	DefaultStates(2)=class'UIState_Focused'
}
