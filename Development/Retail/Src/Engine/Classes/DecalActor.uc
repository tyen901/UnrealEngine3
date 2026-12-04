class DecalActor extends Actor
	native(Decal)
	hidecategories(Navigation)
	placeable;

var() export editinline editconst const DecalComponent Decal;

cpptext
{
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
	virtual void PostEditMove(UBOOL bFinished);
#if WITH_EDITOR
	virtual void EditorApplyScale(const FVector& DeltaScale, const FMatrix& ScaleMatrix, const FVector* PivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown);
	virtual void CheckForErrors();
#endif
}

defaultproperties
{
	Begin Object Class=SpriteComponent Name=Sprite
		HiddenGame=true
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
	End Object
	Components.Add(Sprite)

	Begin Object Class=DecalComponent Name=NewDecalComponent
		bStaticDecal=true
	End Object
	Components.Add(NewDecalComponent)

	Begin Object Class=ArrowComponent Name=ArrowComponent0
	End Object
	Components.Add(ArrowComponent0)

	Decal=NewDecalComponent
	bStatic=true
	bMovable=false
	TickGroup=TG_DuringAsyncWork
}
