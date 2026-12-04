IMPLEMENT_CLASS(USeqEvent_GetInventory);

UBOOL USeqEvent_GetInventory::CheckActivate(AActor* InOriginator, AActor* InInstigator, UBOOL bTest,
	TArray<INT>* ActivateIndices, UBOOL bPushTop)
{
	const UBOOL bActivated = Super::CheckActivate(InOriginator, InInstigator, bTest, ActivateIndices, bPushTop);
	if (!bActivated || !bEnabled || bTest)
	{
		return bActivated;
	}

	AInventory* Inventory = Cast<AInventory>(InInstigator);
	if (Inventory == NULL)
	{
		return FALSE;
	}

	TArray<UObject**> InventoryVariables;
	GetObjectVars(InventoryVariables, TEXT("Inventory"));
	for (INT VariableIndex = 0; VariableIndex < InventoryVariables.Num(); ++VariableIndex)
	{
		*InventoryVariables(VariableIndex) = Inventory;
	}
	return bActivated;
}
