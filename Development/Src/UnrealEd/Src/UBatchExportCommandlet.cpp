/*=============================================================================
	UBatchExportCommandlet.cpp: Unreal file exporting commandlet.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "RetailMaterialInterchange.h"
#include "../Inc/BatchExportCommandlet.h"

namespace UE3::RetailEditor
{
void CreateAssetOnlyEngine();
void BindBatchT3DExporterDefaults();
}

void UBatchExportCommandlet::CreateCustomEngine()
{
	UE3::RetailEditor::CreateAssetOnlyEngine();
}
namespace UE3::RetailEditor
{
void WriteSelectedPackage(const FExportObjectInnerContext& Context, UPackage* Package,
	const TSet<UObject*>& Selected, FOutputDevice& Out);
}

namespace
{
class FTextFile : public FOutputDevice
{
public:
	FArchive& File;
	explicit FTextFile(FArchive& Ar) : File(Ar)
	{
		WORD BOM = UNICODE_BOM;
		File.Serialize(&BOM, sizeof(BOM));
	}
	void Serialize(const TCHAR* Text, EName) override
	{
		static_assert(sizeof(TCHAR) == 2);
		File.Serialize((void*)Text, appStrlen(Text) * sizeof(TCHAR));
	}
};

class FCarriedImports : public ULinkerLoad::FImportSource
{
	struct FSite { FString File; FName Owner; INT Export; };
	TMap<FName, TMap<INT, FSite> > Sources;
public:
	UBOOL Read(const FString& File)
	{
		FString Text, Line;
		if (!appLoadFileToString(Text, *File)) return FALSE;
		const TCHAR* Cursor = *Text;
		while (ParseLine(&Cursor, Line, TRUE))
		{
			if (!Line.Len()) continue;
			TArray<FString> Fields;
			Line.ParseIntoArray(&Fields, TEXT("\t"), FALSE);
			if (Fields.Num() != 5) return FALSE;
			const INT Import = -appAtoi(*Fields(1)) - 1, Export = appAtoi(*Fields(4)) - 1;
			if (Import < 0 || Export < 0) return FALSE;
			FSite Site = { Fields(2), FName(*Fields(3)), Export };
			Sources.FindOrAdd(FName(*Fields(0))).Set(Import, Site);
		}
		return TRUE;
	}
	UBOOL Bind(ULinkerLoad& Source, INT Index) const override
	{
		if (!(Source.Summary.PackageFlags & PKG_Cooked)) return FALSE;
		const TMap<INT, FSite>* Rows = Sources.Find(Source.LinkerRoot->GetFName());
		const FSite* Site = Rows ? Rows->Find(Index) : NULL;
		if (!Site) return FALSE;
		FObjectImport& Import = Source.ImportMap(Index);
		// The leaf's carrier supplies its outer chain. Loading a group from
		// another archive first can populate that namespace with a different
		// set of cooked objects before the leaf's archive is read.
		if (Import.ClassName == NAME_Package && Import.ClassPackage == NAME_Core)
			return FALSE;
		if (Import.SourceLinker && Import.SourceIndex != INDEX_NONE)
			return FALSE;
		ULinkerLoad* Donor = UObject::GetPackageLinker(NULL, *Site->File, LOAD_NoVerify | LOAD_PhysicalExports, NULL, NULL);
		if (Donor && Donor->ExportMap.IsValidIndex(Site->Export) &&
			Donor->GetExportClassName(Site->Export) == Import.ClassName &&
			Donor->GetExportClassPackage(Site->Export) == Import.ClassPackage)
		{
			INT Root = Site->Export;
			while (Donor->ExportMap(Root).OuterIndex > 0) Root = Donor->ExportMap(Root).OuterIndex - 1;
			FObjectExport& Package = Donor->ExportMap(Root);
			if (Package.HasAnyFlags(EF_ForcedExport) && Donor->GetExportClassName(Root) == NAME_Package &&
				(!Package._Object || Package._Object->GetFName() == Site->Owner))
			{
				Package.ObjectName = Site->Owner;
				if (Donor->GetExportPathName(Site->Export, NULL, TRUE) == Source.GetImportPathName(Index))
				{
					Donor->LoadFlags |= LOAD_PhysicalExports;
					Import.SourceLinker = Donor;
					Import.SourceIndex = Site->Export;
					return TRUE;
				}
			}
		}
		warnf(NAME_Error, TEXT("Invalid carrier for %s in %s: %s export %d"),
			*Source.GetImportFullName(Index), *Source.Filename, *Site->File, Site->Export + 1);
		Import.SourceLinker = NULL;
		Import.SourceIndex = INDEX_NONE;
		return TRUE;
	}
};

class FSelectedChildren : public FExportObjectInnerContext
{
	TSet<UObject*> Visited;
public:
	FSelectedChildren() : FExportObjectInnerContext(FALSE) {}
	void Add(UObject* Object, UPackage* Root)
	{
		while (Object != Root && !Visited.Contains(Object))
		{
			Visited.Add(Object);
			ObjectToInnerMap.FindOrAdd(Object->GetOuter()).AddItem(Object);
			Object = Object->GetOuter();
		}
	}
};

UBOOL ExportSelected(const FString& Physical, const FString& Plan, const FString& Directory)
{
	FString Text, Line, Owner, IndexString;
	if (!appLoadFileToString(Text, *Plan)) return FALSE;
	TMap<FString,TArray<INT> > Rows;
	const TCHAR* Cursor = *Text;
	while (ParseLine(&Cursor, Line, TRUE))
	{
		if (!Line.Len()) continue;
		if (!Line.Split(TEXT("\t"), &Owner, &IndexString) || !Owner.Len()) return FALSE;
		Rows.FindOrAdd(Owner).AddItem(appAtoi(*IndexString) - 1);
	}
	TMap<FString,TSet<UObject*> > Objects;
	TMap<FString,UPackage*> Packages;
	UBOOL OK = TRUE;
	{
		UObject::BeginLoad();
		ULinkerLoad* Linker = UObject::GetPackageLinker(NULL, *Physical, LOAD_NoVerify | LOAD_PhysicalExports, NULL, NULL);
		if (Linker)
		{
			// Name localized roots before constructing any object, so native
			// reconciliation cannot substitute the already loaded neutral asset.
			for (TMap<FString,TArray<INT> >::TIterator It(Rows); It && OK; ++It)
			{
				INT RootIndex = It.Value()(0);
				while (Linker->ExportMap.IsValidIndex(RootIndex) && Linker->ExportMap(RootIndex).OuterIndex > 0)
					RootIndex = Linker->ExportMap(RootIndex).OuterIndex - 1;
				if (!Linker->ExportMap.IsValidIndex(RootIndex)) { OK = FALSE; break; }
				FObjectExport& Root = Linker->ExportMap(RootIndex);
				if (Root.HasAnyFlags(EF_ForcedExport) && Linker->GetExportClassName(RootIndex) == NAME_Package)
					Root.ObjectName = FName(*It.Key());
			}
			UBOOL WritesSkeletalMesh = FALSE;
			for (TMap<FString,TArray<INT> >::TIterator It(Rows); It && OK; ++It)
			{
				TSet<UObject*>& Set = Objects.FindOrAdd(It.Key());
				for (INT J = 0; J < It.Value().Num(); ++J)
				{
					const INT I = It.Value()(J);
					if (!Linker->ExportMap.IsValidIndex(I)) { OK = FALSE; break; }
					UObject* Obj = Linker->GetExportObject(I);
					if (!Obj || Obj->IsA(UField::StaticClass()) || Obj->HasAnyFlags(RF_ClassDefaultObject) ||
						(Obj->GetClass() != UPackage::StaticClass() && (Obj->GetLinker() != Linker || Obj->GetLinkerIndex() != I)))
					{
						warnf(NAME_Error, TEXT("Cannot read physical export %s [%d] from its own linker"), *Physical, I + 1);
						OK = FALSE; break;
					}
					UPackage*& Root = Packages.FindOrAdd(It.Key());
					if ((Root && Root != Obj->GetOutermost()) || Obj->GetOutermost()->GetName() != It.Key()) { OK = FALSE; break; }
					Root = Obj->GetOutermost();
					Set.Add(Obj);
					WritesSkeletalMesh = WritesSkeletalMesh || Obj->IsA(USkeletalMesh::StaticClass());
				}
			}
			// FBX finds morph sets by BaseSkelMesh: the reference points towards the mesh.
			// Seed this asset class along with the selected rows; EndLoad serializes their
			// references and postloads the resulting graph without loading the whole carrier.
			if (OK && WritesSkeletalMesh)
			{
				const UClass* MorphClass = UMorphTargetSet::StaticClass();
				for (INT I = 0; I < Linker->ExportMap.Num(); ++I)
				{
					if (Linker->GetExportClassName(I) == MorphClass->GetFName() &&
						Linker->GetExportClassPackage(I) == MorphClass->GetOuter()->GetFName() &&
						!(Linker->ExportMap(I).ObjectFlags & RF_ClassDefaultObject))
						Linker->GetExportObject(I);
				}
			}
		}
		else OK = FALSE;
		UObject::EndLoad();
	}
	if (!OK) return FALSE;
	for (TMap<FString,TSet<UObject*> >::TIterator It(Objects); It; ++It)
	{
		UPackage* Pkg = Packages.FindRef(It.Key());
		FSelectedChildren Context;
		for (TSet<UObject*>::TIterator Obj(It.Value()); Obj; ++Obj) Context.Add(*Obj, Pkg);
		const FString Folder = Directory * It.Key();
		if (!GFileManager->MakeDirectory(*Folder, TRUE)) return FALSE;
		const FString Filename = Folder * (It.Key() + TEXT(".t3dpkg"));
		FArchive* File = GFileManager->CreateFileWriter(*Filename);
		if (!File) return FALSE;
		FTextFile Out(*File);
		TGuardValue<FString> Dest(UExporter::CurrentFilename, Filename);
		UE3::RetailEditor::WriteSelectedPackage(Context, Pkg, It.Value(), Out);
		OK = File->Close();
		delete File;
		if (!OK) return FALSE;
	}
	return TRUE;
}
}
#else
#include "UnrealEd.h"
#endif

/*-----------------------------------------------------------------------------
	UBatchExportCommandlet.
-----------------------------------------------------------------------------*/

