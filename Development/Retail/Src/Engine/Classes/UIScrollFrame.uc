class UIScrollFrame extends UIContainer
	native(UserInterface)
	placeable;

var(Image) const editinline export noclear UIComp_DrawImage StaticBackgroundImage;
var const transient UIScrollbar ScrollbarHorizontal;
var const transient UIScrollbar ScrollbarVertical;
var(ScrollFrame) const transient UIScreenValue_Extent HorizontalClientRegion;
var(ScrollFrame) const transient UIScreenValue_Extent VerticalClientRegion;
var transient Vector2D ClientRegionPosition;
var transient float FrameBounds[4];
var transient bool bRefreshScrollbars;
var transient bool bRecalculateClientRegion;

native final function RefreshScrollbars(optional bool bImmediately);
native final function ReapplyFormatting(optional bool bImmediately);
native final function bool ScrollRegion(UIScrollbar Sender, float PositionChange, optional bool bPositionMaxed);
native final function bool SetClientRegionPosition(EUIOrientation Orientation, float NewPosition);
native final function bool SetClientRegionPositionVector(Vector2D NewPosition);
native final function float GetClientRegionPosition(EUIOrientation Orientation);
native final function float GetClientRegionSize(EUIOrientation Orientation);
native final function Vector2D GetClientRegionPositionVector();
native final function Vector2D GetClientRegionSizeVector();
native protected function GetClipRegion(out float MinX, out float MinY, out float MaxX, out float MaxY);
native final function float GetVisibleRegionPercentage(EUIOrientation Orientation);

event AddedChild(UIScreenObject WidgetOwner, UIObject NewChild)
{
	Super.AddedChild(WidgetOwner, NewChild);
	if (NewChild != None && NewChild != ScrollbarHorizontal && NewChild != ScrollbarVertical)
	{
		NewChild.NotifyPositionChanged = OnChildRepositioned;
	}
}

event RemovedChild(UIScreenObject WidgetOwner, UIObject OldChild, optional array<UIObject> ExclusionSet)
{
	Super.RemovedChild(WidgetOwner, OldChild, ExclusionSet);
	if (OldChild != None && OldChild.NotifyPositionChanged == OnChildRepositioned)
	{
		OldChild.NotifyPositionChanged = None;
	}
}

final function OnChildRepositioned(UIScreenObject Sender)
{
	if (Sender != None && Sender != ScrollbarHorizontal && Sender != ScrollbarVertical)
	{
		ReapplyFormatting(GetScene().bResolvingScenePositions);
	}
}

protected final function ScrollZoneClicked(UIScrollbar Sender, float PositionPerc, int PlayerIndex)
{
	local float VisibleRegionSize, TargetValue, MarkerPosition;
	local float VisibleRegionPosition[4];

	if (Sender == None || (Sender != ScrollbarHorizontal && Sender != ScrollbarVertical))
	{
		return;
	}

	MarkerPosition = -1.0;
	GetClipRegion(VisibleRegionPosition[0], VisibleRegionPosition[1], VisibleRegionPosition[2], VisibleRegionPosition[3]);
	if (Sender.ScrollbarOrientation == UIORIENT_Horizontal)
	{
		VisibleRegionSize = VisibleRegionPosition[2] - VisibleRegionPosition[0];
	}
	else
	{
		VisibleRegionSize = VisibleRegionPosition[3] - VisibleRegionPosition[1];
	}

	TargetValue = Sender.GetMarkerPosPercent();
	if (TargetValue < PositionPerc)
	{
		MarkerPosition = GetClientRegionPosition(Sender.ScrollbarOrientation) - VisibleRegionSize;
	}
	else if (TargetValue > PositionPerc)
	{
		MarkerPosition = GetClientRegionPosition(Sender.ScrollbarOrientation) + VisibleRegionSize;
	}
	if (MarkerPosition != -1.0)
	{
		SetClientRegionPosition(Sender.ScrollbarOrientation, MarkerPosition);
	}
}

event OnApplyScrolling(UIAction_ApplyScrolling Action)
{
	local float MarkerPosition;
	local bool bSuccess;

	if (Action != None)
	{
		if (Action.ScrollOrientation == UIORIENT_Vertical && ScrollbarVertical != None)
		{
			if (Action.bFullPage)
			{
				MarkerPosition = ScrollbarVertical.GetMarkerPosPercent();
				ScrollZoneClicked(ScrollbarVertical, MarkerPosition + (Action.bIncreaseScroll ? 1.0 : -1.0), Action.PlayerIndex);
				bSuccess = true;
			}
			else if (Action.bIncreaseScroll)
			{
				ScrollbarVertical.ScrollIncrement(ScrollbarHorizontal, Action.PlayerIndex);
				bSuccess = true;
			}
			else
			{
				ScrollbarVertical.ScrollDecrement(ScrollbarHorizontal, Action.PlayerIndex);
				bSuccess = true;
			}
		}
		else if (Action.ScrollOrientation == UIORIENT_Horizontal && ScrollbarHorizontal != None)
		{
			if (Action.bFullPage)
			{
				MarkerPosition = ScrollbarHorizontal.GetMarkerPosPercent();
				ScrollZoneClicked(ScrollbarHorizontal, MarkerPosition + (Action.bIncreaseScroll ? 1.0 : -1.0), Action.PlayerIndex);
				bSuccess = true;
			}
			else if (Action.bIncreaseScroll)
			{
				ScrollbarHorizontal.ScrollIncrement(ScrollbarHorizontal, Action.PlayerIndex);
				bSuccess = true;
			}
			else
			{
				ScrollbarHorizontal.ScrollDecrement(ScrollbarHorizontal, Action.PlayerIndex);
				bSuccess = true;
			}
		}

		if (bSuccess)
		{
			Action.OutputLinks[0].bHasImpulse = true;
		}
		else
		{
			Action.OutputLinks[1].bHasImpulse = true;
		}
	}
}

defaultproperties
{
	Begin Object Class=UIScrollbar Name=HorzScrollbarTemplate
		ScrollbarOrientation=UIORIENT_Horizontal
		OnScrollActivity=ScrollRegion
		OnClickedScrollZone=ScrollZoneClicked
		PrivateFlags=970
		bHidden=true
	End Object
	ScrollbarHorizontal=HorzScrollbarTemplate

	Begin Object Class=UIScrollbar Name=VertScrollbarTemplate
		OnScrollActivity=ScrollRegion
		OnClickedScrollZone=ScrollZoneClicked
		PrivateFlags=970
		bHidden=true
	End Object
	ScrollbarVertical=VertScrollbarTemplate

	Begin Object Name=WidgetEventComponent
	End Object
	EventProvider=WidgetEventComponent

	HorizontalClientRegion=(ScaleType=UIEXTENTEVAL_Pixels,Orientation=UIORIENT_Horizontal)
	VerticalClientRegion=(ScaleType=UIEXTENTEVAL_Pixels,Orientation=UIORIENT_Vertical)
	bRefreshScrollbars=true
	bRecalculateClientRegion=true
	PrimaryStyle=(DefaultStyleTag="DefaultImageStyle",RequiredStyleClass=class'UIStyle_Image')
	bSupportsPrimaryStyle=false
}
