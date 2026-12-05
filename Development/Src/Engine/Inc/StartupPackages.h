#pragma once

#include "Core.h"

namespace UE3::Launch
{
void AppendEngineScriptPackages(TArray<FString>& Names, UBOOL bIncludeEditor);
void AppendNativeStartupPackages(TArray<FString>& Names, UBOOL bSeekFree, UBOOL bForceLocalized);

namespace GameStartup
{
void AppendNativeScriptPackages(TArray<FString>& Names, UBOOL bIncludeEditor);
void AppendScriptPackages(TArray<FString>& Names, UBOOL bIncludeEditor);
}
}
