class UnrealEdKeyBindings extends Object
	config(EditorKeyBindings)
	native;

struct native EditorKeyBinding
{
	var bool bCtrlDown;
	var bool bAltDown;
	var bool bShiftDown;
	var name Key;
	var name CommandName;
};

var config array<EditorKeyBinding> KeyBindings;
