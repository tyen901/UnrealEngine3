class Component extends Object
	native
	abstract;

var native const class TemplateOwnerClass;
var native const name TemplateName;

cpptext
{

	void LinkToSourceDefaultObject(UComponent* OriginalComponent, UClass* OwnerClass, FName ComponentName = NAME_None);

	void PreSerialize(FArchive& Ar);

	UComponent* ResolveSourceDefaultObject();

	FName GetInstanceMapName() const;

	UBOOL IsInstanced() const;

	virtual UBOOL AreNativePropertiesIdenticalTo( UComponent* Other ) const;

	virtual UBOOL GetNativePropertyValues( TMap<FString,FString>& out_PropertyValues, DWORD ExportFlags=0 ) const;

	virtual UBOOL IsPendingKill() const;

	virtual UBOOL IsAComponent() const
	{
		return TRUE;
	}
}
