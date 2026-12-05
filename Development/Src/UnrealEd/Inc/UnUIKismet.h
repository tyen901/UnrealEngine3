#pragma once

#if UE3_RETAIL_TD
class FLinkedObjEdNotifyInterface;
class wxWindow;

namespace UE3::RetailUnrealEd
{
void HandleSequenceObjectDoubleClick(UObject* Object, wxWindow* Parent);
UBOOL ShowSequenceObjectContextMenu(UObject* Object, FLinkedObjEdNotifyInterface& Editor);
}
#endif
