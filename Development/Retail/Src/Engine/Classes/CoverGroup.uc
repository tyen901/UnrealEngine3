class CoverGroup extends Info
	native
	placeable
	hidecategories(Navigation, Movement, Collision);

enum ECoverGroupFillAction
{
	CGFA_Overwrite,
	CGFA_Add,
	CGFA_Remove,
	CGFA_Clear,
	CGFA_Cylinder
};

var() array<NavReference> CoverLinkRefs;
var() float AutoSelectRadius;
var() float AutoSelectHeight;

native function EnableGroup();

native function DisableGroup();

native function ToggleGroup();

native function bool Contains(CoverLink Link);

simulated function OnToggle(SeqAct_Toggle Action)
{
	if(Action.InputLinks[0].bHasImpulse)
	{
		EnableGroup();
	}
	if(Action.InputLinks[1].bHasImpulse)
	{
		DisableGroup();
	}
	if(Action.InputLinks[2].bHasImpulse)
	{
		ToggleGroup();
	}
}

defaultproperties
{
	bStatic=true
	begin object name="Sprite"
		Sprite=Texture2D'EditorMaterials.CovergroupIcon'
	end object
	Components(0)=Sprite
	begin object name="CoverGroupRenderer" class=Engine.CoverGroupRenderingComponent
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
	end object
	Components(1)=CoverGroupRenderer
}
