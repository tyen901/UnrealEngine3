#include "EnginePrivate.h"
#include "RetailEditorOptions.h"
#include "RetailEditorFrame.h"
#include "RetailUnrealEdEngine.h"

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

IMPLEMENT_CLASS(UUnrealEdOptions);

static_assert(sizeof(FEditorCommandCategory) == 0x10);
static_assert(sizeof(FEditorCommand) == 0x28);
static_assert(offsetof(UUnrealEdOptions, EditorCategories) == 0x3c);
static_assert(offsetof(UUnrealEdOptions, EditorCommands) == 0x48);
static_assert(offsetof(UUnrealEdOptions, EditorKeyBindings) == 0x54);
static_assert(offsetof(UUnrealEdOptions, CommandMap) == 0x58);
static_assert(sizeof(UUnrealEdOptions) == 0x94);

void UUnrealEdOptions::GenerateCommandMap()
{
	CommandMap.Empty();
	for (INT Index = 0; Index < EditorCommands.Num(); ++Index)
	{
		CommandMap.Set(EditorCommands(Index).CommandName, Index);
	}
}

namespace
{
UBOOL MatchesChord(const FEditorKeyBinding& Binding, FName Key, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift)
{
	return Binding.Key == Key && Binding.bAltDown == !!bAlt &&
		Binding.bCtrlDown == !!bCtrl && Binding.bShiftDown == !!bShift;
}
}

const FEditorCommand* UUnrealEdOptions::FindCommand(FName Command) const
{
	const INT* Index = CommandMap.Find(Command);
	return Index && EditorCommands.IsValidIndex(*Index) ? &EditorCommands(*Index) : NULL;
}

const FEditorCommand* UUnrealEdOptions::FindBoundCommand(
	FName Key, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift, FName EditorSet) const
{
	const TArray<FEditorKeyBinding>& Bindings = EditorKeyBindings->KeyBindings;
	for (INT Index = 0; Index < Bindings.Num(); ++Index)
	{
		const FEditorKeyBinding& Binding = Bindings(Index);
		if (MatchesChord(Binding, Key, bAlt, bCtrl, bShift))
		{
			const FEditorCommand* Command = FindCommand(Binding.CommandName);
			if (Command && Command->Parent == EditorSet)
			{
				return Command;
			}
		}
	}
	return NULL;
}

FString UUnrealEdOptions::GetExecCommand(FName Key, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift, FName EditorSet)
{
	const FEditorCommand* Command = FindBoundCommand(Key, bAlt, bCtrl, bShift, EditorSet);
	return Command ? FString(Command->ExecCommand) : FString();
}

FName UUnrealEdOptions::GetCommand(FName Key, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift, FName EditorSet)
{
	const FEditorCommand* Command = FindBoundCommand(Key, bAlt, bCtrl, bShift, EditorSet);
	return Command ? Command->CommandName : FName(NAME_None);
}

UBOOL UUnrealEdOptions::IsKeyBound(FName Key, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift, FName EditorSet)
{
	return FindBoundCommand(Key, bAlt, bCtrl, bShift, EditorSet) != NULL;
}

void UUnrealEdOptions::BindKey(FName Key, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift, FName CommandName)
{
	const FEditorCommand* Command = FindCommand(CommandName);
	if (!Command)
	{
		return;
	}
	TArray<FEditorKeyBinding>& Bindings = EditorKeyBindings->KeyBindings;
	for (INT Index = 0; Index < Bindings.Num();)
	{
		const FEditorKeyBinding& Binding = Bindings(Index);
		const FEditorCommand* Bound = FindCommand(Binding.CommandName);
		if (Bound && Bound->Parent == Command->Parent &&
			(Binding.CommandName == CommandName || MatchesChord(Binding, Key, bAlt, bCtrl, bShift)))
		{
			Bindings.Remove(Index);
		}
		else
		{
			++Index;
		}
	}
	FEditorKeyBinding Binding = {};
	Binding.Key = Key;
	Binding.CommandName = CommandName;
	Binding.bAltDown = !!bAlt;
	Binding.bCtrlDown = !!bCtrl;
	Binding.bShiftDown = !!bShift;
	Bindings.AddItem(Binding);
}

FEditorKeyBinding* UUnrealEdOptions::GetKeyBinding(FName Command)
{
	TArray<FEditorKeyBinding>& Bindings = EditorKeyBindings->KeyBindings;
	for (INT Index = 0; Index < Bindings.Num(); ++Index)
	{
		if (Bindings(Index).CommandName == Command)
		{
			return &Bindings(Index);
		}
	}
	return NULL;
}

void UUnrealEdOptions::ExecuteBinding(FName Key, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift, FName EditorSet)
{
	const FString Command = GetExecCommand(Key, bAlt, bCtrl, bShift, EditorSet);
	if (Command.Len())
	{
		GUnrealEd->Exec(*Command, *GLog);
	}
}

UUnrealEdOptions* UUnrealEdEngine::GetUnrealEdOptions()
{
	if (!EditorOptionsInst)
	{
		EditorOptionsInst = ConstructObject<UUnrealEdOptions>(UUnrealEdOptions::StaticClass());
		EditorOptionsInst->GenerateCommandMap();
	}
	return EditorOptionsInst;
}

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
UClass* StaticClassUnrealEdOptions() { return UUnrealEdOptions::StaticClass(); }
}
