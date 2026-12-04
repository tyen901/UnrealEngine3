class ConsoleEntry extends UIObject
	native(UIPrivate)
	notplaceable;

const ConsolePromptText = "(> ";

var UILabel ConsolePromptLabel;
var UIImage ConsolePromptBackground;
var UIEditBox InputBox;
var UIImage LowerConsoleBorder;
var UIImage UpperConsoleBorder;
var transient int CursorPosition;
var() bool bRenderCursor;

event AddedChild(UIScreenObject WidgetOwner, UIObject NewChild)
{
	Super.AddedChild(WidgetOwner, NewChild);
}

event RemovedChild(UIScreenObject WidgetOwner, UIObject OldChild, optional array<UIObject> ExclusionSet)
{
	Super.RemovedChild(WidgetOwner, OldChild, ExclusionSet);
}

event PostInitialize()
{
	Super.PostInitialize();
	SetupDockingLinks();
}

function SetupDockingLinks()
{
	SetDockTarget(UIFACE_Bottom, GetScene(), UIFACE_Bottom);

	InputBox.SetDockTarget(UIFACE_Left, ConsolePromptLabel, UIFACE_Right);
	InputBox.SetDockTarget(UIFACE_Right, Self, UIFACE_Right);
	InputBox.SetDockTarget(UIFACE_Bottom, LowerConsoleBorder, UIFACE_Top);

	ConsolePromptBackground.SetDockTarget(UIFACE_Left, ConsolePromptLabel, UIFACE_Left);
	ConsolePromptBackground.SetDockTarget(UIFACE_Top, ConsolePromptLabel, UIFACE_Top);
	ConsolePromptBackground.SetDockTarget(UIFACE_Right, ConsolePromptLabel, UIFACE_Right);
	ConsolePromptBackground.SetDockTarget(UIFACE_Bottom, ConsolePromptLabel, UIFACE_Bottom);

	ConsolePromptLabel.SetDockTarget(UIFACE_Left, Self, UIFACE_Left);
	ConsolePromptLabel.SetDockTarget(UIFACE_Top, InputBox, UIFACE_Top);
	ConsolePromptLabel.SetDockTarget(UIFACE_Bottom, InputBox, UIFACE_Bottom);

	LowerConsoleBorder.SetDockParameters(UIFACE_Top, Self, UIFACE_Bottom, -2.0f);
	LowerConsoleBorder.SetDockTarget(UIFACE_Bottom, Self, UIFACE_Bottom);
	UpperConsoleBorder.SetDockParameters(UIFACE_Top, InputBox, UIFACE_Top, -2.0f);
	UpperConsoleBorder.SetDockTarget(UIFACE_Bottom, InputBox, UIFACE_Top);
}

function SetValue(string NewValue)
{
	if (InputBox != None)
	{
		InputBox.SetValue(NewValue);
	}
}

defaultproperties
{
	Begin Object Class=UIEditBox Name=InputBoxTemplate
		WidgetTag=InputBox
		TabIndex=0
		Position=(ScaleType[1]=EVALPOS_PixelViewport)
	End Object

	Begin Object Class=UIImage Name=ConsolePromptBackgroundTemplate
		WidgetTag=ConsoleBackground
		TabIndex=1
	End Object

	Begin Object Class=UILabel Name=ConsolePromptTemplate
		WidgetTag=ConsolePrompt
		TabIndex=2
		DataSource=(MarkupString="(> ")
		Position=(Value[2]=20.0)
	End Object

	Begin Object Class=UIImage Name=LowerConsoleBorderTemplate
		WidgetTag=LowerConsoleBorder
		TabIndex=3
		Position=(Value[2]=1.0,ScaleType[2]=EVALPOS_PercentageOwner)
	End Object

	Begin Object Class=UIImage Name=UpperConsoleBorderTemplate
		WidgetTag=UpperConsoleBorder
		TabIndex=4
		Position=(Value[1]=2.0,Value[2]=1.0,ScaleType[1]=EVALPOS_PixelOwner,ScaleType[2]=EVALPOS_PercentageOwner)
		DockTargets=(bLockHeightWhenDocked=true)
	End Object

	Begin Object Class=UIComp_Event Name=WidgetEventComponent
	End Object

	InputBox=InputBoxTemplate
	ConsolePromptBackground=ConsolePromptBackgroundTemplate
	ConsolePromptLabel=ConsolePromptTemplate
	LowerConsoleBorder=LowerConsoleBorderTemplate
	UpperConsoleBorder=UpperConsoleBorderTemplate
	EventProvider=WidgetEventComponent

	WidgetTag=ConsoleEntry
	PrimaryStyle=(DefaultStyleTag=ConsoleStyle)
	bSupportsPrimaryStyle=false
	Children=(InputBoxTemplate,ConsolePromptBackgroundTemplate,ConsolePromptTemplate,LowerConsoleBorderTemplate,UpperConsoleBorderTemplate)
	DefaultStates=(class'UIState_Enabled',class'UIState_Disabled',class'UIState_Focused')
}
