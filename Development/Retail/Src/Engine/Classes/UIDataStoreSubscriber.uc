interface UIDataStoreSubscriber
	dependsOn(UIRoot)
	native(UIPrivate);

native function SetDataStoreBinding(string MarkupText, optional int BindingIndex);

native function string GetDataStoreBinding(optional int BindingIndex);

native function bool RefreshSubscriberValue(optional int BindingIndex);

native function NotifyDataStoreValueUpdated(UIDataStore SourceDataStore, bool bValuesInvalidated, name PropertyTag, UIDataProvider SourceProvider, int ArrayIndex);

native function GetBoundDataStores(out array<UIDataStore> out_BoundDataStores);

native function ClearBoundDataStores();
