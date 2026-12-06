class UIEditorOptions extends UIRoot
	native
	config(Editor)
	perobjectconfig
	hidecategories(Object, UIRoot);

const AUTOEXPAND_VALUE = 0;

struct ViewportDimension
{
	var config int X;
	var config int Y;
	var config int Width;
	var config int Height;

	structdefaultproperties
	{
		X=0
		Y=0
		Width=0
		Height=0
	}
};

var config ViewportDimension WindowPosition;
var config int DataStoreBrowserSashPosition;
var config int ViewportGutterSize;
var config int VirtualSizeX;
var config int VirtualSizeY;
var config bool bRenderViewportOutline;
var config bool bRenderContainerOutline;
var config bool bRenderSelectionOutline;
var config bool bRenderPerWidgetSelectionOutline;
var config bool bRenderTitleSafeRegionOutline;
var config bool mViewDrawBkgnd;
var config bool mViewDrawGrid;
var config bool bViewShowWireframe;
var config bool bSnapToGrid;
var config bool bShowDockHandles;
var config int ToolMode;
var config int GridSize;

defaultproperties
{
	WindowPosition=(X=256,Y=256,Width=1024,Height=768)
	bRenderViewportOutline=true
	bRenderContainerOutline=true
	bRenderSelectionOutline=true
	bRenderPerWidgetSelectionOutline=true
	mViewDrawGrid=true
	bSnapToGrid=true
	bShowDockHandles=true
	GridSize=8
}
