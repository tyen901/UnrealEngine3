#include "../Inc/PackageUtilityWorkers.h"

namespace
{
FString PackageResourceName(ULinkerLoad& Linker, PACKAGE_INDEX Index)
{
	if (Index > ROOTPACKAGE_INDEX)
		return Linker.ExportMap(Index - 1).ObjectName.ToString();
	if (IS_IMPORT_INDEX(Index))
		return Linker.ImportMap(-Index - 1).ObjectName.ToString();
	return FString();
}

FString PackageResourceFullName(ULinkerLoad& Linker, PACKAGE_INDEX Index)
{
	if (Index > ROOTPACKAGE_INDEX)
		return Linker.GetExportFullName(Index - 1);
	if (IS_IMPORT_INDEX(Index))
		return Linker.GetImportFullName(-Index - 1);
	return FString();
}

PACKAGE_INDEX OutermostPackageResource(ULinkerLoad& Linker, PACKAGE_INDEX Index)
{
	PACKAGE_INDEX Root = ROOTPACKAGE_INDEX;
	while (Index != ROOTPACKAGE_INDEX)
	{
		Root = Index;
		Index = IS_IMPORT_INDEX(Index) ? Linker.ImportMap(-Index - 1).OuterIndex
			: Linker.ExportMap(Index - 1).OuterIndex;
	}
	return Root;
}

void ReportPackageDependencyClosure(ULinkerLoad& Linker, INT Index, UBOOL bImport)
{
	GWarn->Log(TEXT("\t\t  All Depends:"));
	if (Linker.Summary.PackageFlags & PKG_Cooked)
	{
		GWarn->Log(TEXT("\t\t\t  Skipping (Cooked package)"));
		return;
	}

	TSet<FDependencyRef> Dependencies;
	if (bImport)
		Linker.GatherImportDependencies(Index, Dependencies);
	else
		Linker.GatherExportDependencies(Index, Dependencies);
	INT Row = 0;
	for (TSet<FDependencyRef>::TConstIterator It(Dependencies); It; ++It)
	{
		const FDependencyRef& Ref = *It;
		GWarn->Logf(TEXT("\t\t\t%i) %s"), Row++, *Ref.Linker->GetExportFullName(Ref.ExportIndex));
	}
}

void ReportPackageImports(ULinkerLoad& Linker, DWORD InfoFlags)
{
	const FName LinkerName = Linker.LinkerRoot->GetFName();
	const UBOOL bShowImports = (InfoFlags & PKGINFO_Imports) != 0;
	if (bShowImports)
	{
		GWarn->Log(TEXT("--------------------------------------------"));
		GWarn->Log(TEXT("Import Map"));
		GWarn->Log(TEXT("=========="));
	}

	TArray<FName> DependentPackages;
	for (INT Index = 0; Index < Linker.ImportMap.Num(); ++Index)
	{
		const FObjectImport& Import = Linker.ImportMap(Index);
		const PACKAGE_INDEX RootIndex = OutermostPackageResource(Linker, Import.OuterIndex);
		FName PackageName = NAME_None;
		if (IS_IMPORT_INDEX(RootIndex))
			PackageName = Linker.ImportMap(-RootIndex - 1).ObjectName;
		else if (RootIndex > ROOTPACKAGE_INDEX)
			PackageName = Linker.ExportMap(RootIndex - 1).ObjectName;

		if (bShowImports)
		{
			GWarn->Log(TEXT("\t*************************"));
			GWarn->Logf(TEXT("\tImport %d: '%s'"), Index, *Import.ObjectName.ToString());
			GWarn->Logf(TEXT("\t\t       Outer: '%s' (%d)"), *PackageResourceName(Linker, Import.OuterIndex), Import.OuterIndex);
			GWarn->Logf(TEXT("\t\t     Package: '%s'"), *PackageName.ToString());
			GWarn->Logf(TEXT("\t\t       Class: '%s'"), *Import.ClassName.ToString());
			GWarn->Logf(TEXT("\t\tClassPackage: '%s'"), *Import.ClassPackage.ToString());
			GWarn->Logf(TEXT("\t\t     XObject: %s"), Import.XObject ? TEXT("VALID") : TEXT("NULL"));
			GWarn->Logf(TEXT("\t\t SourceIndex: %d"), Import.SourceIndex);
			if (InfoFlags & PKGINFO_Depends)
				ReportPackageDependencyClosure(Linker, Index, TRUE);
		}

		if (PackageName == NAME_None && Import.ClassName == NAME_Package && Import.ClassPackage == NAME_Core)
			PackageName = Import.ObjectName;
		if (PackageName != NAME_None && PackageName != LinkerName)
			DependentPackages.AddUniqueItem(PackageName);
		if (Import.ClassPackage != NAME_None && Import.ClassPackage != LinkerName)
			DependentPackages.AddUniqueItem(Import.ClassPackage);
	}

	if (DependentPackages.Num())
	{
		GWarn->Log(TEXT("--------------------------------------------"));
		warnf(TEXT("\tPackages referenced by %s:"), *LinkerName.ToString());
		for (INT Index = 0; Index < DependentPackages.Num(); ++Index)
			warnf(TEXT("\t\t%i) %s"), Index, *DependentPackages(Index).ToString());
	}
}

void ReportPackageExports(ULinkerLoad& Linker, DWORD InfoFlags, UBOOL bHideOffsets)
{
	GWarn->Log(TEXT("--------------------------------------------"));
	GWarn->Log(TEXT("Export Map"));
	GWarn->Log(TEXT("=========="));

	for (INT Index = 0; Index < Linker.ExportMap.Num(); ++Index)
	{
		const FObjectExport& Export = Linker.ExportMap(Index);
		const FString ClassName = Linker.GetExportClassName(Index).ToString();
		if (InfoFlags & PKGINFO_Compact)
		{
			warnf(TEXT("  %8i %10i %32s %s"), Index, Export.SerialSize, *ClassName, *Export.ObjectName.ToString());
			continue;
		}

		FString ForcedExport;
		if ((Linker.Summary.PackageFlags & PKG_Cooked) && Export.HasAnyFlags(EF_ForcedExport))
		{
			const PACKAGE_INDEX Root = OutermostPackageResource(Linker, Export.OuterIndex);
			ForcedExport = Root == ROOTPACKAGE_INDEX ? TEXT(" [** FORCED **]")
				: FString::Printf(TEXT(" [** FORCED: '%s' (%i)]"), *PackageResourceName(Linker, Root), Root - 1);
		}
		GWarn->Log(TEXT("\t*************************"));
		GWarn->Logf(TEXT("\tExport %d: '%s'%s"), Index, *Export.ObjectName.ToString(), *ForcedExport);
		GWarn->Logf(TEXT("\t\t         Class: '%s' (%i)"), *ClassName, Export.ClassIndex);
		GWarn->Logf(TEXT("\t\t        Parent: '%s' (%d)"), *PackageResourceName(Linker, Export.SuperIndex), Export.SuperIndex);
		GWarn->Logf(TEXT("\t\t         Outer: '%s' (%d)"), *PackageResourceName(Linker, Export.OuterIndex), Export.OuterIndex);
		GWarn->Logf(TEXT("\t\t     Archetype: '%s' (%d)"), *PackageResourceName(Linker, Export.ArchetypeIndex), Export.ArchetypeIndex);
		GWarn->Logf(TEXT("\t\t      Pkg Guid: %s"), *Export.PackageGuid.String());
		GWarn->Logf(TEXT("\t\t   ObjectFlags: 0x%016I64X"), Export.ObjectFlags);
		GWarn->Logf(TEXT("\t\t          Size: %d"), Export.SerialSize);
		if (!bHideOffsets)
			GWarn->Logf(TEXT("\t\t      Offset: %d"), Export.SerialOffset);
		GWarn->Logf(TEXT("\t\t       _Object: %s"), Export._Object ? TEXT("VALID") : TEXT("NULL"));
		if (!bHideOffsets)
			GWarn->Logf(TEXT("\t\t    _iHashNext: %d"), Export._iHashNext);
		GWarn->Logf(TEXT("\t\t   ExportFlags: %X"), Export.ExportFlags);

		if (Export.ComponentMap.Num())
		{
			GWarn->Log(TEXT("\t\t  ComponentMap:"));
			INT Row = 0;
			for (TMap<FName, INT>::TConstIterator It(Export.ComponentMap); It; ++It)
				GWarn->Logf(TEXT("\t\t\t%i) %s (%i)"), Row++, *It.Key().ToString(), It.Value());
		}
		if ((InfoFlags & PKGINFO_Depends) && Linker.DependsMap.IsValidIndex(Index))
		{
			GWarn->Log(TEXT("\t\t  DependsMap:"));
			if (Linker.Summary.PackageFlags & PKG_Cooked)
			{
				GWarn->Log(TEXT("\t\t\t  Skipping (Cooked package)"));
			}
			else
			{
				const TArray<INT>& Depends = Linker.DependsMap(Index);
				for (INT Row = 0; Row < Depends.Num(); ++Row)
					GWarn->Logf(TEXT("\t\t\t%i) %s (%i)"), Row, *PackageResourceFullName(Linker, Depends(Row)), Depends(Row));
				ReportPackageDependencyClosure(Linker, Index, FALSE);
			}
		}
	}
}
}

