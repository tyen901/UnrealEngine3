class DOFAndBloomEffect extends DOFEffect
	native;

var() float BloomScale;

cpptext
{
	virtual FPostProcessSceneProxy* CreateSceneProxy(const FPostProcessSettings* WorldSettings);
	virtual UBOOL IsShown(const FSceneView* View) const;
}

defaultproperties
{
	BloomScale=1.0
	BlurKernelSize=16.0
}
