/*=============================================================================
	UnUIExporter.cpp: UI scene creation, text export and clipboard import.
=============================================================================*/

#include "Editor.h"
#include "EngineSequenceClassesProfile.h"
#include "RetailUISceneManager.h"
#include "UIComponent.h"
#include "UIObject.h"
#include "UIScene.h"
#include "UISequence.h"

#if UE3_RETAIL_TD
class UUISceneFactory : public UFactory
{
	DECLARE_BASE_CLASS(UUISceneFactory, UFactory, CLASS_Abstract | CLASS_Intrinsic, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UUISceneFactory)
	DECLARE_INTRINSIC_CONSTRUCTOR(UUISceneFactory)
	enum { IsIntrinsic = 1 };

	UClass* UISceneClass;
	class UUISceneManager* UISceneManager;

	void StaticConstructor();
	void InitializeIntrinsicPropertyValues();
};

class UUISceneFactoryNew : public UUISceneFactory
{
	DECLARE_BASE_CLASS(UUISceneFactoryNew, UUISceneFactory, 0, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UUISceneFactoryNew)
	DECLARE_INTRINSIC_CONSTRUCTOR(UUISceneFactoryNew)
	enum { IsIntrinsic = 0 };

	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateNew(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
		UObject* Context, FFeedbackContext* Warn) override;
};

class UUISceneFactoryText : public UUISceneFactory
{
	DECLARE_BASE_CLASS(UUISceneFactoryText, UUISceneFactory, 0, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UUISceneFactoryText)
	DECLARE_INTRINSIC_CONSTRUCTOR(UUISceneFactoryText)
	enum { IsIntrinsic = 0 };

	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateText(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
		UObject* Context, const TCHAR* Type, const TCHAR*& Buffer, const TCHAR* BufferEnd,
		FFeedbackContext* Warn) override;
};

class UUISceneExporter : public UExporter
{
	DECLARE_BASE_CLASS(UUISceneExporter, UExporter, 0, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UUISceneExporter)
	DECLARE_INTRINSIC_CONSTRUCTOR(UUISceneExporter)
	enum { IsIntrinsic = 0 };

	void InitializeIntrinsicPropertyValues();
	UBOOL ExportText(const FExportObjectInnerContext* Context, UObject* Object, const TCHAR* Type,
		FOutputDevice& Ar, FFeedbackContext* Warn, DWORD PortFlags) override;

private:
	void ExportSequence(const FExportObjectInnerContext* Context, USequence* Sequence,
		FOutputDevice& Ar, DWORD PortFlags);
	void ExportScreenObject(const FExportObjectInnerContext* Context, UUIScreenObject* Object,
		FOutputDevice& Ar, DWORD PortFlags);
};

IMPLEMENT_CLASS(UUISceneFactory);
IMPLEMENT_CLASS(UUISceneFactoryNew);
IMPLEMENT_CLASS(UUISceneFactoryText);
IMPLEMENT_CLASS(UUISceneExporter);

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(UUISceneFactory) == 0x78);
static_assert(sizeof(UUISceneFactoryNew) == 0x78);
static_assert(sizeof(UUISceneFactoryText) == 0x78);
static_assert(sizeof(UUISceneExporter) == 0x70);
static_assert(STRUCT_OFFSET(UUISceneFactory, UISceneClass) == 0x70);
static_assert(STRUCT_OFFSET(UUISceneFactory, UISceneManager) == 0x74);
#endif

void UUISceneFactory::StaticConstructor()
{
	GetClass()->HideCategories.AddItem(NAME_Object);
	new (GetClass(), TEXT("UISceneClass"), RF_Public) UClassProperty(
		CPP_PROPERTY(UISceneClass), TEXT("UI"), CPF_Edit, UUIScene::StaticClass());
}

void UUISceneFactory::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UUIScene::StaticClass();
	Description = TEXT("UIScene");
	UISceneClass = UUIScene::StaticClass();
}

void UUISceneFactoryNew::InitializeIntrinsicPropertyValues()
{
	bCreateNew = TRUE;
	bEditAfterNew = TRUE;
}

