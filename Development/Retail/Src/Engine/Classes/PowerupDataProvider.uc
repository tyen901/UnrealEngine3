class PowerupDataProvider extends InventoryDataProvider
	native(UIPrivate)
	transient
	hidecategories(Object,UIRoot);

event bool IsValidDataSourceClass(class PotentialDataSourceClass)
{
	local bool bResult;
	bResult = Super.IsValidDataSourceClass(PotentialDataSourceClass);
	if (bResult)
	{
		bResult = !ClassIsChildOf(PotentialDataSourceClass, class'Weapon');
	}
	return bResult;
}

defaultproperties
{
	DataClass=class'Inventory'
}
