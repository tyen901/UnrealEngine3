class UIDynamicDataProvider extends UIPropertyDataProvider
	native
	transient
	abstract;

var const class DataClass;
var const transient Object DataSource;

native final function bool BindProviderInstance(Object DataSourceInstance);

native final function bool UnbindProviderInstance();

event ProviderInstanceBound(Object DataSourceInstance);

event ProviderInstanceUnbound(Object DataSourceInstance);

event bool IsValidDataSourceClass(class PotentialDataSourceClass)
{
	return true;
}

final function Object GetDataSource()
{
	return DataSource;
}

function bool CleanupDataProvider()
{
	return UnbindProviderInstance();
}
