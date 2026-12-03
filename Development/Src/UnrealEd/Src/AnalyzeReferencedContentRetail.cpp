#include "EnginePrivate.h"
#include "../Inc/AnalyzeReferencedContentRetail.h"

INT UAnalyzeReferencedContentCommandlet::Main(const FString& Params)
{
	TArray<FString> Tokens;
	TArray<FString> Switches;
	ParseCommandLine(*Params, Tokens, Switches);
	const UBOOL bMapsOnly = Switches.ContainsItem(TEXT("MAPSONLY"));
	const UBOOL bExcludeScript = Switches.ContainsItem(TEXT("EXCLUDESCRIPT"));
	const UBOOL bExcludeNonNativeScript = Switches.ContainsItem(TEXT("EXCLUDENONNATIVESCRIPT"));

	if (!bExcludeNonNativeScript)
	{
		const UArrayProperty* EditPackagesProperty = FindFieldChecked<UArrayProperty>(
			GEngine->GetClass(), FName(TEXT("EditPackages")));
		check(Cast<UStrProperty>(EditPackagesProperty->Inner));
		const auto& EditPackages = *reinterpret_cast<const TArray<FString>*>(
			reinterpret_cast<const BYTE*>(GEngine) + EditPackagesProperty->Offset);
		for (INT Index = 0; Index < EditPackages.Num(); ++Index)
		{
			LoadPackage(NULL, *EditPackages(Index), LOAD_NoWarn);
		}
	}
	for (TObjectIterator<UObject> It; It; ++It)
	{
		if (!bExcludeScript)
		{
			HandleObject(*It, NULL, TRUE);
		}
		It->SetFlags(RF_Marked);
	}

	TArray<FString> PackageFiles;
	if (Tokens.Num())
	{
		for (INT Index = 0; Index < Tokens.Num(); ++Index)
		{
			FString Filename;
			if (GPackageFileCache->FindPackageFile(*Tokens(Index), NULL, Filename))
			{
				PackageFiles.AddItem(Filename);
			}
		}
	}
	else
	{
		PackageFiles = GPackageFileCache->GetPackageFileList();
	}
	if (!PackageFiles.Num())
	{
		return 1;
	}

	BasePassShader = FindShaderTypeByName(TEXT("TBasePassPixelShaderFNoLightMapPolicyNoSkyLight"));
	BasePassLightmapShader = FindShaderTypeByName(TEXT("TBasePassPixelShaderFDirectionalVertexLightMapPolicyNoSkyLight"));
	PointLightShadowMapShader = FindShaderTypeByName(TEXT("TLightPixelShaderFPointLightPolicyFShadowTexturePolicy"));

	for (INT Index = 0; Index < PackageFiles.Num(); ++Index)
	{
		const FFilename Filename(PackageFiles(Index));
		const FString Extension = Filename.GetExtension();
		if ((bMapsOnly && Extension != FURL::DefaultMapExt) || Extension == TEXT("u"))
		{
			continue;
		}

		if (UPackage* Package = LoadPackage(NULL, *Filename, LOAD_None))
		{
			UPackage* LevelPackage = FindObject<UWorld>(Package, TEXT("TheWorld")) ? Package : NULL;
			for (TObjectIterator<UObject> It; It; ++It)
			{
				HandleObject(*It, LevelPackage, FALSE);
			}
		}

		UObject::CollectGarbage(RF_Native);
		for (TObjectIterator<UObject> It; It; ++It)
		{
			UObject* Object = *It;
			if (!Object->HasAnyFlags(RF_Marked) && !Object->IsIn(GetTransientPackage()))
			{
				UObject::StaticExec(*FString::Printf(TEXT("OBJ REFS CLASS=%s NAME=%s"),
					*Object->GetClass()->GetName(), *Object->GetPathName()));
				FArchiveTraceRoute::PrintRootPath(
					FArchiveTraceRoute::FindShortestRootPath(Object, TRUE, RF_Native), Object);
			}
		}
	}

	WriteReports(appSystemTimeString());
	return 0;
}

IMPLEMENT_CLASS(UAnalyzeReferencedContentCommandlet)

namespace UE3::RetailEditor
{
UClass* StaticClassAnalyzeReferencedContentCommandlet()
{
	return UAnalyzeReferencedContentCommandlet::StaticClass();
}
}
