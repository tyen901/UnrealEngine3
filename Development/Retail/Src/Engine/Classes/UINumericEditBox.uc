class UINumericEditBox extends UIEditBox
	native(UserInterface)
	placeable;

var() UIStyleReference IncrementStyle;
var() UIStyleReference DecrementStyle;
var const UINumericEditBoxButton IncrementButton;
var const UINumericEditBoxButton DecrementButton;
var() UIRangeData NumericValue;
var() int DecimalPlaces;
var() UIScreenValue_Bounds IncButton_Position;
var() UIScreenValue_Bounds DecButton_Position;

native final function float GetNumericValue();
native final function bool SetNumericValue(float NewValue, optional bool bForceRefreshString);
native final function DecrementValue(UIScreenObject Sender, int PlayerIndex);
native final function IncrementValue(UIScreenObject Sender, int PlayerIndex);

event Initialized()
{
	local int ModifierFlags;

	Super.Initialized();

	IncrementButton.OnPressed = IncrementValue;
	IncrementButton.OnPressRepeat = IncrementValue;
	DecrementButton.OnPressed = DecrementValue;
	DecrementButton.OnPressRepeat = DecrementValue;

	ModifierFlags = 4 | 8 | 2 | 16 | 32;
	if (!IncrementButton.IsPrivateBehaviorSet(ModifierFlags))
	{
		IncrementButton.SetPrivateBehavior(ModifierFlags, true);
	}
	if (!DecrementButton.IsPrivateBehaviorSet(ModifierFlags))
	{
		DecrementButton.SetPrivateBehavior(ModifierFlags, true);
	}
}

event PostInitialize()
{
	Super.PostInitialize();
	ConditionalPropagateEnabledState(GetBestPlayerIndex());
}

defaultproperties
{
	Begin Object Name=EditboxStringRenderer
	End Object
	StringRenderComponent=EditboxStringRenderer
	Begin Object Name=EditboxBackgroundTemplate
	End Object
	BackgroundImageComponent=EditboxBackgroundTemplate
	Begin Object Name=WidgetEventComponent
	End Object
	EventProvider=WidgetEventComponent

	IncrementStyle=(DefaultStyleTag=ButtonBackground,RequiredStyleClass=class'UIStyle_Image')
	DecrementStyle=(DefaultStyleTag=ButtonBackground,RequiredStyleClass=class'UIStyle_Image')
	NumericValue=(CurrentValue=0.0,MinValue=0.0,MaxValue=100.0,NudgeValue=1.0,bIntRange=false)
	DecimalPlaces=4
	IncButton_Position=(Value[0]=0.0,Value[1]=0.0,Value[2]=1.0,Value[3]=1.0,ScaleType[0]=EVALPOS_PercentageOwner,ScaleType[1]=EVALPOS_PercentageOwner,ScaleType[2]=EVALPOS_PercentageOwner,ScaleType[3]=EVALPOS_PercentageOwner,bInvalidated[0]=1,bInvalidated[1]=1,bInvalidated[2]=1,bInvalidated[3]=1,AspectRatioMode=UIASPECTRATIO_AdjustNone)
	DecButton_Position=(Value[0]=0.0,Value[1]=0.0,Value[2]=1.0,Value[3]=1.0,ScaleType[0]=EVALPOS_PercentageOwner,ScaleType[1]=EVALPOS_PercentageOwner,ScaleType[2]=EVALPOS_PercentageOwner,ScaleType[3]=EVALPOS_PercentageOwner,bInvalidated[0]=1,bInvalidated[1]=1,bInvalidated[2]=1,bInvalidated[3]=1,AspectRatioMode=UIASPECTRATIO_AdjustNone)
	DataSource=(RequiredFieldType=DATATYPE_RangeProperty,MarkupString="Numeric Editbox Text")
	CharacterSet=CHARSET_NumericOnly
	PrivateFlags=1024
}
