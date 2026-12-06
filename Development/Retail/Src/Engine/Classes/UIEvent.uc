class UIEvent extends SequenceEvent
	native(UserInterface)
	abstract
	placeable;

var noimport UIScreenObject EventOwner;
var Object EventActivator;
var const localized string Description;
var bool bShouldRegisterEvent, bPropagateEvent;

delegate bool AllowEventActivation(
	int ControllerIndex,
	UIScreenObject InEventOwner,
	Object InEventActivator,
	bool bActivateImmediately,
	const out array<int> IndicesToActivate);

native final function UIScreenObject GetOwner();
native final function UIScene GetOwnerScene();

native final function bool CanBeActivated(
	int ControllerIndex,
	UIScreenObject InEventOwner,
	optional Object InEventActivator,
	optional bool bActivateImmediately,
	optional const out array<int> IndicesToActivate);

native final function bool ConditionalActivateUIEvent(
	int ControllerIndex,
	UIScreenObject InEventOwner,
	optional Object InEventActivator,
	optional bool bActivateImmediately,
	optional const out array<int> IndicesToActivate);

native final function bool ActivateUIEvent(
	int ControllerIndex,
	UIScreenObject InEventOwner,
	optional Object InEventActivator,
	optional bool bActivateImmediately,
	optional const out array<int> IndicesToActivate);

event bool IsValidLevelSequenceObject()
{
	return false;
}

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return true;
}

event bool ShouldAlwaysInstance()
{
	return false;
}

defaultproperties
{
	bShouldRegisterEvent=true
	bPropagateEvent=true
	MaxTriggerCount=0
	bClientSideOnly=true
	VariableLinks.Empty
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Activator",bWriteable=true,MinVars=1,MaxVars=255)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Int',LinkDesc="Player Index",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255)
	VariableLinks(2)=(ExpectedType=class'SeqVar_Int',LinkDesc="Gamepad Id",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255)
	ObjClassVersion=2
	ObjCategory="UI"
}
