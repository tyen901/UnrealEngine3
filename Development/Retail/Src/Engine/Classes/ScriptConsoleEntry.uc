class ScriptConsoleEntry extends UIPanel
	hidecategories(Object, UIRoot);

const ConsolePromptText = "(> ";

var export editinline UIEditBox InputBox;
var export editinline UIImage UpperConsoleBorder;
var export editinline UIImage LowerConsoleBorder;

event Initialized()
{
	super(UIScreenObject).Initialized();
	InsertChild(InputBox, -1, false);
	InsertChild(UpperConsoleBorder, -1, false);
	InsertChild(LowerConsoleBorder, -1, false);
}

event PostInitialize()
{
	super(UIScreenObject).PostInitialize();
	LowerConsoleBorder.SetDockTarget(3, self, 3);
	InputBox.SetDockTarget(0, self, 0);
	InputBox.SetDockParameters(3, LowerConsoleBorder, 3, -3.0000000);
	InputBox.SetDockTarget(2, self, 2);
	UpperConsoleBorder.SetDockParameters(3, InputBox, 1, -2.0000000);
	SetDockTarget(0, GetParent(), 0);
	SetDockTarget(2, GetParent(), 2);
	SetDockTarget(3, GetParent(), 3);
	SetDockTarget(1, UpperConsoleBorder, 1);
}

function SetValue(string NewValue)
{
	InputBox.super(ScriptConsoleEntry).SetValue("(> " $ NewValue);
}

function OnCreateChild(UIObject CreatedWidget, UIScreenObject CreatorContainer)
{
	if(CreatedWidget == InputBox)
	{
		InputBox.StringRenderComponent.bIgnoreMarkup = true;
		InputBox.StringRenderComponent.EnableAutoSizing(1);
		InputBox.StringRenderComponent.SetWrapMode(3);
		InputBox.StringRenderComponent.StringCaret.bDisplayCaret = true;
	}
}

defaultproperties
{
	Begin Object Class=Engine.UIEditBox Name=ConsoleInputTemplate
		DataSource=(MarkupString="(> ")
		WidgetTag="InputBox"
		PrimaryStyle=(DefaultStyleTag="ConsoleStyle")
		OnCreate=Default__ScriptConsoleEntry.OnCreateChild
		Position=(Value(3)=16.0,ScaleType(3)=EVALPOS_PixelOwner)
	End Object
	Begin Object Class=Engine.UIImage Name=UpperBorderTemplate
		WidgetTag="UpperConsoleBorder"
		PrimaryStyle=(DefaultStyleTag="ConsoleImageStyle")
		Position=(Value(2)=1.0,Value(3)=2.0,ScaleType(2)=EVALPOS_PercentageOwner)
	End Object
	Begin Object Class=Engine.UIImage Name=LowerBorderTemplate
		WidgetTag="LowerConsoleBorder"
		PrimaryStyle=(DefaultStyleTag="ConsoleImageStyle")
		Position=(Value(2)=1.0,Value(3)=2.0,ScaleType(2)=EVALPOS_PercentageOwner)
	End Object
	Begin Object Name=PanelBackgroundTemplate
		ImageStyle=(DefaultStyleTag="ConsoleBackgroundStyle")
	End Object
	Begin Object Name=WidgetEventComponent
	End Object
	InputBox=ConsoleInputTemplate
	UpperConsoleBorder=UpperBorderTemplate
	LowerConsoleBorder=LowerBorderTemplate
	BackgroundImageComponent=PanelBackgroundTemplate
	WidgetTag="ConsoleInputBox"
	PrimaryStyle=(DefaultStyleTag="ConsoleStyle",RequiredStyleClass=Class'Engine.UIStyle_Combo')
	EventProvider=WidgetEventComponent
}
