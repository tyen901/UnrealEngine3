#include "EnginePrivate.h"
#include "RetailEditorOptions.h"

IMPLEMENT_CLASS(UCascadeOptions);
static_assert(sizeof(UCascadeOptions) == 0xd8);
IMPLEMENT_CLASS(UCurveEdOptions);
static_assert(sizeof(UCurveEdOptions) == 0xb4);
IMPLEMENT_CLASS(UInterpEdOptions);
static_assert(sizeof(UInterpEdOptions) == 0x48);
IMPLEMENT_CLASS(ULensFlareEditorOptions);
static_assert(sizeof(ULensFlareEditorOptions) == 0xdc);
IMPLEMENT_CLASS(UMaterialEditorOptions);
static_assert(sizeof(UMaterialEditorOptions) == 0x40);
IMPLEMENT_CLASS(UPhATSimOptions);
static_assert(sizeof(UPhATSimOptions) == 0x88);
IMPLEMENT_CLASS(UTerrainEditOptions);
static_assert(sizeof(UTerrainEditOptions) == 0x104);
IMPLEMENT_CLASS(UUIEditorOptions);
static_assert(sizeof(UUIEditorOptions) == 0x68);
IMPLEMENT_CLASS(UKismetBindings);
static_assert(sizeof(UKismetBindings) == 0x54);
IMPLEMENT_CLASS(UUnrealEdKeyBindings);
static_assert(sizeof(UUnrealEdKeyBindings) == 0x48);

namespace UE3::RetailUnrealEd
{
UClass* StaticClassCascadeOptions() { return UCascadeOptions::StaticClass(); }
UClass* StaticClassCurveEdOptions() { return UCurveEdOptions::StaticClass(); }
UClass* StaticClassInterpEdOptions() { return UInterpEdOptions::StaticClass(); }
UClass* StaticClassLensFlareEditorOptions() { return ULensFlareEditorOptions::StaticClass(); }
UClass* StaticClassMaterialEditorOptions() { return UMaterialEditorOptions::StaticClass(); }
UClass* StaticClassPhATSimOptions() { return UPhATSimOptions::StaticClass(); }
UClass* StaticClassTerrainEditOptions() { return UTerrainEditOptions::StaticClass(); }
UClass* StaticClassUIEditorOptions() { return UUIEditorOptions::StaticClass(); }
UClass* StaticClassKismetBindings() { return UKismetBindings::StaticClass(); }
UClass* StaticClassUnrealEdKeyBindings() { return UUnrealEdKeyBindings::StaticClass(); }
}