void FPkgInfoReporter_Log::GeneratePackageReport(ULinkerLoad* InLinker)
{
	SetLinker(InLinker);
	if (PackageCount++ > 0)
		warnf(TEXT(""));

	const FPackageFileSummary& Summary = Linker->Summary;
	GWarn->Log(TEXT("********************************************"));
	GWarn->Logf(TEXT("Package '%s' Summary"), *Linker->LinkerRoot->GetName());
	GWarn->Log(TEXT("--------------------------------------------"));
	GWarn->Logf(TEXT("\t         Filename: %s"), *Linker->Filename);
	GWarn->Logf(TEXT("\t     File Version: %i"), Linker->Ver());
	GWarn->Logf(TEXT("\t   Engine Version: %d"), Summary.EngineVersion);
	GWarn->Logf(TEXT("\t   Cooker Version: %d"), Summary.CookedContentVersion);
	GWarn->Logf(TEXT("\t     PackageFlags: %X"), Summary.PackageFlags);
	GWarn->Logf(TEXT("\t        NameCount: %d"), Summary.NameCount);
	GWarn->Logf(TEXT("\t       NameOffset: %d"), Summary.NameOffset);
	GWarn->Logf(TEXT("\t      ImportCount: %d"), Summary.ImportCount);
	GWarn->Logf(TEXT("\t     ImportOffset: %d"), Summary.ImportOffset);
	GWarn->Logf(TEXT("\t      ExportCount: %d"), Summary.ExportCount);
	GWarn->Logf(TEXT("\t     ExportOffset: %d"), Summary.ExportOffset);
	GWarn->Logf(TEXT("\tCompression Flags: %X"), Summary.CompressionFlags);
	GWarn->Logf(TEXT("\t             Guid: %s"), *Summary.Guid.String());
	GWarn->Log(TEXT("\t      Generations:"));
	for (INT Index = 0; Index < Summary.Generations.Num(); ++Index)
	{
		const FGenerationInfo& Row = Summary.Generations(Index);
		GWarn->Logf(TEXT("\t\t\t%d) ExportCount=%d, NameCount=%d, NetObjectCount=%d"),
			Index, Row.ExportCount, Row.NameCount, Row.NetObjectCount);
	}
	if (InfoFlags & PKGINFO_Chunks)
	{
		GWarn->Log(TEXT("--------------------------------------------"));
		GWarn->Log(TEXT("Compression Chunks"));
		GWarn->Log(TEXT("=========="));
		for (INT Index = 0; Index < Summary.CompressedChunks.Num(); ++Index)
		{
			const FCompressedChunk& Chunk = Summary.CompressedChunks(Index);
			GWarn->Log(TEXT("\t*************************"));
			GWarn->Logf(TEXT("\tChunk %d:"), Index);
			GWarn->Logf(TEXT("\t\tUncompressedOffset: %d"), Chunk.UncompressedOffset);
			GWarn->Logf(TEXT("\t\t  UncompressedSize: %d"), Chunk.UncompressedSize);
			GWarn->Logf(TEXT("\t\t  CompressedOffset: %d"), Chunk.CompressedOffset);
			GWarn->Logf(TEXT("\t\t    CompressedSize: %d"), Chunk.CompressedSize);
		}
	}
	if (InfoFlags & PKGINFO_Names)
	{
		GWarn->Log(TEXT("--------------------------------------------"));
		GWarn->Log(TEXT("Name Map"));
		GWarn->Log(TEXT("========"));
		for (INT Index = 0; Index < Linker->NameMap.Num(); ++Index)
		{
			const FName& Name = Linker->NameMap(Index);
			GWarn->Logf(TEXT("\t%d: Name '%s' Index %d [Internal: %s, %d]"),
				Index, *Name.ToString(), Name.GetIndex(), *Name.GetNameString(), Name.GetNumber());
		}
	}

	if (InfoFlags != PKGINFO_Names)
		ReportPackageImports(*Linker, InfoFlags);
	if (InfoFlags & PKGINFO_Exports)
		ReportPackageExports(*Linker, InfoFlags, bHideOffsets);
}

