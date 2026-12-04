class ActorComponent extends Component
	native
	noexport
	abstract;

var native transient const pointer Scene{FSceneInterface};
var transient const Actor Owner;
var native transient const bool bAttached;
var const bool bTickInEditor;
var transient const bool bNeedsReattach;
var transient const bool bNeedsUpdateTransform;
var const ETickingGroup TickGroup;

native final function SetTickGroup(ETickingGroup NewTickGroup);
native final function SetComponentRBFixed(bool bFixed);
native final function ForceUpdate(bool bTransformOnly);

defaultproperties
{
	TickGroup=TG_DuringAsyncWork
}
