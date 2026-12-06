#include "EngineMaterialClasses.h"
#include "FileHelpers.h"
#include "UnStaticMesh.h"

namespace
{
UMaterial* MakeFixtureMaterial(UPackage* Package, const TCHAR* Name, const FColor& Color)
{
	UMaterial* Material = ConstructObject<UMaterial>(UMaterial::StaticClass(), Package,
		FName(Name), RF_Public | RF_Standalone);
	Material->LightingModel = MLM_Unlit;
	Material->TwoSided = TRUE;
	Material->EmissiveColor.UseConstant = TRUE;
	Material->EmissiveColor.Constant = Color;
	Material->PostEditChange();
	return Material;
}

UStaticMesh* MakeFixtureCube(UPackage* Package, const TCHAR* Name, UMaterial* Material)
{
	const FVector Vertex[] =
	{
		FVector(-32,-32,-32), FVector(32,-32,-32), FVector(32,32,-32), FVector(-32,32,-32),
		FVector(-32,-32,32), FVector(32,-32,32), FVector(32,32,32), FVector(-32,32,32)
	};
	const BYTE Faces[][4] = {{0,3,2,1}, {4,5,6,7}, {0,1,5,4}, {1,2,6,5}, {2,3,7,6}, {3,0,4,7}};
	const FVector2D UV[] = {FVector2D(0,0), FVector2D(1,0), FVector2D(1,1), FVector2D(0,1)};
	const BYTE Corners[][3] = {{0,1,2}, {0,2,3}};
	TArray<FStaticMeshTriangle> Triangles;
	for (INT Face = 0; Face < ARRAY_COUNT(Faces); ++Face)
	{
		for (INT Half = 0; Half < ARRAY_COUNT(Corners); ++Half)
		{
			FStaticMeshTriangle& Triangle = Triangles(Triangles.AddZeroed());
			Triangle.NumUVs = 1;
			for (INT Index = 0; Index < 3; ++Index)
			{
				const BYTE Corner = Corners[Half][Index];
				Triangle.Vertices[Index] = Vertex[Faces[Face][Corner]];
				Triangle.UVs[Index][0] = UV[Corner];
				Triangle.Colors[Index] = FColor(255,255,255);
			}
		}
	}
	TArray<FStaticMeshElement> Materials;
	Materials.AddItem(FStaticMeshElement(Material, 0));
	return CreateStaticMesh(Triangles, Materials, Package, FName(Name));
}

UBOOL CreateNativeEditorFixture(UEditorEngine& Editor)
{
	const FString Content = appGameDir() * TEXT("Content");
	const FFilename MapFilename(Content * TEXT("RetailAcceptanceMap.me1"));
	const FFilename AssetsFilename(Content * TEXT("RetailAcceptanceAssets.upk"));
	if (GFileManager->FileSize(*MapFilename) != INDEX_NONE ||
		GFileManager->FileSize(*AssetsFilename) != INDEX_NONE ||
		!GFileManager->MakeDirectory(*Content, TRUE))
	{
		warnf(NAME_Error, TEXT("EditorFixture: requires empty acceptance filenames in %s"), *Content);
		return FALSE;
	}

	UPackage* Assets = UObject::CreatePackage(NULL, *AssetsFilename.GetBaseFilename());
	UMaterial* Blue = MakeFixtureMaterial(Assets, TEXT("BlueMaterial"), FColor(30,83,175));
	UMaterial* Gold = MakeFixtureMaterial(Assets, TEXT("GoldMaterial"), FColor(238,154,31));
	UStaticMesh* BlueCube = MakeFixtureCube(Assets, TEXT("BlueCube"), Blue);
	UStaticMesh* GoldCube = MakeFixtureCube(Assets, TEXT("GoldCube"), Gold);
	if (!BlueCube || !GoldCube ||
		!UObject::SavePackage(Assets, NULL, RF_Standalone, *AssetsFilename, GWarn))
	{
		warnf(NAME_Error, TEXT("EditorFixture: cannot save the native mesh package %s"), *AssetsFilename);
		return FALSE;
	}
	Assets->MarkPackageDirty(FALSE);

	UE3::RetailUnrealEd::ClearEditorSelection();
	UWorld::CreateNew();
	GCallbackEvent->Send(CALLBACK_MapChange, MapChangeEventFlags::NewMap);
	const FVector StartLocation(-480, 0, 106);
	APlayerStart* Start = Cast<APlayerStart>(GWorld->SpawnActor(APlayerStart::StaticClass(),
		FName(TEXT("AcceptanceStart")), StartLocation, FRotator(0,0,0), NULL, TRUE));
	AStaticMeshActor* Ground = Cast<AStaticMeshActor>(GWorld->SpawnActor(AStaticMeshActor::StaticClass(),
		FName(TEXT("AcceptanceGround")), FVector(0,0,-32), FRotator(0,0,0), NULL, TRUE));
	AInterpActor* Mover = Cast<AInterpActor>(GWorld->SpawnActor(AInterpActor::StaticClass(),
		FName(TEXT("AcceptanceMover")), FVector(160,0,52), FRotator(0,0,0), NULL, TRUE));
	if (!Start || !Ground || !Ground->StaticMeshComponent || !Mover || !Mover->StaticMeshComponent)
	{
		warnf(NAME_Error, TEXT("EditorFixture: failed to place the player start, floor or movable actor"));
		return FALSE;
	}
	Ground->SetDrawScale3D(FVector(20,12,1));
	Ground->StaticMeshComponent->SetStaticMesh(BlueCube);
	Mover->StaticMeshComponent->SetStaticMesh(GoldCube);
	GWorld->UpdateComponents(FALSE);

	const FVector ViewLocation(-550,-340,280);
	const FRotator ViewRotation = (Mover->Location - ViewLocation).Rotation();
	for (INT Index = 0; Index < Editor.ViewportClients.Num(); ++Index)
	{
		FEditorLevelViewportClient* View = Editor.ViewportClients(Index);
		if (View && View->ViewportType == LVT_Perspective)
		{
			View->ViewLocation = ViewLocation;
			View->ViewRotation = ViewRotation;
		}
	}
	if (!FEditorFileUtils::SaveMap(GWorld, MapFilename))
	{
		warnf(NAME_Error, TEXT("EditorFixture: cannot save the placed actors in %s"), *MapFilename);
		return FALSE;
	}

	debugf(TEXT("EditorFixture: saved %s with %s using %s"),
		*MapFilename, *Mover->GetName(), *GoldCube->GetPathName());
	return TRUE;
}

void TickNativeEditorFixture(UEditorEngine& Editor)
{
	static const UBOOL bCreate = ParseParam(appCmdLine(), TEXT("unattended")) &&
		ParseParam(appCmdLine(), TEXT("EditorTestCreateFixture"));
	static UBOOL bAttempted = FALSE;
	if (bCreate && !bAttempted)
	{
		bAttempted = TRUE;
		CreateNativeEditorFixture(Editor);
		appRequestExit(FALSE);
	}
}
}
