#include "../../UnrealEd/Inc/Editor.h"
#include "../Inc/EditorViewportInput.h"

IMPLEMENT_CLASS(UEditorViewportInput);

static_assert(sizeof(UEditorViewportInput) == 0xe8);
static_assert(offsetof(UEditorViewportInput, Editor) == 0xe4);

#include "EditorViewportInputExec.inl"

namespace UE3::RetailEditor
{
UClass* StaticClassEditorViewportInput()
{
	return UEditorViewportInput::StaticClass();
}
}
