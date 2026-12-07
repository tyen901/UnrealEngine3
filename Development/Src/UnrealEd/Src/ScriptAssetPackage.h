#pragma once

namespace UE3::RetailEditor
{
inline FString ScriptAssetName(const UPackage& Script)
{
	return Script.GetName() + TEXT("_ScriptAssets");
}

inline FString ScriptAssetFilename(const FString& GameDir, const UPackage& Script)
{
	return GameDir * TEXT("ScriptAssets") * (ScriptAssetName(Script) + TEXT(".upk"));
}

// The editable package is a source for one compiled .u, not a second game
// namespace. Move the same live roots without generating asset redirectors.
inline UBOOL MoveScriptAsset(UObject& Object, UPackage& To)
{
	const FString Name = Object.GetName();
	if (UObject::StaticFindObjectFast(Object.GetClass(), &To, Object.GetFName(), TRUE))
	{
		warnf(NAME_Error, TEXT("Script asset name already occupied: %s.%s"), *To.GetName(), *Name);
		return FALSE;
	}
	const UBOOL Public = Object.HasAnyFlags(RF_Public);
	Object.ClearFlags(RF_Public);
	const UBOOL Moved = Object.Rename(*Name, &To, REN_ForceNoResetLoaders | REN_DoNotDirty);
	if (Public)
		Object.SetFlags(RF_Public);
	return Moved;
}
}

namespace UE3::RetailEditor
{
// Make has created and parsed this script's classes, but its .u does not exist
// yet. Resolve imports into that package from the actual compiler objects;
// references to all other packages continue through the normal linker.
inline UBOOL LoadScriptAssetsForMake(UPackage& Script)
{
	const FString File = ScriptAssetFilename(appGameDir(), Script);
	if (GFileManager->FileSize(*File) == INDEX_NONE)
		return TRUE;
	const FName Alias = UObject::MakeUniqueObjectName(NULL, UPackage::StaticClass(), FName(TEXT("_ScriptAssetSource")));
	UPackage* Source = UObject::CreatePackage(NULL, *Alias.ToString());
	TGuardValue<DWORD> WholeAssets(GUglyHackFlags, GUglyHackFlags & ~HACK_VerifyObjectReferencesOnly);
	UObject::BeginLoad();
	ULinkerLoad* Linker = ULinkerLoad::CreateLinker(Source, *File, LOAD_NoVerify | LOAD_Quiet);
	UBOOL OK = Linker && !(Linker->Summary.PackageFlags & (PKG_Cooked | PKG_ContainsScript | PKG_ContainsMap));
	if (OK)
	{
		const FString Prefix = Script.GetName() + TEXT(".");
		for (INT I = 0; I < Linker->ImportMap.Num() && OK; ++I)
		{
			FObjectImport& E = Linker->ImportMap(I);
			const FString Path = Linker->GetImportPathName(I);
			if (!E.OuterIndex && E.ObjectName == Script.GetFName() && E.ClassName == NAME_Package)
				E.XObject = &Script;
			else if (!Path.StartsWith(Prefix))
				continue;
			else
			{
				const FString ClassPath = E.ClassPackage.ToString() + TEXT(".") + E.ClassName.ToString();
				UClass* Class = Cast<UClass>(UObject::StaticFindObject(UClass::StaticClass(), NULL, *ClassPath, TRUE));
				E.XObject = Class ? UObject::StaticFindObject(Class, NULL, *Path, TRUE) : NULL;
				if (!E.XObject)
				{
					warnf(NAME_Error, TEXT("Missing compiled %s %s required by %s"), *E.ClassName.ToString(), *Path, *File);
					OK = FALSE;
				}
			}
		}
	}
	TArray<UObject*> Roots;
	if (OK)
		for (INT I = 0; I < Linker->ExportMap.Num() && OK; ++I)
		{
			const FObjectExport& E = Linker->ExportMap(I);
			if (!(E.ObjectFlags & Linker->_ContextFlags))
				continue;
			UClass* Type = Linker->ResolvePackedExportClass(I);
			if (!Type || Type->IsChildOf(UField::StaticClass()) || (E.ObjectFlags & RF_ClassDefaultObject))
			{
				OK = FALSE;
				break;
			}
			UObject* Object = Linker->CreatePackedExport(I);
			if (!Object || Object->GetOutermost() != Source)
			{
				OK = FALSE;
				break;
			}
			Linker->Preload(Object);
			if (!E.OuterIndex)
				Roots.AddItem(Object);
		}
	UObject::EndLoad();
	UObject::ResetLoaders(Source); // Makes lazy source bulk resident before its objects move.
	for (INT I = 0; I < Roots.Num() && OK; ++I)
	{
		OK = MoveScriptAsset(*Roots(I), Script);
		if (OK)
			Roots(I)->SetFlags(RF_Public | RF_Standalone);
	}
	if (!OK)
		warnf(NAME_Error, TEXT("Could not include editable assets from %s in %s"), *File, *Script.GetName());
	return OK;
}
}
