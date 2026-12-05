class LensFlareComponent extends PrimitiveComponent
    native(LensFlare)
    hidecategories(Object, Physics, Collision)
    editinlinenew
    dependson(LensFlare);

struct LensFlareElementInstance
{
};

var() const LensFlare Template;
var const DrawLightConeComponent PreviewInnerCone;
var const DrawLightConeComponent PreviewOuterCone;
var const DrawLightRadiusComponent PreviewRadius;
var() bool bAutoActivate;
var transient bool bIsActive;
var transient bool bHasTranslucency;
var transient bool bHasUnlitTranslucency;
var transient bool bHasUnlitDistortion;
var transient bool bUsesSceneColor;
var transient float OuterCone;
var transient float InnerCone;
var transient float ConeFudgeFactor;
var transient float Radius;
var(Rendering) linearcolor SourceColor;
var native const pointer ReleaseResourcesFence{class FRenderCommandFence};

native final function SetTemplate(LensFlare NewTemplate);
native function SetSourceColor(linearcolor InSourceColor);
native function SetIsActive(bool bInIsActive);

cpptext
{
    virtual void BeginDestroy();
    virtual UBOOL IsReadyForFinishDestroy();
    virtual void FinishDestroy();
    virtual void PreEditChange(UProperty* PropertyThatWillChange);
    virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
    virtual void Attach();
    virtual void UpdateBounds();
    virtual UBOOL HasUnlitDistortion() const;
    virtual UBOOL HasTranslucency() const;
    virtual UBOOL UsesSceneColor() const;
    void InitializeVisualizationData(UBOOL bUseTemplate);
    virtual FPrimitiveSceneProxy* CreateSceneProxy();
    void AutoPopulateInstanceProperties();
}

defaultproperties
{
    bAutoActivate=true
    SourceColor=(R=1.0,G=1.0,B=1.0,A=1.0)
    bTickInEditor=true
    TickGroup=TG_PostAsyncWork
}
