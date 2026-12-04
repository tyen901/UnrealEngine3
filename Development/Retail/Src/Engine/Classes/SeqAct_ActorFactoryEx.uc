class SeqAct_ActorFactoryEx extends SeqAct_ActorFactory
	native(Sequence);

cpptext
{
	virtual void UpdateDynamicLinks();
	virtual void Spawned(UObject* NewSpawn);

protected:
	void UpdateSpawnOutputLinks(INT FixedOutputCount);
	INT FindOrAddSpawnVariableLink(const FString& LinkDesc);
	void RemoveStaleSpawnVariables(const TArray<INT>& ActiveLinks);
	FString AssignSpawnedVariable(UObject* NewSpawn);
	void ActivateSpawnedOutput(const FString& LinkName);
}

defaultproperties
{
	OutputLinks(2)=(LinkDesc="Spawned 1")
	VariableLinks.Empty
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Spawn Point",PropertyName=SpawnPoints,MinVars=1,MaxVars=255)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Object',LinkDesc="Spawned 1",bWriteable=true,MinVars=1,MaxVars=255)
	ObjName="Actor Factory Ex"
}
