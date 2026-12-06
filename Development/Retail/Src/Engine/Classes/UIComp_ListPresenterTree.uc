class UIComp_ListPresenterTree extends UIComp_ListPresenter within UIList
	native
	hidecategories(Object);

defaultproperties
{
	begin object name="NormalOverlayTemplate"
	end object
	ListItemOverlay=NormalOverlayTemplate
	begin object name="ActiveOverlayTemplate"
	end object
	ListItemOverlay=ActiveOverlayTemplate
	begin object name="SelectionOverlayTemplate"
	end object
	ListItemOverlay=SelectionOverlayTemplate
	begin object name="HoverOverlayTemplate"
	end object
	ListItemOverlay=HoverOverlayTemplate
}
