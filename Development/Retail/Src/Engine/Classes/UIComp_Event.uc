class UIComp_Event extends UIComponent
	native(UIPrivate);

var array<DefaultEventSpecification> DefaultEvents;
var editinline export UISequence EventContainer;
var transient UIEvent_ProcessInput InputProcessor;
var array<name> DisabledEventAliases;

native function RegisterInputEvents(UIState InputEventOwner, int PlayerIndex);
native function UnregisterInputEvents(UIState InputEventOwner, int PlayerIndex);
