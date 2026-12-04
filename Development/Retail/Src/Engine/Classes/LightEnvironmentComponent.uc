class LightEnvironmentComponent extends ActorComponent
	native(Light);

var() const bool bEnabled;
var transient const float LastRenderTime;

native final function SetEnabled(bool bNewEnabled);

defaultproperties
{
	bEnabled=true
}
