class UIOptionList extends UIOptionListBase
	native(UIPrivate)
	placeable;

var private transient int CurrentIndex;
var private transient UIListElementProvider DataProvider;

native final function bool GetListValue(int ListIndex, out string OutValue);
native function SetPrevValue();
native function SetNextValue();
native function int GetCurrentIndex();
native function SetCurrentIndex(int NewIndex);

protected final function OnSetListIndex(UIAction_SetListIndex Action)
{
	local int OutputLinkIndex;

	if (Action != None)
	{
		SetCurrentIndex(Action.NewIndex);
		if (GetCurrentIndex() != Action.NewIndex)
		{
			OutputLinkIndex = 1;
		}
		if (!Action.OutputLinks[OutputLinkIndex].bDisabled)
		{
			Action.OutputLinks[OutputLinkIndex].bHasImpulse = true;
		}
	}
}
