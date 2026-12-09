#pragma once

class UMaterialInstance;
class FFeedbackContext;
class FOutputDevice;

namespace UE3::RetailMaterialInterchange
{
// A text export consumes the loaded archive's two native platform keys, not a re-derived editor permutation.
extern UBOOL Exporting;
void Write(const UMaterialInstance* Instance, FOutputDevice& Out, INT Indent);
UBOOL Read(UMaterialInstance* Instance, const TCHAR* Text, UINT& SeenSlots);
}
