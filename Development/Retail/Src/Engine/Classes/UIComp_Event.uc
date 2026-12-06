class UIComp_Event extends UIComponent within UIScreenObject
	native(UIPrivate)
	dependson(UIRoot);

var array<DefaultEventSpecification> DefaultEvents;
var editinline export UISequence EventContainer;
var transient UIEvent_ProcessInput InputProcessor;
var array<name> DisabledEventAliases;

native final function RegisterInputEvents(UIState InputEventOwner, int PlayerIndex);
native final function UnregisterInputEvents(UIState InputEventOwner, int PlayerIndex);
