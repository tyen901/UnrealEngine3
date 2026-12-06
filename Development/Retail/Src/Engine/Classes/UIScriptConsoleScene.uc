class UIScriptConsoleScene extends UIScene
	transient
	hidecategories(Object, UIRoot);

var export editinline UILabel BufferText;
var export editinline UIImage BufferBackground;
var export editinline ScriptConsoleEntry CommandRegion;

event Initialized()
{
	super(UIScreenObject).Initialized();
	InsertChild(BufferBackground);
	InsertChild(BufferText);
	InsertChild(CommandRegion);
}

event PostInitialize()
{
	super(UIScreenObject).PostInitialize();
	BufferBackground.SetDockTarget(0, self, 0);
	BufferBackground.SetDockTarget(1, self, 1);
	BufferBackground.SetDockTarget(2, self, 2);
	BufferBackground.SetDockTarget(3, CommandRegion, 1);
	BufferText.SetDockTarget(3, CommandRegion, 1);
}

function OnCreateChild(UIObject CreatedWidget, UIScreenObject CreatorContainer)
{
	if(CreatedWidget == BufferText)
	{
		BufferText.StringRenderComponent.EnableAutoSizing(1);
		BufferText.StringRenderComponent.SetWrapMode(3);
	}
}

defaultproperties
{
	Begin Object Class=Engine.ScriptConsoleEntry Name=CommandRegionTemplate
	End Object
	Begin Object Name=SceneEventComponent
	End Object
	Begin Object Class=Engine.UIImage Name=BufferBackgroundTemplate
		WidgetTag="BufferBackground"
		PrimaryStyle=(DefaultStyleTag="ConsoleBufferImageStyle")
	End Object
	Begin Object Class=Engine.UILabel Name=BufferTextTemplate
		WidgetTag="BufferText"
		PrimaryStyle=(DefaultStyleTag="ConsoleBufferStyle")
		OnCreate=Default__UIScriptConsoleScene.OnCreateChild
		Position=(Value(2)=1.0,ScaleType(2)=EVALPOS_PercentageOwner)
	End Object
	BufferText=BufferTextTemplate
	BufferBackground=BufferBackgroundTemplate
	CommandRegion=CommandRegionTemplate
	SceneTag="ConsoleScene"
	Position=(Value(3)=0.75,ScaleType(2)=EVALPOS_PercentageViewport,ScaleType(3)=EVALPOS_PercentageViewport)
	EventProvider=SceneEventComponent
}
