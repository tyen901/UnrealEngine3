class SceneDataStore extends UIDataStore
	native(UIPrivate)
	implements(UIListElementProvider, UIListElementCellProvider)
	nontransient;

var const transient UIScene OwnerScene;
var UIDynamicFieldProvider SceneDataProvider;

final function bool AddField(name FieldName, optional EUIDataProviderFieldType FieldType=DATATYPE_Property, optional bool bPersistent, optional out int out_InsertPosition)
{
	if (SceneDataProvider != None)
	{
		return SceneDataProvider.AddField(FieldName, FieldType, bPersistent, out_InsertPosition);
	}
	return false;
}

final function bool RemoveField(name FieldName)
{
	if (SceneDataProvider != None)
	{
		return SceneDataProvider.RemoveField(FieldName);
	}
	return false;
}

final function int FindFieldIndex(name FieldName, optional bool bSearchPersistentFields)
{
	if (SceneDataProvider != None)
	{
		return SceneDataProvider.FindFieldIndex(FieldName, bSearchPersistentFields);
	}
	return INDEX_NONE;
}

final function bool ClearFields(optional bool bReinitializeRuntimeFields=true)
{
	if (SceneDataProvider != None)
	{
		return SceneDataProvider.ClearFields(bReinitializeRuntimeFields);
	}
	return false;
}

final function bool GetCollectionValueArray(name FieldName, out array<string> out_DataValueArray, optional bool bPersistent, optional name CellTag)
{
	if (SceneDataProvider != None)
	{
		return SceneDataProvider.GetCollectionValueArray(FieldName, out_DataValueArray, bPersistent, CellTag);
	}
	return false;
}

final function bool SetCollectionValueArray(name FieldName, const out array<string> CollectionValues, optional bool bClearExisting=true, optional int InsertIndex=INDEX_NONE, optional bool bPersistent, optional name CellTag)
{
	if (SceneDataProvider != None)
	{
		return SceneDataProvider.SetCollectionValueArray(FieldName, CollectionValues, bClearExisting, InsertIndex, bPersistent, CellTag);
	}
	return false;
}

final function bool InsertCollectionValue(name FieldName, const out string NewValue, optional int InsertIndex=INDEX_NONE, optional bool bPersistent, optional bool bAllowDuplicateValues, optional name CellTag)
{
	if (SceneDataProvider != None)
	{
		return SceneDataProvider.InsertCollectionValue(FieldName, NewValue, InsertIndex, bPersistent, bAllowDuplicateValues, CellTag);
	}
	return false;
}

final function bool RemoveCollectionValue(name FieldName, const out string ValueToRemove, optional bool bPersistent, optional name CellTag)
{
	if (SceneDataProvider != None)
	{
		return SceneDataProvider.RemoveCollectionValue(FieldName, ValueToRemove, bPersistent, CellTag);
	}
	return false;
}

final function bool RemoveCollectionValueByIndex(name FieldName, int ValueIndex, optional bool bPersistent, optional name CellTag)
{
	if (SceneDataProvider != None)
	{
		return SceneDataProvider.RemoveCollectionValueByIndex(FieldName, ValueIndex, bPersistent, CellTag);
	}
	return false;
}

final function bool ReplaceCollectionValue(name FieldName, const out string CurrentValue, const out string NewValue, optional bool bPersistent, optional name CellTag)
{
	if (SceneDataProvider != None)
	{
		return SceneDataProvider.ReplaceCollectionValue(FieldName, CurrentValue, NewValue, bPersistent, CellTag);
	}
	return false;
}

final function bool ReplaceCollectionValueByIndex(name FieldName, int ValueIndex, const out string NewValue, optional bool bPersistent, optional name CellTag)
{
	if (SceneDataProvider != None)
	{
		return SceneDataProvider.ReplaceCollectionValueByIndex(FieldName, ValueIndex, NewValue, bPersistent, CellTag);
	}
	return false;
}

final function bool ClearCollectionValueArray(name FieldName, optional bool bPersistent, optional name CellTag)
{
	if (SceneDataProvider != None)
	{
		return SceneDataProvider.ClearCollectionValueArray(FieldName, bPersistent, CellTag);
	}
	return false;
}

final function bool GetCollectionValue(name FieldName, int ValueIndex, out string out_Value, optional bool bPersistent, optional name CellTag)
{
	if (SceneDataProvider != None)
	{
		return SceneDataProvider.GetCollectionValue(FieldName, ValueIndex, out_Value, bPersistent, CellTag);
	}
	return false;
}

final function int FindCollectionValueIndex(name FieldName, const out string ValueToFind, optional bool bPersistent, optional name CellTag)
{
	if (SceneDataProvider != None)
	{
		return SceneDataProvider.FindCollectionValueIndex(FieldName, ValueToFind, bPersistent, CellTag);
	}
	return INDEX_NONE;
}

defaultproperties
{
	Tag=SCENE_DATASTORE_TAG
}
