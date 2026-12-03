#include "EnginePrivate.h"
#include "../Inc/AnalyzeFallbackMaterialsCommandlet.h"

static_assert(sizeof(UAnalyzeFallbackMaterialsCommandlet) == 0xb8);

namespace
{
void WriteCsvRow(FArchive& File, const FString& Row)
{
	File.Serialize(TCHAR_TO_ANSI(*Row), Row.Len());
}
}

FString UAnalyzeFallbackMaterialsCommandlet::FMaterialStats::GeneratedFallbackToCSV() const
{
	const auto Label = [this](FMaterial::EFallbackComponent Component)
	{
		return (DroppedComponents & Component) ? TEXT("YES") : TEXT("");
	};

	return FString::Printf(TEXT("%s,%s,%s,%s,%s,%s,%s\r\n"),
		*ResourceType, *ResourceName, Label(FMaterial::FallbackFailed),
		Label(FMaterial::FallbackEmissive), Label(FMaterial::FallbackDiffuse),
		Label(FMaterial::FallbackNormal), Label(FMaterial::FallbackSpecular));
}

FString UAnalyzeFallbackMaterialsCommandlet::FMaterialStats::FallbackErrorsToCSV() const
{
	FString Errors;
	for (INT Index = 0; Index < CompileErrors.Num(); ++Index)
	{
		Errors += CompileErrors(Index);
	}
	return FString::Printf(TEXT("%s,%s,%s\r\n"), *ResourceType, *ResourceName, *Errors);
}

void UAnalyzeFallbackMaterialsCommandlet::HandleObject(UObject* Object)
{
	if (Object->HasAnyFlags(RF_Marked))
	{
		return;
	}

	UMaterial* Material = Cast<UMaterial>(Object);
	if (!Material)
	{
		return;
	}

	const FString Key = Material->GetFullName();
	if (ResourceNameToMaterialStats.Find(Key))
	{
		return;
	}

	Material->CacheResourceShaders(SP_PCD3D_SM2, FALSE);
	const FMaterialResource& Resource = *Material->GetMaterialResource(MSQ_LOW);
	FMaterialStats Stats{
		Material->GetClass()->GetName(), Material->GetPathName(),
		Resource.GetDroppedFallbackComponents(), Material->IsFallbackMaterial(),
		Resource.GetCompileErrors()
	};
	ResourceNameToMaterialStats.Set(Key, Stats);
}

INT UAnalyzeFallbackMaterialsCommandlet::Main(const FString& Params)
{
	TArray<FString> Tokens;
	TArray<FString> Switches;
	ParseCommandLine(*Params, Tokens, Switches);
	const UBOOL bMapsOnly = Switches.ContainsItem(TEXT("MAPSONLY"));
	const UBOOL bExcludeScript = Switches.ContainsItem(TEXT("EXCLUDESCRIPT"));
	const UBOOL bFallbackErrors = Switches.ContainsItem(TEXT("FALLBACKERRORS"));

	const UArrayProperty* EditPackagesProperty = FindFieldChecked<UArrayProperty>(
		GEngine->GetClass(), FName(TEXT("EditPackages")));
	check(Cast<UStrProperty>(EditPackagesProperty->Inner));
	const auto& EditPackages = *reinterpret_cast<const TArray<FString>*>(
		reinterpret_cast<const BYTE*>(GEngine) + EditPackagesProperty->Offset);
	for (INT Index = 0; Index < EditPackages.Num(); ++Index)
	{
		LoadPackage(NULL, *EditPackages(Index), LOAD_NoWarn);
	}

	for (TObjectIterator<UObject> It; It; ++It)
	{
		if (!bExcludeScript)
		{
			HandleObject(*It);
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

	for (INT Index = 0; Index < PackageFiles.Num(); ++Index)
	{
		const FFilename& Filename = PackageFiles(Index);
		const FString Extension = Filename.GetExtension();
		if ((bMapsOnly && Extension != FURL::DefaultMapExt) || Extension == TEXT("u"))
		{
			continue;
		}

		if (LoadPackage(NULL, *Filename, LOAD_None))
		{
			for (TObjectIterator<UObject> It; It; ++It)
			{
				HandleObject(*It);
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

	const FString CsvDirectory = appGameLogDir() + TEXT("AssetStatsCSVs") + PATH_SEPARATOR;
	GFileManager->MakeDirectory(*CsvDirectory);
	const FString Filename = FString::Printf(TEXT("%sFallbackMaterialStats-%s-%i-%s.csv"),
		*CsvDirectory, GGameName, GBuiltFromChangeList, *appSystemTimeString());
	FArchive* CsvFile = GFileManager->CreateFileWriter(*Filename);
	if (CsvFile)
	{
		WriteCsvRow(*CsvFile, bFallbackErrors ? TEXT("ResourceType,ResourceName,CompileErrors\r\n") :
			TEXT("ResourceType,ResourceName,FAILED!,Emissive Dropped!,Diffuse Dropped!,Normal Dropped,Specular Dropped\r\n"));

		for (TMap<FString,FMaterialStats>::TConstIterator It(ResourceNameToMaterialStats); It; ++It)
		{
			const FMaterialStats& Stats = It.Value();
			if (bFallbackErrors ? (Stats.bAuthoredFallback && Stats.CompileErrors.Num() != 0) :
				Stats.DroppedComponents != 0)
			{
				WriteCsvRow(*CsvFile, bFallbackErrors ? Stats.FallbackErrorsToCSV() :
					Stats.GeneratedFallbackToCSV());
			}
		}
		delete CsvFile;
	}

	return 0;
}

IMPLEMENT_CLASS(UAnalyzeFallbackMaterialsCommandlet)


namespace UE3::RetailEditor
{
UClass* StaticClassAnalyzeFallbackMaterialsCommandlet()
{
	return UAnalyzeFallbackMaterialsCommandlet::StaticClass();
}
}
