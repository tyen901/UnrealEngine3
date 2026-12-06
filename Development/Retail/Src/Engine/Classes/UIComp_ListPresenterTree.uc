class UIComp_ListPresenterTree extends UIComp_ListPresenter within UIList
	native
	hidecategories(Object);

defaultproperties
{
	begin object name="NormalOverlayTemplate"
	end object
	ListItemOverlay(0)=NormalOverlayTemplate
	begin object name="ActiveOverlayTemplate"
	end object
	ListItemOverlay(1)=ActiveOverlayTemplate
	begin object name="SelectionOverlayTemplate"
	end object
	ListItemOverlay(2)=SelectionOverlayTemplate
	begin object name="HoverOverlayTemplate"
	end object
	ListItemOverlay(3)=HoverOverlayTemplate
}
