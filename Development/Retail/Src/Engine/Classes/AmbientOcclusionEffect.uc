class AmbientOcclusionEffect extends PostProcessEffect
    native;

enum EAmbientOcclusionQuality
{
    AO_High,
    AO_Medium,
    AO_Low
};

var(Color) interp LinearColor OcclusionColor;
var(Color) float OcclusionPower;
var(Color) float OcclusionScale;
var(Color) float OcclusionBias;
var(Color) float MinOcclusion;
var(Occlusion) float OcclusionRadius;
var(Occlusion) float OcclusionAttenuation;
var(Occlusion) float HaloDistanceThreshold;
var(Occlusion) float HaloOcclusion;
var(Occlusion) EAmbientOcclusionQuality OcclusionQuality;
var(Occlusion) float OcclusionFadeoutMinDistance;
var(Occlusion) float OcclusionFadeoutMaxDistance;
var(Filter) float EdgeDistanceThreshold;
var(Filter) float EdgeDistanceScale;
var(Filter) float FilterDistanceScale;
var(Filter) int FilterSize;
var(History) float HistoryDistanceThreshold;
var(History) float HistoryConvergenceTime;

cpptext
{
    virtual FPostProcessSceneProxy* CreateSceneProxy(const FPostProcessSettings* WorldSettings);
    virtual UBOOL IsShown(const FSceneView* View) const;
    virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
}

defaultproperties
{
    bAffectsLightingOnly=true
    SceneDPG=SDPG_World
    OcclusionColor=(R=0.0,G=0.0,B=0.0,A=1.0)
    OcclusionPower=4.0
    OcclusionScale=20.0
    OcclusionBias=-0.3
    MinOcclusion=0.05
    OcclusionRadius=40.0
    OcclusionAttenuation=50.0
    HaloDistanceThreshold=70.0
    HaloOcclusion=0.02
    OcclusionQuality=AO_Medium
    OcclusionFadeoutMinDistance=40000.0
    OcclusionFadeoutMaxDistance=65000.0
    EdgeDistanceThreshold=40.0
    EdgeDistanceScale=0.001
    FilterDistanceScale=10.0
    FilterSize=12
    HistoryDistanceThreshold=20.0
    HistoryConvergenceTime=0.5
}
