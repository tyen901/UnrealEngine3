// Physical export ownership remains available after the loader detaches forced objects.

namespace UE3::RetailEditor
{
struct FPackedDonorExport
{
	ULinkerLoad* Linker = NULL;
	INT ExportIndex = INDEX_NONE;
	UObject* Source = NULL;
	UPackage* LogicalOwner = NULL;
	FName LogicalName = NAME_None;

	// The outer BeginLoad must still be open: EndLoad dissociates forced exports.
	static UBOOL Capture(ULinkerLoad& Physical, INT Index, FPackedDonorExport& Out)
	{
		if (!Physical.ExportMap.IsValidIndex(Index) || !(Physical.Summary.PackageFlags & PKG_Cooked))
			return FALSE;
		const FObjectExport& Export = Physical.ExportMap(Index);
		UObject* Source = Export._Object;
		if (!Source || Source->GetFName() != Export.ObjectName ||
			Source->GetClass()->GetFName() != Physical.GetExportClassName(Index) ||
			Source->GetClass()->GetOutermost()->GetFName() != Physical.GetExportClassPackage(Index))
			return FALSE;
		if ((!Export.HasAnyFlags(EF_ForcedExport) || !Source->IsA(UPackage::StaticClass())) &&
			(Source->GetLinker() != &Physical || Source->GetLinkerIndex() != Index))
			return FALSE;
		Out.Linker = &Physical;
		Out.ExportIndex = Index;
		Out.Source = Source;
		Out.LogicalOwner = Source->GetOutermost();
		Out.LogicalName = Out.LogicalOwner->GetFName();
		return TRUE;
	}
};
}
