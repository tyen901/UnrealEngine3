class MaterialEditorOptions extends Object
	native
	config(EditorUserSettings)
	hidecategories(Object);

var(Options) config bool bShowGrid;
var(Options) config bool bShowBackground;
var(Options) config bool bHideUnusedConnectors;
var(Options) config bool bDrawCurves;
var(Options) config bool bRealtimeMaterialViewport;
var(Options) config bool bRealtimeExpressionViewport;
var(Options) config bool bAlwaysRefreshAllPreviews;

defaultproperties
{
	bShowGrid=true
	bDrawCurves=true
}
