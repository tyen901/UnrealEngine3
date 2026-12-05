class UISafeRegionPanel extends UIContainer
	native(UserInterface)
	placeable
	config(Game);

enum ESafeRegionType
{
	ESRT_FullRegion,
	ESRT_TextSafeRegion
};

var(Safe) ESafeRegionType RegionType;
var(Safe) config editinline array<float> RegionPercentages;
var(Safe) bool bForce4x3AspectRatio;
var(Safe) bool bUseFullRegionIn4x3;
var(Safe) bool bForce16x9AspectRatio;

defaultproperties
{
	RegionPercentages(0)=0.85
	RegionPercentages(1)=0.8
	Begin Object Name=WidgetEventComponent
	End Object
	EventProvider=WidgetEventComponent
}