INT UBatchExportCommandlet::Main( const FString& Params )
{
	const TCHAR* Parms = *Params;
	
	FString Pkg, Cls, Ext, Path;
#if UE3_RETAIL_TD
	if (!ParseToken(Parms, Pkg, 0) || !ParseToken(Parms, Cls, 0) || !ParseToken(Parms, Ext, 0))
	{
		warnf(NAME_Error, TEXT("Usage: BatchExport <package file> <class> <extension> [output directory]"));
		return 1;
	}
#else
	if( !ParseToken(Parms,Pkg,0) )
	{
		appErrorf(*LocalizeUnrealEd("Error_PackageFileNotSpecified"));
	}
	if( !ParseToken(Parms,Cls,0) )
	{
		appErrorf(*LocalizeUnrealEd("Error_ExporterNotSpecified"));
	}
	if( !ParseToken(Parms,Ext,0) )
	{
		appErrorf(*LocalizeUnrealEd("Error_FileExtensionNotSpecified"));
	}
#endif
	if( !ParseToken(Parms,Path,0) )
	{
		Path=TEXT(".");
	}
	if( Ext.Left(1)==TEXT(".") )
	{
		Ext = Ext.Mid(1);
	}

	UClass* Class = FindObject<UClass>(ANY_PACKAGE, *Cls);
	if (!Class)
	{
		warnf(NAME_Error, TEXT("Unknown export class %s"), *Cls);
		return 1;
	}

#if !UE3_RETAIL_TD
	warnf( TEXT("Loading package %s..."), *Pkg );
#endif
	#if UE3_RETAIL_TD
	TGuardValue<UBOOL> PreserveSourceKeys(UE3::RetailMaterialInterchange::Exporting,
		!appStricmp(*Ext, TEXT("T3D")) || !appStricmp(*Ext, TEXT("T3DPKG")));
	FString Plan, ImportsPath;
	FCarriedImports Imports;
	const UBOOL HasImports = Parse(Parms, TEXT("CarriedImports="), ImportsPath, FALSE);
	if (HasImports && !Imports.Read(ImportsPath))
	{
		warnf(NAME_Error, TEXT("Cannot read cooked import bindings: %s"), *ImportsPath);
		return 1;
	}
	TGuardValue<const ULinkerLoad::FImportSource*> ImportSource(ULinkerLoad::ImportSource, HasImports ? &Imports : NULL);
	if (Parse(Parms, TEXT("ForcedPlan="), Plan, FALSE))
	{
		const INT Errors = GWarn->Errors.Num();
		return ExportSelected(Pkg, Plan, Path) && Errors == GWarn->Errors.Num() ? 0 : 1;
	}
#endif
	UObject* Package = LoadPackage(NULL,*Pkg,LOAD_None);
	if (!Package)
	{
#if UE3_RETAIL_TD
		warnf(NAME_Error, TEXT("Could not load package %s"), *Pkg);
		return 1;
#else
		appErrorf( LocalizeSecure(LocalizeUnrealEd("Error_FailedToLoadPackage"), *Pkg) );
#endif
	}
	if( !GFileManager->MakeDirectory( *Path, 1 ) )
	{
#if !UE3_RETAIL_TD
		warnf( NAME_Warning, LocalizeSecure(LocalizeUnrealEd("Error_FailedToMakeDirectory"), *Path) );
#endif
		return 1;
	}

#if UE3_RETAIL_TD
	if (!appStricmp(*Ext, TEXT("T3D")) || !appStricmp(*Ext, TEXT("T3DPKG")))
		UE3::RetailEditor::BindBatchT3DExporterDefaults();

	// Snapshot matches before exporters allocate transient helper objects.
	TArray<UObject*> Objects;
	if (Package->IsA(Class) && !appStricmp(*Ext, TEXT("T3DPKG")))
	{
		Objects.AddItem(Package);
	}
	else
	{
		for (TObjectIterator<UObject> It; It; ++It)
		{
			if (It->IsA(Class) && It->IsIn(Package))
				Objects.AddItem(*It);
		}
	}
	if (!Objects.Num())
	{
		warnf(NAME_Error, TEXT("No %s objects in %s"), *Cls, *Pkg);
		return 1;
	}

	for (INT Index = 0; Index < Objects.Num(); ++Index)
	{
		UObject* Object = Objects(Index);
		FString Directory = Path;
		TArray<UObject*> Outers;
		for (UObject* Outer = Object->GetOuter(); Outer && Outer != Package; Outer = Outer->GetOuter())
			Outers.AddItem(Outer);
		for (INT OuterIndex = Outers.Num() - 1; OuterIndex >= 0; --OuterIndex)
			Directory = Directory * *Outers(OuterIndex)->GetName();
		if (!GFileManager->MakeDirectory(*Directory, TRUE))
		{
			warnf(NAME_Error, TEXT("Could not create export directory %s"), *Directory);
			return 1;
		}
		const FString Filename = Directory * *Object->GetName() + TEXT(".") + Ext;
		for (FObjectIterator It; It; ++It)
			It->ClearFlags(RF_TagImp | RF_TagExp);
		if (!appStricmp(*Ext, TEXT("T3D")) || !appStricmp(*Ext, TEXT("T3DPKG")))
		{
			UExporter* Exporter = UExporter::FindExporter(Object, *Ext);
			FArchive* File = Exporter ? GFileManager->CreateFileWriter(*Filename) : NULL;
			if (!File) return 1;
			FTextFile Out(*File);
			TGuardValue<FString> Dest(UExporter::CurrentFilename, Filename);
			FExportObjectInnerContext Context;
			const INT Errors = GWarn->Errors.Num();
			const UBOOL Wrote = Exporter->ExportText(&Context, Object, *Ext, Out, GWarn);
			const UBOOL Saved = File->Close();
			delete File;
			if (!Wrote || !Saved || Errors != GWarn->Errors.Num()) return 1;
		}
		else
		{
			UExporter::FExportToFileParams ExportParams = {};
			ExportParams.Object = Object;
			ExportParams.Filename = *Filename;
			if (UExporter::ExportToFileEx(ExportParams) != 1) return 1;
		}
		warnf(TEXT("Exported %s to %s"), *Object->GetFullName(), *Filename);
	}
#else
	for( TObjectIterator<UObject> It; It; ++It )
	{
		if( It->IsA(Class) && It->IsIn(Package) )
		{
			const FString Filename = Path * *It->GetName() + TEXT(".") + Ext;
			const INT Result = UExporter::ExportToFile(*It, NULL, *Filename, 1, 0);
			if ( Result > 0 )
			{
				warnf( TEXT("Exported %s to %s"), *It->GetFullName(), *Filename );
			}
			else if ( Result == 0 )
			{
				appErrorf(LocalizeSecure(LocalizeUnrealEd("Error_CantExportNameToFile"), *It->GetFullName(),*Filename));
			}
		}
	}
	GIsRequestingExit=1;
#endif
	return 0;
}
IMPLEMENT_CLASS(UBatchExportCommandlet)

#if UE3_RETAIL_TD
static_assert(sizeof(UBatchExportCommandlet) == 0x7c);

namespace UE3::RetailEditor
{
UClass* StaticClassBatchExportCommandlet()
{
	return UBatchExportCommandlet::StaticClass();
}
}
#endif
