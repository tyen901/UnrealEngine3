class ActorFactoryLensFlare extends ActorFactory
    config(Editor)
    collapsecategories
    hidecategories(Object)
    native;

var() LensFlare LensFlareObject;

cpptext
{
    virtual AActor* CreateActor(const FVector* const Location, const FRotator* const Rotation, const class USeqAct_ActorFactory* const ActorFactoryData);
    virtual UBOOL CanCreateActor(FString& OutErrorMsg);
    virtual void AutoFillFields(class USelection* Selection);
    virtual FString GetMenuName();
}

defaultproperties
{
    MenuName="Add LensFlare"
    NewActorClass=class'Engine.LensFlareSource'
}
