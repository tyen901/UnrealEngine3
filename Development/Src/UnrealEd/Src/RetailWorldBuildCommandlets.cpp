#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "../Inc/Editor.h"
#include "LightingBuildOptions.h"
#include "UnPath.h"

namespace UE3::RetailEditor
{
BEGIN_COMMANDLET(RebuildMap,Editor)
END_COMMANDLET
IMPLEMENT_CLASS(URebuildMapCommandlet)
static_assert(sizeof(URebuildMapCommandlet) == 0x7c);

INT URebuildMapCommandlet::Main(const FString& Params)
{
	TArray<FString> Tokens, Switches;
	ParseCommandLine(*Params, Tokens, Switches);
	if (Tokens.Num() != 1)
	{
		warnf(NAME_Error, TEXT("Usage: RebuildMap <map package>"));
		return 1;
	}

	FString Filename;
	if (!GPackageFileCache->FindPackageFile(*Tokens(0), NULL, Filename))
	{
		warnf(NAME_Error, TEXT("Could not find map package %s"), *Tokens(0));
		return 1;
	}
	UPackage* Package = LoadPackage(NULL, *Filename, LOAD_None);
	UWorld* World = Package ? FindObject<UWorld>(Package, TEXT("TheWorld")) : NULL;
	if (!World)
	{
		warnf(NAME_Error, TEXT("Could not load TheWorld from %s"), *Filename);
		return 1;
	}

	GWorld = World;
	World->AddToRoot();
	World->Init();
	const TArray<ULevelStreaming*>& StreamingLevels = World->GetWorldInfo()->StreamingLevels;
	for (INT Index = 0; Index < StreamingLevels.Num(); ++Index)
	{
		if (ULevelStreaming* StreamingLevel = StreamingLevels(Index))
		{
			StreamingLevel->bShouldBeVisibleInEditor = TRUE;
		}
	}
	World->UpdateLevelStreaming(NULL);
	World->FlushLevelStreaming(NULL, FALSE);
	World->UpdateComponents(FALSE);

	FLightingBuildOptions Lighting;
	Lighting.bUseLightmass = FALSE;
	Lighting.bBuildBSP = TRUE;
	Lighting.bBuildActors = TRUE;
	Lighting.bOnlyBuildVisibleLevels = TRUE;
	GEditor->BuildLighting(Lighting);

	if (!StreamingLevels.Num())
	{
		FPathBuilder::Exec(TEXT("DEFINEPATHS REVIEWPATHS=1 SHOWMAPCHECK=0"));
		FPathBuilder::Exec(TEXT("BUILDCOVER FROMDEFINEPATHS=0"));
		FPathBuilder::Exec(TEXT("BUILDCOMBATZONES FROMDEFINEPATHS=0"));
		FPathBuilder::Exec(TEXT("BUILDNETWORKIDS"));
	}

	INT Result = 0;
	for (INT Index = 0; Index < World->Levels.Num(); ++Index)
	{
		ULevel* Level = World->Levels(Index);
		UWorld* LevelWorld = CastChecked<UWorld>(Level->GetOuter());
		UPackage* LevelPackage = LevelWorld->GetOutermost();
		FString LevelFilename;
		if (LevelPackage == Package)
		{
			LevelFilename = Filename;
		}
		else if (!GPackageFileCache->FindPackageFile(*LevelPackage->GetName(), NULL, LevelFilename))
		{
			warnf(NAME_Error, TEXT("Could not find file for rebuilt level %s"), *LevelPackage->GetName());
			Result = 1;
			continue;
		}
		if (!SavePackage(LevelPackage, LevelWorld, 0, *LevelFilename, GWarn))
		{
			warnf(NAME_Error, TEXT("Could not save rebuilt level %s"), *LevelFilename);
			Result = 1;
		}
	}

	World->RemoveFromRoot();
	return Result;
}

UClass* StaticClassRebuildMapCommandlet() { return URebuildMapCommandlet::StaticClass(); }
}
#endif
