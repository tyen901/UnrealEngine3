class SeqAct_ActorFactory extends SeqAct_Latent
	native(Sequence);

enum EPointSelection
{
	PS_Normal,
	PS_Random,
	PS_Reverse
};

var() bool bEnabled;
var bool bIsSpawning;
var() bool bCheckSpawnCollision;
var() export editinline ActorFactory Factory;
var() EPointSelection PointSelection;
var() array<Actor> SpawnPoints;
var() int SpawnCount;
var() float SpawnDelay;
var int LastSpawnIdx;
var int SpawnedCount;
var float RemainingDelay;

cpptext
{
	virtual void Activated();
	virtual UBOOL UpdateOp(FLOAT DeltaTime);
	virtual void DeActivated();
	virtual void Spawned(UObject* NewSpawn);

protected:
	void OrderSpawnPoints();

public:
	void CheckToggle();
}

defaultproperties
{
	bEnabled=true
	bCheckSpawnCollision=true
	SpawnCount=1
	SpawnDelay=0.5
	LastSpawnIdx=-1
	InputLinks(0)=(LinkDesc="Spawn Actor")
	InputLinks(1)=(LinkDesc="Enable")
	InputLinks(2)=(LinkDesc="Disable")
	InputLinks(3)=(LinkDesc="Toggle")
	VariableLinks.Empty
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Spawn Point",PropertyName=SpawnPoints,MinVars=1,MaxVars=255)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Object',LinkDesc="Spawned",bWriteable=true,MinVars=0,MaxVars=255)
	VariableLinks(2)=(ExpectedType=class'SeqVar_Int',LinkDesc="Spawn Count",PropertyName=SpawnCount,MinVars=1,MaxVars=255)
	ObjName="Actor Factory"
	ObjCategory="Actor"
}
