interface UIDataStorePublisher extends UIDataStoreSubscriber
	native(inherit);

native function bool SaveSubscriberValue(out array<UIDataStore> out_BoundDataStores, optional int BindingIndex);