UObject* UUISceneFactoryNew::FactoryCreateNew(UClass*, UObject* InParent, FName Name,
	EObjectFlags Flags, UObject*, FFeedbackContext*)
{
	class UUISceneManager* Manager = UISceneManager ? UISceneManager : UE3::RetailUnrealEd::GetUISceneManager();
	UUIScene* Scene = Manager->CreateScene(UISceneClass->GetDefaultObject<UUIScene>(), InParent, Name);
	if (Scene)
	{
		Scene->SetFlags(Flags);
	}
	return Scene;
}

UUIScene* UUISceneManager::CreateScene(UUIScene* Template, UObject* Outer, FName SceneTag)
{
	if (SceneTag == NAME_None)
	{
		SceneTag = Template->SceneTag;
	}
	FObjectDuplicationParameters Duplicate(Template, Outer);
	Duplicate.DestName = SceneTag;
	Duplicate.FlagMask = 0;
	Duplicate.ApplyFlags = RF_Public | RF_Standalone | RF_Transactional;
	UUIScene* Scene = CastChecked<UUIScene>(UObject::StaticDuplicateObjectEx(Duplicate));
	Scene->SceneTag = SceneTag;
	Scene->Created(NULL);
	return Scene;
}

void UUISceneFactoryText::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UUIScene::StaticClass();
	bCreateNew = FALSE;
	bText = TRUE;
	Formats.AddItem(TEXT("t3d;UI Scene"));
}

