#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "../Inc/Editor.h"
#include "../Inc/SavePackageHelper.h"
#include "EngineParticleClasses.h"
#include "EngineSoundClasses.h"

#include "PackageInspectionCommandlets.inl"
#include "ContentUtilityCommandlets.inl"

namespace UE3::RetailEditor
{
UClass* StaticClassListCorruptedComponentsCommandlet() { return UListCorruptedComponentsCommandlet::StaticClass(); }
UClass* StaticClassListScriptReferencedContentCommandlet() { return UListScriptReferencedContentCommandlet::StaticClass(); }
UClass* StaticClassTestWordWrapCommandlet() { return UTestWordWrapCommandlet::StaticClass(); }
UClass* StaticClassListPSysFixedBoundSettingCommandlet() { return UListPSysFixedBoundSettingCommandlet::StaticClass(); }
UClass* StaticClassListEmittersUsingModuleCommandlet() { return UListEmittersUsingModuleCommandlet::StaticClass(); }
UClass* StaticClassScaleAudioVolumeCommandlet() { return UScaleAudioVolumeCommandlet::StaticClass(); }
UClass* StaticClassTestCompressionCommandlet() { return UTestCompressionCommandlet::StaticClass(); }
UClass* StaticClassPIEToNormalCommandlet() { return UPIEToNormalCommandlet::StaticClass(); }
UClass* StaticClassListLoopingEmittersCommandlet() { return UListLoopingEmittersCommandlet::StaticClass(); }
}
static_assert(sizeof(UListCorruptedComponentsCommandlet) == 0x7c);
static_assert(sizeof(UListScriptReferencedContentCommandlet) == 0x7c);
static_assert(sizeof(UTestWordWrapCommandlet) == 0x7c);
static_assert(sizeof(UListPSysFixedBoundSettingCommandlet) == 0x7c);
static_assert(sizeof(UListEmittersUsingModuleCommandlet) == 0x7c);
static_assert(sizeof(UScaleAudioVolumeCommandlet) == 0x7c);
static_assert(sizeof(UTestCompressionCommandlet) == 0x7c);
static_assert(sizeof(UPIEToNormalCommandlet) == 0x7c);
static_assert(sizeof(UListLoopingEmittersCommandlet) == 0x7c);
#endif
