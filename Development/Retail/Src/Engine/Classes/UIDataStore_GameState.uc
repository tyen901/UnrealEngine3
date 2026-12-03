class UIDataStore_GameState extends UIDataStore
	native(UIPrivate)
	abstract;

delegate OnRefreshDataFieldValue();

function bool NotifyGameSessionEnded()
{
	return true;
}