namespace
{
struct FUISceneTextObject
{
	UObject* Object;
	FString Properties;
};

enum EUISceneTextBlock
{
	UISTB_Widget,
	UISTB_Sequence,
	UISTB_Object,
	UISTB_Count
};

const TCHAR* const UISceneTextBlocks[] =
{
	TEXT("WIDGET"), TEXT("SEQUENCE"), TEXT("OBJECT")
};

INT GetBeginBlock(const TCHAR*& Cursor)
{
	for (INT Index = 0; Index < UISTB_Count; ++Index)
	{
		if (GetBEGIN(&Cursor, UISceneTextBlocks[Index]))
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

// Structural arrays must not replace attached children when importing into an existing scene.
UBOOL IsStructuralProperty(const TCHAR* Line, UBOOL bScreenObject, UBOOL bSequence)
{
	ParseNext(&Line);
	const TCHAR* End = Line;
	while (*End && (appIsAlnum(*End) || *End == TEXT('_')))
	{
		++End;
	}
	const INT Length = End - Line;
	const FString Name = FString(Length, Line);
	return (bScreenObject && Name == TEXT("Children"))
		|| (bSequence && (Name == TEXT("SequenceObjects") || Name == TEXT("NestedSequences")));
}

void ReadNativeObject(const TCHAR*& Buffer, const TCHAR* BufferEnd, FString& Properties)
{
	INT Depth = 1;
	FString Line;
	while (Depth && (!BufferEnd || Buffer < BufferEnd) && ParseLine(&Buffer, Line))
	{
		const TCHAR* Cursor = *Line;
		if (GetBEGIN(&Cursor, TEXT("OBJECT")))
		{
			++Depth;
		}
		else if (GetEND(&Cursor, TEXT("OBJECT")))
		{
			--Depth;
		}
		Properties += Line;
		Properties += LINE_TERMINATOR;
	}
}

struct FUISceneTextImporter
{
	FUISceneTextImporter(UUIScreenObject* InRoot, EObjectFlags InFlags, FFeedbackContext* InWarn)
		: Root(InRoot), Flags(InFlags), Warn(InWarn)
	{}

	UUIScreenObject* Root;
	EObjectFlags Flags;
	FFeedbackContext* Warn;
	TArray<FUISceneTextObject> Objects;
	TArray<UUIObject*> NewWidgets;

	void ReadBlock(UObject* Owner, const TCHAR*& Buffer, const TCHAR* BufferEnd,
		const TCHAR* EndToken, FString& Properties);
	UObject* CreateObject(INT Block, UObject* Owner, const TCHAR* Decl);
	void FinishImport(UBOOL bPaste);
};

UObject* FUISceneTextImporter::CreateObject(INT Block, UObject* Owner, const TCHAR* Decl)
{
	UClass* Class = NULL;
	FName Name(NAME_None);
	if (!ParseObject<UClass>(Decl, TEXT("CLASS="), Class, ANY_PACKAGE)
		|| !Class || Class->HasAnyClassFlags(CLASS_Abstract)
		|| !Parse(Decl, TEXT("NAME="), Name))
	{
		Warn->Logf(NAME_Warning, TEXT("Invalid UI scene declaration: %s"), Decl);
		return NULL;
	}

	UObject* Archetype = NULL;
	FString ArchetypeSpec;
	if (Parse(Decl, TEXT("Archetype="), ArchetypeSpec))
	{
		FString ArchetypeClass, ArchetypePath;
		if (ArchetypeSpec.Split(TEXT("'"), &ArchetypeClass, &ArchetypePath) &&
			ArchetypePath.EndsWith(TEXT("'")))
		{
			Archetype = UObject::StaticFindObject(Class, ANY_PACKAGE,
				*ArchetypePath.LeftChop(1));
		}
	}

	if (Block == UISTB_Widget)
	{
		UUIScreenObject* Container = Cast<UUIScreenObject>(Owner);
		if (!Container || !Class->IsChildOf(UUIObject::StaticClass()))
		{
			return NULL;
		}
		if (UObject* Existing = UObject::StaticFindObjectFast(UObject::StaticClass(), Container, Name))
		{
			Existing->Modify(FALSE);
			Existing->Rename(NULL, Container, REN_ForceNoResetLoaders);
		}
		UUIObject* Widget = Container->CreateWidget(Container, Class, Archetype, Name);
		Widget->SetFlags(Flags);
		Widget->WidgetTag = Name;
		NewWidgets.AddItem(Widget);
		return Widget;
	}

	USequence* ParentSequence = Cast<USequence>(Owner);
	UUIComp_Event* EventProvider = NULL;
	if (!ParentSequence && Block == UISTB_Sequence)
	{
		if (UUIScreenObject* ScreenObject = Cast<UUIScreenObject>(Owner))
		{
			EventProvider = ScreenObject->EventProvider;
			Owner = EventProvider;
		}
		else
		{
			EventProvider = Cast<UUIComp_Event>(Owner);
		}
	}
	if (!Owner || (Block == UISTB_Sequence && !Class->IsChildOf(UUISequence::StaticClass()))
		|| (ParentSequence && !Class->IsChildOf(USequenceObject::StaticClass())))
	{
		return NULL;
	}

	UObject* Existing = UObject::StaticFindObjectFast(UObject::StaticClass(), Owner, Name);
	UObject* Object;
	if (EventProvider && Existing && Existing == EventProvider->EventContainer && Existing->IsA(Class))
	{
		Object = Existing;
	}
	else
	{
		if (Existing)
		{
			Existing->Modify(FALSE);
			Existing->Rename(NULL, Owner, REN_ForceNoResetLoaders);
		}
		Object = UObject::StaticConstructObject(Class, Owner, Name, Flags | RF_Transactional, Archetype, Warn);
	}

	if (EventProvider)
	{
		EventProvider->Modify(FALSE);
		EventProvider->EventContainer = CastChecked<UUISequence>(Object);
	}
	else if (ParentSequence)
	{
		USequenceObject* SequenceObject = CastChecked<USequenceObject>(Object);
		if (Block == UISTB_Sequence && ParentSequence->IsA(UUISequence::StaticClass()))
		{
			CastChecked<UUISequence>(ParentSequence)->AddNestedSequence(CastChecked<USequence>(Object));
		}
		else
		{
			ParentSequence->AddSequenceObject(SequenceObject, FALSE);
		}
	}
	return Object;
}

void FUISceneTextImporter::ReadBlock(UObject* Owner, const TCHAR*& Buffer,
	const TCHAR* BufferEnd, const TCHAR* EndToken, FString& Properties)
{
	const UBOOL bScreenObject = Cast<UUIScreenObject>(Owner) != NULL;
	const UBOOL bSequence = Cast<USequence>(Owner) != NULL;
	FString Line;
	while ((!BufferEnd || Buffer < BufferEnd) && ParseLine(&Buffer, Line))
	{
		const TCHAR* Cursor = *Line;
		if (GetEND(&Cursor, EndToken))
		{
			break;
		}
		const INT Block = GetBeginBlock(Cursor);
		const UBOOL bNativeSubobject = Block == UISTB_Object && !bSequence;
		if (Block == INDEX_NONE || bNativeSubobject)
		{
			if (!IsStructuralProperty(*Line, bScreenObject, bSequence))
			{
				Properties += Line;
				Properties += LINE_TERMINATOR;
			}
			if (bNativeSubobject)
			{
				ReadNativeObject(Buffer, BufferEnd, Properties);
			}
			continue;
		}
		UObject* Object = Owner ? CreateObject(Block, Owner, Cursor) : NULL;
		const INT Index = Objects.Num();
		if (Object)
		{
			FUISceneTextObject& Entry = *new (Objects) FUISceneTextObject;
			Entry.Object = Object;
		}
		FString ObjectProperties;
		ReadBlock(Object, Buffer, BufferEnd, UISceneTextBlocks[Block], ObjectProperties);
		if (Object)
		{
			Objects(Index).Properties = ObjectProperties;
		}
	}
}

void FUISceneTextImporter::FinishImport(UBOOL bPaste)
{
	// All structural objects exist before the shared property importer resolves references.
	for (INT Index = 0; Index < Objects.Num(); ++Index)
	{
		FUISceneTextObject& Entry = Objects(Index);
		Entry.Object->Modify(FALSE);
		Entry.Object->PreEditChange(NULL);
		FImportObjectParams Params;
		Params.DestData = reinterpret_cast<BYTE*>(Entry.Object);
		Params.SourceText = *Entry.Properties;
		Params.ObjectStruct = Entry.Object->GetClass();
		Params.SubobjectRoot = Root;
		Params.SubobjectOuter = Entry.Object;
		Params.Warn = Warn;
		Params.bShouldCallEditChange = FALSE;
		ImportObjectProperties(Params);
	}

	USelection* Selection = bPaste ? GEditor->GetSelectedObjects() : NULL;
	if (Selection)
	{
		Selection->SelectNone(UUIObject::StaticClass());
	}
	for (INT Index = 0; Index < NewWidgets.Num(); ++Index)
	{
		UUIObject* Widget = NewWidgets(Index);
		UUIScreenObject* Container = CastChecked<UUIScreenObject>(Widget->GetOuter());
		Container->Modify(FALSE);
		Container->InsertChild(Widget, INDEX_NONE, TRUE);
		if (Selection)
		{
			Selection->Select(Widget);
		}
	}
	for (INT Index = 0; Index < Objects.Num(); ++Index)
	{
		UObject* Object = Objects(Index).Object;
		if (USequenceOp* Operation = Cast<USequenceOp>(Object))
		{
			Operation->CleanupConnections();
		}
		Object->PostEditChange();
	}
	if (UUIScene* Scene = Root->GetScene())
	{
		Scene->RequestSceneUpdate(TRUE, TRUE, TRUE, TRUE);
	}
}

class FUISceneExportContext : public FExportObjectInnerContext
{
public:
	explicit FUISceneExportContext(const FExportObjectInnerContext* Source)
		: FExportObjectInnerContext(TRUE)
	{
		if (Source)
		{
			for (TObjectIterator<UObject> It; It; ++It)
			{
				if (const TArray<UObject*>* Inners = Source->GetObjectInners(*It))
				{
					for (INT Index = 0; Index < Inners->Num(); ++Index)
					{
						AddInner((*Inners)(Index));
					}
				}
			}
		}
		else
		{
			for (TObjectIterator<UObject> It; It; ++It)
			{
				AddInner(*It);
			}
		}
	}

private:
	void AddInner(UObject* Object)
	{
		UObject* Outer = Object->GetOuter();
		if (!Outer || Object->IsA(UUIObject::StaticClass()) || Object->IsA(UUISequence::StaticClass()))
		{
			return;
		}
		TArray<UObject*>* Inners = ObjectToInnerMap.Find(Outer);
		if (!Inners)
		{
			Inners = &ObjectToInnerMap.Set(Outer, TArray<UObject*>());
		}
		Inners->AddItem(Object);
	}
};

FString DescribeArchetype(UObject* Object)
{
	UObject* Archetype = Object->GetArchetype();
	return FString::Printf(TEXT(" Archetype=%s'%s'"),
		*Archetype->GetClass()->GetName(), *Archetype->GetPathName());
}
}

UObject* UUISceneFactoryText::FactoryCreateText(UClass*, UObject* InParent, FName,
	EObjectFlags Flags, UObject*, const TCHAR* Type, const TCHAR*& Buffer, const TCHAR* BufferEnd,
	FFeedbackContext* Warn)
{
	UUIScreenObject* Root = Cast<UUIScreenObject>(InParent);
	ParseNext(&Buffer);
	if (!Root || !GetBEGIN(&Buffer, TEXT("SCENE")))
	{
		return NULL;
	}

	const UBOOL bPaste = appStricmp(Type, TEXT("paste")) == 0;
	const UBOOL bWasImporting = GEditor->IsImportingT3D;
	GEditor->IsImportingT3D = !bPaste;
	TGuardValue<UBOOL> ImportFlag(GIsImportingT3D, !bPaste);

	FUISceneTextImporter Importer(Root, Flags, Warn);
	FString RootProperties;
	Importer.ReadBlock(Root, Buffer, BufferEnd, TEXT("SCENE"), RootProperties);
	if (!bPaste)
	{
		FUISceneTextObject& Entry = *new (Importer.Objects) FUISceneTextObject;
		Entry.Object = Root;
		Entry.Properties = RootProperties;
	}
	Importer.FinishImport(bPaste);
	GEditor->IsImportingT3D = bWasImporting;
	return InParent;
}

void UUISceneExporter::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UUIScene::StaticClass();
	bText = TRUE;
	PreferredFormatIndex = FormatExtension.AddItem(TEXT("COPY"));
	FormatDescription.AddItem(TEXT("UI Scene Text"));
}

void UUISceneExporter::ExportSequence(const FExportObjectInnerContext* Context, USequence* Sequence,
	FOutputDevice& Ar, DWORD PortFlags)
{
	Ar.Logf(TEXT("%sBegin Sequence Class=%s Name=%s%s%s"), appSpc(TextIndent),
		*Sequence->GetClass()->GetName(), *Sequence->GetName(), *DescribeArchetype(Sequence), LINE_TERMINATOR);
	TextIndent += 3;
	for (INT Index = 0; Index < Sequence->SequenceObjects.Num(); ++Index)
	{
		USequenceObject* Object = Sequence->SequenceObjects(Index);
		if (Object && !Object->IsPendingKill() && Object->GetOuter() == Sequence)
		{
			if (UUISequence* NestedSequence = Cast<UUISequence>(Object))
			{
				ExportSequence(Context, NestedSequence, Ar, PortFlags);
			}
			else
			{
				Ar.Logf(TEXT("%sBegin Object Class=%s Name=%s%s%s"), appSpc(TextIndent),
					*Object->GetClass()->GetName(), *Object->GetName(), *DescribeArchetype(Object), LINE_TERMINATOR);
				ExportObjectInner(Context, Object, Ar, PortFlags);
				Ar.Logf(TEXT("%sEnd Object%s"), appSpc(TextIndent), LINE_TERMINATOR);
			}
			Object->SetFlags(RF_TagImp);
		}
	}
	UObject* Archetype = Sequence->GetArchetype();
	ExportProperties(Context, Ar, Sequence->GetClass(), reinterpret_cast<BYTE*>(Sequence), TextIndent,
		Archetype->GetClass(), reinterpret_cast<BYTE*>(Archetype), Sequence, PortFlags);
	TextIndent -= 3;
	Ar.Logf(TEXT("%sEnd Sequence%s"), appSpc(TextIndent), LINE_TERMINATOR);
	Sequence->SetFlags(RF_TagImp);
}

void UUISceneExporter::ExportScreenObject(const FExportObjectInnerContext* Context,
	UUIScreenObject* Object, FOutputDevice& Ar, DWORD PortFlags)
{
	const UBOOL bWidget = Object->IsA(UUIObject::StaticClass());
	if (bWidget)
	{
		Ar.Logf(TEXT("%sBegin Widget Class=%s Name=%s%s%s"), appSpc(TextIndent),
			*Object->GetClass()->GetName(), *Object->GetName(), *DescribeArchetype(Object), LINE_TERMINATOR);
		TextIndent += 3;
	}

	for (INT Index = 0; Index < Object->Children.Num(); ++Index)
	{
		UUIObject* Child = Object->Children(Index);
		if (Child && !Child->IsPendingKill())
		{
			ExportScreenObject(Context, Child, Ar, PortFlags);
		}
	}
	if (Object->EventProvider && Object->EventProvider->EventContainer)
	{
		ExportSequence(Context, Object->EventProvider->EventContainer, Ar, PortFlags);
	}
	TArray<UComponent*> Components;
	Object->CollectComponents(Components, FALSE);
	ExportComponentDefinitions(Context, Components, Ar, PortFlags);
	UObject* Archetype = Object->GetArchetype();
	ExportProperties(Context, Ar, Object->GetClass(), reinterpret_cast<BYTE*>(Object), TextIndent,
		Archetype->GetClass(), reinterpret_cast<BYTE*>(Archetype), Object, PortFlags);
	if (bWidget)
	{
		TextIndent -= 3;
		Ar.Logf(TEXT("%sEnd Widget%s"), appSpc(TextIndent), LINE_TERMINATOR);
		Object->SetFlags(RF_TagImp);
	}
}

UBOOL UUISceneExporter::ExportText(const FExportObjectInnerContext* Context, UObject* Object,
	const TCHAR* Type, FOutputDevice& Ar, FFeedbackContext*, DWORD PortFlags)
{
	UUIScene* Scene = CastChecked<UUIScene>(Object);
	const FUISceneExportContext SceneContext(Context);
	for (TObjectIterator<UObject> It; It; ++It)
	{
		It->ClearFlags(RF_TagImp);
	}
	Ar.Logf(TEXT("%sBegin Scene%s"), appSpc(TextIndent), LINE_TERMINATOR);
	TextIndent += 3;
	if (bSelectedOnly || appStricmp(Type, TEXT("COPY")) == 0)
	{
		for (TObjectIterator<UUIObject> It; It; ++It)
		{
			if (It->GetScene() != Scene || !It->IsSelected() || It->IsPendingKill())
			{
				continue;
			}
			UUIScreenObject* Parent = It->GetParent();
			while (Parent && Parent != Scene && !Parent->IsSelected())
			{
				Parent = Parent->GetParent();
			}
			if (!Parent || Parent == Scene)
			{
				ExportScreenObject(&SceneContext, *It, Ar, PortFlags);
			}
		}
	}
	else
	{
		ExportScreenObject(&SceneContext, Scene, Ar, PortFlags);
	}
	TextIndent -= 3;
	Ar.Logf(TEXT("%sEnd Scene%s"), appSpc(TextIndent), LINE_TERMINATOR);
	return TRUE;
}

namespace UE3::RetailUnrealEd
{
UClass* StaticClassUISceneFactory() { return UUISceneFactory::StaticClass(); }
UClass* StaticClassUISceneFactoryNew() { return UUISceneFactoryNew::StaticClass(); }
UClass* StaticClassUISceneFactoryText() { return UUISceneFactoryText::StaticClass(); }
UClass* StaticClassUISceneExporter() { return UUISceneExporter::StaticClass(); }
}
#endif
