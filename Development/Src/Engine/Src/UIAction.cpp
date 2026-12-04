#include "EnginePrivate.h"

#if UE3_RETAIL_TD
#include "UIAction.h"
#include "UIScreenObject.h"
#include "UISequence.h"
#include "UIScene.h"
#include "UnCoreNative.h"

IMPLEMENT_CLASS(UUIAction);
IMPLEMENT_CLASS(UUIAction_GetValue);

static_assert(sizeof(UUIAction) == 0xe4);
static_assert(sizeof(UUIAction_GetValue) == sizeof(UUIAction));
static_assert(offsetof(UUIAction, Targets) == 0xd0);
static_assert(offsetof(UUIAction, GamepadID) == 0xdc);

UUIScreenObject* UUIAction::GetOwner()
{
	UUISequence* UISequence = Cast<UUISequence>(ParentSequence);
	return UISequence ? UISequence->GetOwner() : NULL;
}

UUIScene* UUIAction::GetOwnerScene()
{
	UUIScreenObject* Owner = GetOwner();
	return Owner ? Owner->GetScene() : NULL;
}

void UUIAction::Activated()
{
	if (bAutoTargetOwner && Targets.Num() == 0)
	{
		if (UUIScreenObject* Owner = GetOwner())
			Targets.AddItem(Owner);
	}
	Super::Activated();
}

void UUIAction::DeActivated()
{
	if (bAutoTargetOwner && Targets.Num() == 1)
	{
		UUIScreenObject* Owner = GetOwner();
		if (Owner && Targets(0) == Owner)
			Targets.Empty();
	}
	Super::DeActivated();
}

void UUIAction::execGetOwner(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UUIScreenObject**>(Result) = GetOwner();
}

void UUIAction::execGetOwnerScene(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UUIScene**>(Result) = GetOwnerScene();
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIAction_GetValue()
{
	return UUIAction_GetValue::StaticClass();
}
}

void InitializeRetailUIActionRegistrant(INT& Lookup)
{
	UUIAction::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, [](const TCHAR* Name) -> const Native*
	{
		static const struct
		{
			const TCHAR* Name;
			Native Function;
		} Entries[] =
		{
			{ TEXT("intUUIActionexecGetOwnerScene"), static_cast<Native>(&UUIAction::execGetOwnerScene) },
			{ TEXT("intUUIActionexecGetOwner"), static_cast<Native>(&UUIAction::execGetOwner) },
		};
		for (const auto& Entry : Entries)
		{
			if (appStrcmp(Name, Entry.Name) == 0)
				return &Entry.Function;
		}
		return NULL;
	});
}
#endif
