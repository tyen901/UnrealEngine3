class UIDataStorePublisher extends UIDataStoreSubscriber
	abstract
	native;

native function bool SaveSubscriberValue(out array<UIDataStore> out_BoundDataStores, optional int BindingIndex);
