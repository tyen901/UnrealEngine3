class UberPostProcessEffect extends DOFAndBloomEffect
	native;

var() vector SceneShadows;
var() vector SceneHighLights;
var() vector SceneMidTones;
var() float SceneDesaturation;

cpptext
{
	virtual FPostProcessSceneProxy* CreateSceneProxy(const FPostProcessSettings* WorldSettings);
	virtual void PostLoad();
	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event);
}

defaultproperties
{
	SceneShadows=(X=0.0,Y=0.0,Z=-0.003)
	SceneHighLights=(X=0.8,Y=0.8,Z=0.8)
	SceneMidTones=(X=1.3,Y=1.3,Z=1.3)
	SceneDesaturation=0.4
}
