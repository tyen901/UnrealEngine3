class UIDataStore extends UIDataProvider
	native(UIPrivate)
	abstract;

var name Tag;
var array<delegate<OnDataStoreValueUpdated> > RefreshSubscriberNotifies;

delegate OnDataStoreValueUpdated(UIDataStore SourceDataStore, bool bValuesInvalidated, name PropertyTag, UIDataProvider SourceProvider, int ArrayIndex);

event Registered(LocalPlayer PlayerOwner);
event Unregistered(LocalPlayer PlayerOwner);

event SubscriberAttached(UIDataStoreSubscriber Subscriber)
{
	local int SubscriberNotifyIndex;

	if (Subscriber!=None)
	{
		SubscriberNotifyIndex=RefreshSubscriberNotifies.Find(Subscriber.NotifyDataStoreValueUpdated);
		if (SubscriberNotifyIndex==INDEX_NONE)
		{
			SubscriberNotifyIndex=RefreshSubscriberNotifies.Length;
			RefreshSubscriberNotifies[SubscriberNotifyIndex]=Subscriber.NotifyDataStoreValueUpdated;
		}
	}
}

event SubscriberDetached(UIDataStoreSubscriber Subscriber)
{
	local int SubscriberNotifyIndex;

	if (Subscriber!=None)
	{
		SubscriberNotifyIndex=RefreshSubscriberNotifies.Find(Subscriber.NotifyDataStoreValueUpdated);
		if (SubscriberNotifyIndex!=INDEX_NONE)
		{
			RefreshSubscriberNotifies.Remove(SubscriberNotifyIndex,1);
		}
	}
}

function bool NotifyGameSessionEnded();

event RefreshSubscribers(optional name PropertyTag, optional bool bInvalidateValues=true, optional UIDataProvider SourceProvider, optional int ArrayIndex=INDEX_NONE)
{
	local int Idx;
	local delegate<OnDataStoreValueUpdated> Subscriber;
	local array<delegate<OnDataStoreValueUpdated> > SubscriberArrayCopy;

	SubscriberArrayCopy.Length=RefreshSubscriberNotifies.Length;
	for (Idx=0; Idx<SubscriberArrayCopy.Length; Idx++)
	{
		SubscriberArrayCopy[Idx]=RefreshSubscriberNotifies[Idx];
	}

	for (Idx=0; Idx<SubscriberArrayCopy.Length; Idx++)
	{
		Subscriber=SubscriberArrayCopy[Idx];
		Subscriber(Self,bInvalidateValues,PropertyTag,SourceProvider,ArrayIndex);
	}
}

native function OnCommit();

final function DataStoreClient GetDataStoreClient()
{
	return class'UIInteraction'.static.GetDataStoreClient();
}
