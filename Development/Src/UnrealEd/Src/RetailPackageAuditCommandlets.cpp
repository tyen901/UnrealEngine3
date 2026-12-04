#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"

BEGIN_COMMANDLET(FindSoundCuesWithMissingGroups,Editor)
END_COMMANDLET

BEGIN_COMMANDLET(FindTexturesWithMissingPhysicalMaterials,Editor)
END_COMMANDLET

static_assert(sizeof(UFindSoundCuesWithMissingGroupsCommandlet) == 0x7c);
static_assert(sizeof(UFindTexturesWithMissingPhysicalMaterialsCommandlet) == 0x7c);

namespace
{
template<typename ObjectType, typename Report>
INT ScanPackageObjects(const FString& Params, Report ReportObject)
{
    TArray<FString> Tokens;
    TArray<FString> Switches;
    UCommandlet::ParseCommandLine(*Params, Tokens, Switches);
    const UBOOL bLoadMaps = Switches.ContainsItem(TEXT("LOADMAPS"));

    const TArray<FString> Packages = GPackageFileCache->GetPackageFileList();
    INT PackagesSinceGC = 0;
    for (INT Index = 0; Index < Packages.Num(); ++Index)
    {
        const FFilename Filename(Packages(Index));
        const FString BaseName = Filename.GetBaseFilename();
        if (BaseName.InStr(TEXT("LocalShaderCache")) != INDEX_NONE ||
            BaseName.InStr(TEXT("RefShaderCache")) != INDEX_NONE ||
            (!bLoadMaps && Filename.GetExtension() == FURL::DefaultMapExt))
        {
            continue;
        }

        try
        {
            if (UPackage* Package = UObject::LoadPackage(NULL, *Filename, LOAD_None))
            {
                for (TObjectIterator<ObjectType> It; It; ++It)
                {
                    if (It->IsIn(Package))
                    {
                        ReportObject(**It);
                    }
                }
            }
        }
        catch (...)
        {
            warnf(NAME_Warning, TEXT("Could not scan %s"), *Filename);
        }

        if (++PackagesSinceGC == 10)
        {
            UObject::CollectGarbage(RF_Native);
            PackagesSinceGC = 0;
        }
    }
    return 0;
}
}

INT UFindSoundCuesWithMissingGroupsCommandlet::Main(const FString& Params)
{
    return ScanPackageObjects<USoundCue>(Params, [](const USoundCue& Cue)
    {
        if (Cue.SoundGroup == NAME_None)
        {
            warnf(NAME_Log, TEXT("%s"), *Cue.GetPathName());
        }
    });
}

INT UFindTexturesWithMissingPhysicalMaterialsCommandlet::Main(const FString& Params)
{
    return ScanPackageObjects<UMaterial>(Params, [](const UMaterial& Material)
    {
        if (!Material.PhysMaterial)
        {
            warnf(NAME_Log, TEXT("%s"), *Material.GetPathName());
        }
    });
}

IMPLEMENT_CLASS(UFindSoundCuesWithMissingGroupsCommandlet);
IMPLEMENT_CLASS(UFindTexturesWithMissingPhysicalMaterialsCommandlet);

namespace UE3::RetailEditor
{
UClass* StaticClassFindSoundCuesWithMissingGroupsCommandlet()
{
    return UFindSoundCuesWithMissingGroupsCommandlet::StaticClass();
}

UClass* StaticClassFindTexturesWithMissingPhysicalMaterialsCommandlet()
{
    return UFindTexturesWithMissingPhysicalMaterialsCommandlet::StaticClass();
}
}
#endif
