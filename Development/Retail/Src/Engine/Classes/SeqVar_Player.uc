class SeqVar_Player extends SeqVar_Object
	native(Sequence);

var transient array<Object> Players;
var() bool bAllPlayers;
var() int PlayerIdx;

cpptext
{
	virtual UObject** GetObjectRef(INT Index) override;

	virtual FString GetValueStr() override
	{
		return bAllPlayers ? FString(TEXT("All Players")) : FString::Printf(TEXT("Player %d"), PlayerIdx);
	}

	virtual UBOOL SupportsProperty(UProperty* Property) override { return FALSE; }
}

function Object GetObjectValue()
{
	local PlayerController PC;

	PC = PlayerController(ObjValue);
	if (PC == None)
	{
		foreach GetWorldInfo().AllControllers(class'PlayerController', PC)
		{
			ObjValue = PC;
			break;
		}
	}
	return PC.Pawn != None ? PC.Pawn : PC;
}

defaultproperties
{
	bAllPlayers=True
	SupportedClasses=(class'Controller',class'Pawn')
	ObjName="Player"
}
