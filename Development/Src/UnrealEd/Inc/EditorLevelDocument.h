#pragma once

namespace UE3::EditorLevelDocument
{
void ResetLevelFilenames();
void RegisterLevelFilename(UObject* Object, const FFilename& Filename);
FFilename GetFilename(const FName& PackageName);
FFilename GetFilename(UObject* LevelObject);
void SaveViewportViews(UWorld* World);
}
