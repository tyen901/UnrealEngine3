#pragma once

namespace UE3::RetailUnrealEd
{
UWorld* LoadEditorMapPackages(UEditorEngine& Editor, const TCHAR* Filename,
	const TArray<FString>& StreamingFilenames, UBOOL bPlayWorld);
void FinishEditorMapActorLoad(UWorld* World);
void ClearEditorSelection();
void SelectImportedActor(AActor* Actor);
void UpdateBrushPolyFromSurface(UModel* Model, INT SurfaceIndex, INT bUpdateTextureCoordinates);
}
