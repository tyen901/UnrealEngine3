class CurveEdOptions extends Object
	native
	config(Editor)
	hidecategories(Object);

var(Options) config float MinViewRange;
var(Options) config float MaxViewRange;
var(Options) config LinearColor BackgroundColor;
var(Options) config LinearColor LabelColor;
var(Options) config LinearColor SelectedLabelColor;
var(Options) config LinearColor GridColor;
var(Options) config LinearColor GridTextColor;
var(Options) config LinearColor LabelBlockBkgColor;
var(Options) config LinearColor SelectedKeyColor;

defaultproperties
{
	MinViewRange=0.0010000
	MaxViewRange=1000000.0000000
	BackgroundColor=(R=0.2352941,G=0.2352941,B=0.2352941,A=1.0000000)
	LabelColor=(R=0.7058824,G=0.7058824,B=0.7058824,A=1.0000000)
	SelectedLabelColor=(R=1.0000000,G=0.5098039,B=0.1176471,A=1.0000000)
	GridColor=(R=0.4901961,G=0.4901961,B=0.4901961,A=1.0000000)
	GridTextColor=(R=0.7843137,G=0.7843137,B=0.7843137,A=1.0000000)
	LabelBlockBkgColor=(R=0.5098039,G=0.5098039,B=0.5098039,A=1.0000000)
	SelectedKeyColor=(R=1.0000000,G=1.0000000,B=0.0000000,A=1.0000000)
}
