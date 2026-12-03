interface UIStyleResolver
	native(UserInterface);

native function name GetStyleResolverTag();
native function bool SetStyleResolverTag(name NewResolverTag);
native function bool NotifyResolveStyle(UISkin ActiveSkin, bool bClearExistingValue,
	optional UIState CurrentMenuState, optional const out name StylePropertyName);
