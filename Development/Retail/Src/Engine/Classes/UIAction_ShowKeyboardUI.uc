class UIAction_ShowKeyboardUI extends UIAction
	native;

var() string TitleText;
var() string DefaultText;
var() string DescriptionText;
var() bool bShouldValidate;
var() bool bIsPassword;
var bool bIsDone;
var string StringReturnValue;
var string TempStringReturnValue;

event ReadKeyboardInput()
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInt;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInt = OnlineSub.PlayerInterface;
		if (PlayerInt != OnlinePlayerInterface(None))
		{
			PlayerInt.AddKeyboardInputDoneDelegate(OnKeyboardInputDone);
			if (!PlayerInt.ShowKeyboardUI(byte(class'UIInteraction'.static.GetPlayerControllerId(PlayerIndex)), TitleText, DescriptionText, bIsPassword, bShouldValidate, DefaultText))
			{
				bIsDone = true;
			}
		}
	}
}

function OnKeyboardInputDone(bool bWasSuccessful)
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInt;
	local byte bWasCancelled;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInt = OnlineSub.PlayerInterface;
		if (PlayerInt != OnlinePlayerInterface(None) && bWasSuccessful)
		{
			TempStringReturnValue = PlayerInt.GetKeyboardInputResults(bWasCancelled);
		}
	}
	bIsDone = true;
}

defaultproperties
{
	bShouldValidate=True
	bLatentExecution=True
	OutputLinks(0)=(LinkDesc="Out")
	OutputLinks(1)=(LinkDesc="Finished")
	VariableLinks.Empty
	VariableLinks(0)=(ExpectedType=class'SeqVar_String',LinkDesc="Title Text",PropertyName=TitleText,MinVars=1,MaxVars=255)
	VariableLinks(1)=(ExpectedType=class'SeqVar_String',LinkDesc="Description Text",PropertyName=DescriptionText,bWriteable=True,bHidden=True,MinVars=1,MaxVars=255)
	VariableLinks(2)=(ExpectedType=class'SeqVar_String',LinkDesc="Default Text",PropertyName=DefaultText,bWriteable=True,bHidden=True,MinVars=1,MaxVars=255)
	VariableLinks(3)=(ExpectedType=class'SeqVar_Bool',LinkDesc="Needs Validation",PropertyName=bShouldValidate,MinVars=1,MaxVars=255)
	VariableLinks(4)=(ExpectedType=class'SeqVar_String',LinkDesc="String Return Value",PropertyName=StringReturnValue,MinVars=1,MaxVars=255)
	ObjClassVersion=2
	ObjName="Get Keyboard Input"
	ObjCategory="Online"
}
