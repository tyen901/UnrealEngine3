class LensFlareEditorOptions extends Object
	native
	config(Editor)
	hidecategories(Object);

var(Options) config LinearColor LFED_BackgroundColor;
var(Options) config LinearColor LFED_Empty_Background;
var(Options) config LinearColor LFED_Source_ElementEd_Background;
var(Options) config LinearColor LFED_Source_Unselected;
var(Options) config LinearColor LFED_Source_Selected;
var(Options) config LinearColor LFED_ElementEd_Background;
var(Options) config LinearColor LFED_Element_Unselected;
var(Options) config LinearColor LFED_Element_Selected;
var(Options) config bool bShowGrid;
var(Options) config Color GridColor_Hi;
var(Options) config Color GridColor_Low;
var(Options) config float GridPerspectiveSize;
var(Options) config string PostProcessChainName;
var(Options) config int ShowPPFlags;

defaultproperties
{
	LFED_BackgroundColor=(R=0.0780000,G=0.0780000,B=0.0980000,A=1.0000000)
	LFED_Empty_Background=(R=0.0000000,G=0.0000000,B=0.0000000,A=1.0000000)
	LFED_Source_ElementEd_Background=(R=0.0780000,G=0.0780000,B=0.0980000,A=1.0000000)
	LFED_Source_Unselected=(R=0.7840000,G=0.7840000,B=0.7840000,A=1.0000000)
	LFED_Source_Selected=(R=1.0000000,G=0.5880000,B=0.1960000,A=1.0000000)
	LFED_ElementEd_Background=(R=0.0780000,G=0.0780000,B=0.0980000,A=1.0000000)
	LFED_Element_Unselected=(R=0.5060000,G=0.5060000,B=0.5060000,A=1.0000000)
	LFED_Element_Selected=(R=1.0000000,G=0.3920000,B=0.0000000,A=1.0000000)
	GridColor_Hi=(R=0,G=100,B=255,A=0)
	GridColor_Low=(R=0,G=100,B=255,A=0)
	GridPerspectiveSize=1024.0000000
}
