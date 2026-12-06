class UnrealEdOptions extends Object
	config(Editor)
	native;

struct native EditorCommandCategory
{
	var name Parent;
	var name Name;
};

struct native EditorCommand
{
	var name Parent;
	var name CommandName;
	var string ExecCommand;
	var string Description;
};

var config array<EditorCommandCategory> EditorCategories;
var config array<EditorCommand> EditorCommands;
var UnrealEdKeyBindings EditorKeyBindings;
var native map{FName, INT} CommandMap;

defaultproperties
{
	Begin Object Class=UnrealEdKeyBindings Name=EditorKeyBindingsInst
	End Object
	EditorKeyBindings=EditorKeyBindingsInst
}
