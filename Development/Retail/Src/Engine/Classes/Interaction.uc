class Interaction extends UIRoot
	native(UserInterface)
	transient;

delegate bool OnReceivedNativeInputKey(int ControllerId, name Key, EInputEvent EventType,
	optional float AmountDepressed = 1.0, optional bool bGamepad);
delegate bool OnReceivedNativeInputAxis(int ControllerId, name Key, float Delta, float DeltaTime,
	optional bool bGamepad);
delegate bool OnReceivedNativeInputChar(int ControllerId, string Unicode);

event Tick(float DeltaTime);
native final function Init();
delegate OnInitialize();
function Initialized();
function NotifyGameSessionEnded();
function NotifyPlayerAdded(int PlayerIndex, LocalPlayer AddedPlayer);
function NotifyPlayerRemoved(int PlayerIndex, LocalPlayer RemovedPlayer);

defaultproperties
{
	OnInitialize=Initialized
}
