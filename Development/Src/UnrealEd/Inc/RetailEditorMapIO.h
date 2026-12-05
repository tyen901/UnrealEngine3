#pragma once

namespace UE3::RetailUnrealEd
{
UWorld* LoadEditorMapPackages(UEditorEngine& Editor, const TCHAR* Filename,
	const TArray<FString>& StreamingFilenames, UBOOL bPlayWorld);
void FinishEditorMapActorLoad(UWorld* World);
void ClearEditorSelection();
void SelectImportedActor(AActor* Actor);
void ScaleSelectedSurfaceTextures(FLOAT UU, FLOAT UV, FLOAT VU, FLOAT VV, UBOOL bAbsolute);
void PanSelectedSurfaceTextures(INT PanU, INT PanV, UBOOL bReset);
void UpdateBrushPolyFromSurface(UModel* Model, INT SurfaceIndex, INT bUpdateTextureCoordinates);
}
