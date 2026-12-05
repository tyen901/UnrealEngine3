// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class Route extends Info
	native
	placeable
	hidecategories(Navigation, Movement, Collision);

enum ERouteFillAction
{
	RFA_Overwrite,
	RFA_Add,
	RFA_Remove,
	RFA_Clear
};

enum ERouteDirection
{
	ERD_Forward,
	ERD_Reverse
};

enum ERouteType
{
	ERT_Linear,
	ERT_Loop,
	ERT_Circle
};

var() ERouteType RouteType;
var() array<NavReference> NavList;

cpptext
{
	void AutoFillRoute(ERouteFillAction FillAction, const TArray<ANavigationPoint*>& Points);
	virtual void CheckForErrors();
	virtual void GetActorReferences(TArray<FActorReference*>& ActorRefs, UBOOL bIsRemovingLevel);
}

defaultproperties
{
	Begin Object Name=Sprite
		Sprite=Texture2D'EngineResources.S_Route'
	End Object

	Begin Object Class=RouteRenderingComponent Name=RouteRenderer
		HiddenGame=True
		AlwaysLoadOnClient=False
		AlwaysLoadOnServer=False
	End Object

	bStatic=True
	Components(0)=Sprite
	Components(1)=Sprite
	Components(2)=RouteRenderer
}
