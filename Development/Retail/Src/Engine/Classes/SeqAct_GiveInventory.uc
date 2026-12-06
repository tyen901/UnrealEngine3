class SeqAct_GiveInventory extends SequenceAction
	hidecategories(Object);

var() array< Class<Inventory> > InventoryList;
var() bool bClearExisting;

defaultproperties
{
	ObjName="Give Inventory"
	ObjCategory="Pawn"
}