INT UPkgInfoCommandlet::Main(const FString& Params)
{
	TArray<FString> Tokens, Switches;
	ParseCommandLine(*Params, Tokens, Switches);

	DWORD InfoFlags = PKGINFO_None;
	if (Switches.ContainsItem(TEXT("names")))   InfoFlags |= PKGINFO_Names;
	if (Switches.ContainsItem(TEXT("imports"))) InfoFlags |= PKGINFO_Imports;
	if (Switches.ContainsItem(TEXT("exports"))) InfoFlags |= PKGINFO_Exports;
	if (Switches.ContainsItem(TEXT("simple")))  InfoFlags |= PKGINFO_Compact;
	if (Switches.ContainsItem(TEXT("chunks")))  InfoFlags |= PKGINFO_Chunks;
	if (Switches.ContainsItem(TEXT("depends"))) InfoFlags |= PKGINFO_Depends;
	if (Switches.ContainsItem(TEXT("all")))
		InfoFlags |= PKGINFO_Names | PKGINFO_Imports | PKGINFO_Exports | PKGINFO_Chunks | PKGINFO_Depends;

	// Both Steam PC mode branches use the log reporter; do not treat the output token as a package.
	if (Switches.ContainsItem(TEXT("csv")))
	{
		for (INT Index = Tokens.Num() - 1; Index >= 0; --Index)
		{
			FString OutputFilename;
			if (Parse(*Tokens(Index), TEXT("OutputFilename="), OutputFilename))
			{
				Tokens.Remove(Index);
				break;
			}
		}
	}

	FPkgInfoReporter_Log Reporter(InfoFlags, Switches.ContainsItem(TEXT("HideOffsets")));
	for (INT Token = 0; Token < Tokens.Num(); ++Token)
	{
		TArray<FString> Files;
		ResolvePackageFiles(Tokens(Token), Files);
		for (INT File = 0; File < Files.Num(); ++File)
		{
			const FString& Filename = Files(File);
			const FString PackageName = FPackageFileCache::PackageFromPath(*Filename);
			if (UPackage* ExistingPackage = FindObject<UPackage>(NULL, *PackageName, TRUE))
				ResetLoaders(ExistingPackage);

			BeginLoad();
			ULinkerLoad* Linker = GetPackageLinker(NULL, *Filename, LOAD_NoVerify, NULL, NULL);
			EndLoad();
			if (Linker)
				Reporter.GeneratePackageReport(Linker);
			CollectGarbage(RF_Native);
		}
	}
	return 0;
}
