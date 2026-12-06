class UIDynamicFieldProvider extends UIDataProvider
	native(UIPrivate)
	config(UI)
	perobjectconfig
	nontransient;

var const config array<UIProviderScriptFieldValue> PersistentDataFields;
var const transient array<UIProviderScriptFieldValue> RuntimeDataFields;
var native const Map_Mirror PersistentCollectionData{TMap<FName,TMap<FName,TArray<FString> > >};
var native const transient Map_Mirror RuntimeCollectionData{TMap<FName,TMap<FName,TArray<FString> > >};

native function InitializeRuntimeFields();
native final function bool AddField(name FieldName, optional EUIDataProviderFieldType FieldType=DATATYPE_Property, optional bool bPersistent, optional out int out_InsertPosition);
native final function bool RemoveField(name FieldName);
native final function int FindFieldIndex(name FieldName, optional bool bSearchPersistentFields);
native final function bool ClearFields(optional bool bReinitializeRuntimeFields=true);
native final function bool GetField(name FieldName, out UIProviderScriptFieldValue out_Field);
native final function bool SetField(name FieldName, const out UIProviderScriptFieldValue FieldValue, optional bool bChangeExistingOnly=true);
native final function SavePersistentProviderData();
native final function bool GetCollectionValueSchema(name FieldName, out array<name> out_CellTagArray, optional bool bPersistent);
native final function bool GetCollectionValueArray(name FieldName, out array<string> out_DataValueArray, optional bool bPersistent, optional name CellTag);
native final function bool SetCollectionValueArray(name FieldName, const out array<string> CollectionValues, optional bool bClearExisting=true, optional int InsertIndex=INDEX_NONE, optional bool bPersistent, optional name CellTag);
native final function bool InsertCollectionValue(name FieldName, const out string NewValue, optional int InsertIndex=INDEX_NONE, optional bool bPersistent, optional bool bAllowDuplicateValues, optional name CellTag);
native final function bool RemoveCollectionValue(name FieldName, const out string ValueToRemove, optional bool bPersistent, optional name CellTag);
native final function bool RemoveCollectionValueByIndex(name FieldName, int ValueIndex, optional bool bPersistent, optional name CellTag);
native final function bool ReplaceCollectionValue(name FieldName, const out string CurrentValue, const out string NewValue, optional bool bPersistent, optional name CellTag);
native final function bool ReplaceCollectionValueByIndex(name FieldName, int ValueIndex, const out string NewValue, optional bool bPersistent, optional name CellTag);
native final function bool ClearCollectionValueArray(name FieldName, optional bool bPersistent, optional name CellTag);
native final function bool GetCollectionValue(name FieldName, int ValueIndex, out string out_Value, optional bool bPersistent, optional name CellTag);
native final function int FindCollectionValueIndex(name FieldName, const out string ValueToFind, optional bool bPersistent, optional name CellTag);

defaultproperties
{
	WriteAccessType=ACCESS_WriteAll
}
