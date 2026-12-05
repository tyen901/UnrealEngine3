#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"
#include "UnTex.h"

BEGIN_COMMANDLET(FindQuestionableTextures,Editor)
END_COMMANDLET

BEGIN_COMMANDLET(FindSoundCuesWithMissingGroups,Editor)
END_COMMANDLET

BEGIN_COMMANDLET(FindTexturesWithMissingPhysicalMaterials,Editor)
END_COMMANDLET

static_assert(sizeof(UFindQuestionableTexturesCommandlet) == 0x7c);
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

INT UFindQuestionableTexturesCommandlet::Main(const FString& Params)
{
	TArray<FString> Tokens, Switches;
	ParseCommandLine(*Params, Tokens, Switches);
	const UBOOL bVerbose = Switches.ContainsItem(TEXT("VERBOSE"));
	const TArray<FString> Groups = FTextureLODSettings::GetTextureGroupNames();

	return ScanPackageObjects<UTexture2D>(Params, [&](const UTexture2D& Texture)
	{
		if (Texture.LODGroup == TEXTUREGROUP_Cinematic)
		{
			return;
		}
		const FString Path = Texture.GetPathName();
		const FString Upper = Path.ToUpper();
		const FString Tail = Upper.Right(2);
		const UBOOL bSpecular =
			Upper.InStr(TEXT("SPEC")) != INDEX_NONE || Upper.InStr(TEXT("_S0")) != INDEX_NONE ||
			Upper.InStr(TEXT("_S_")) != INDEX_NONE || Tail == TEXT("_S");
		const UBOOL bNormal =
			Upper.InStr(TEXT("_N0")) != INDEX_NONE || Upper.InStr(TEXT("_N_")) != INDEX_NONE ||
			Tail == TEXT("_N") || Texture.LODGroup == TEXTUREGROUP_WorldNormalMap ||
			Texture.LODGroup == TEXTUREGROUP_CharacterNormalMap || Texture.LODGroup == TEXTUREGROUP_WeaponNormalMap ||
			Texture.LODGroup == TEXTUREGROUP_VehicleNormalMap;

		if (!bVerbose)
		{
			return;
		}
		if (bSpecular && Texture.LODBias && Texture.LODGroup != TEXTUREGROUP_CharacterSpecular &&
			Texture.LODGroup != TEXTUREGROUP_WeaponSpecular)
		{
			const FString Group = Groups.IsValidIndex(Texture.LODGroup) ? Groups(Texture.LODGroup) : FString();
			warnf(TEXT("%s: specular LOD bias %d in %s"), *Path, Texture.LODBias, *Group);
		}
		if (bNormal && Texture.CompressionSettings == TC_Normalmap && Texture.Format != PF_DXT1 &&
			!Texture.CompressionNoAlpha)
		{
			warnf(TEXT("%s: normal map retains alpha (format %d)"), *Path, Texture.Format);
		}
		if (Texture.LODBias < 0)
		{
			warnf(TEXT("%s: negative LOD bias %d"), *Path, Texture.LODBias);
		}
		if (Texture.NeverStream && Texture.LODGroup != TEXTUREGROUP_UI &&
			Path.InStr(TEXT("TerrainWeightMapTexture")) == INDEX_NONE)
		{
			warnf(TEXT("%s: NeverStream is set"), *Path);
		}
	});
}

IMPLEMENT_CLASS(UFindQuestionableTexturesCommandlet);
IMPLEMENT_CLASS(UFindSoundCuesWithMissingGroupsCommandlet);
IMPLEMENT_CLASS(UFindTexturesWithMissingPhysicalMaterialsCommandlet);

namespace UE3::RetailEditor
{
UClass* StaticClassFindQuestionableTexturesCommandlet()
{
    return UFindQuestionableTexturesCommandlet::StaticClass();
}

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
