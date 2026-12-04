#include "EnginePrivate.h"
#include "UIContextMenu.h"
#include "UIListPresenter.h"
#include "UIScene.h"
#include "UIState.h"
#include "UIToolTip.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_TD
static_assert(sizeof(FContextMenuItem) == 0x1c);
static_assert(sizeof(UUIContextMenu) == 0x680);
static_assert(offsetof(UUIContextMenu, InvokingWidget) == 0x664);
static_assert(offsetof(UUIContextMenu, MenuItems) == 0x668);

IMPLEMENT_CLASS(UUIContextMenu)

void UUIContextMenu::RequestSceneUpdate(UBOOL, UBOOL bPositions, UBOOL, UBOOL)
{
	if (bPositions)
	{
		bResolvePosition = TRUE;
	}
}

UUIContextMenu* UUIScene::GetDefaultContextMenu()
{
	if (!StandardContextMenu)
	{
		if (!DefaultContextMenuClass)
		{
			DefaultContextMenuClass = UUIContextMenu::StaticClass();
		}

		StandardContextMenu = CastChecked<UUIContextMenu>(
			CreateWidget(this, DefaultContextMenuClass, NULL, FName(TEXT("SceneContextMenu"))));
		StandardContextMenu->PreInitialize();
		StandardContextMenu->Initialize(this, NULL);
		StandardContextMenu->eventPostInitialize();
	}
	return StandardContextMenu;
}

UUIContextMenu* UUIScene::GetActiveContextMenu() const
{
	return ActiveContextMenu;
}

UBOOL UUIScene::SetActiveContextMenu(UUIContextMenu* ContextMenu, INT PlayerIndex)
{
	UUIContextMenu* PreviousMenu = ActiveContextMenu;
	if (PreviousMenu && PreviousMenu != ContextMenu)
	{
		ActiveContextMenu = NULL;
		if (!PreviousMenu->Close(PlayerIndex))
		{
			ActiveContextMenu = PreviousMenu;
			return FALSE;
		}
	}

	ActiveToolTip = NULL;
	ActiveContextMenu = ContextMenu;
	if (!ActiveContextMenu)
	{
		return TRUE;
	}

	UGameUISceneClient* GameSceneClient = Cast<UGameUISceneClient>(SceneClient);
	if (GameSceneClient && GameSceneClient->ActiveControl)
	{
		GameSceneClient->ActiveControl->DeactivateStateByClass(UUIState_Active::StaticClass(), PlayerIndex);
	}

	UBOOL bVisible = TRUE;
	ActiveContextMenu->ProcessEvent(ActiveContextMenu->FindFunctionChecked(ENGINE_SetVisibility), &bVisible);
	if (!ActiveContextMenu->SetFocus(NULL, PlayerIndex) &&
		!ActiveContextMenu->HasActiveStateOfClass(UUIState_Focused::StaticClass(), PlayerIndex, NULL))
	{
		bVisible = FALSE;
		ActiveContextMenu->ProcessEvent(ActiveContextMenu->FindFunctionChecked(ENGINE_SetVisibility), &bVisible);
		if (GameSceneClient)
		{
			GameSceneClient->UpdateActiveControlFromMouse();
		}
		return FALSE;
	}

	ActiveContextMenu->ActivateStateByClass(UUIState_Active::StaticClass(), PlayerIndex);
	return TRUE;
}

UBOOL UUIContextMenu::IsActiveContextMenu() const
{
	const UUIScene* Scene = GetScene();
	return InvokingWidget && Scene && Scene->GetActiveContextMenu() == this;
}

void UUIContextMenu::execIsActiveContextMenu(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsActiveContextMenu();
}

void UUIContextMenu::ResolveContextMenuPosition()
{
	TArray<FUIDockingNode> Stack;
	AddDockingNodes(Stack);
	for (INT Index = 0; Index < Stack.Num(); ++Index)
	{
		const FUIDockingNode& Node = Stack(Index);
		Node.Widget->DockTargets.bResolved[Node.Face] = FALSE;
		Node.Widget->Position.bInvalidated[Node.Face] = TRUE;
	}
	for (INT Index = 0; Index < Stack.Num(); ++Index)
	{
		const FUIDockingNode& Node = Stack(Index);
		Node.Widget->ResolveFacePosition(static_cast<EUIWidgetFace>(Node.Face));
	}
	bResolvePosition = FALSE;
}

UBOOL UUIContextMenu::Open(INT PlayerIndex)
{
	UUIScene* Scene = GetScene();
	FVector2D CursorPosition(0.f, 0.f);
	if (!Scene || !GetCursorPosition(CursorPosition, Scene) || !Scene->SetActiveContextMenu(this, PlayerIndex))
	{
		return FALSE;
	}
	if (CellDataComponent)
	{
		CellDataComponent->bReapplyFormatting = TRUE;
	}
	Position.SetValue(UIFACE_Left, CursorPosition.X, EVALPOS_PixelViewport);
	Position.SetValue(UIFACE_Top, CursorPosition.Y, EVALPOS_PixelViewport);
	ResolveContextMenuPosition();
	return TRUE;
}

UBOOL UUIContextMenu::Close(INT PlayerIndex)
{
	if (!InvokingWidget)
	{
		return FALSE;
	}

	FScriptDelegate& CloseDelegate = InvokingWidget->__OnCloseContextMenu__Delegate;
	if (CloseDelegate.IsCallable(InvokingWidget))
	{
		struct
		{
			UUIContextMenu* ContextMenu;
			INT PlayerIndex;
			UBOOL ReturnValue;
		} Params = { this, PlayerIndex, FALSE };
		InvokingWidget->ProcessDelegate(ENGINE_OnCloseContextMenu, &CloseDelegate, &Params);
		if (!Params.ReturnValue)
		{
			return FALSE;
		}
	}

	const UBOOL bWasActive = IsActiveContextMenu();
	if (bWasActive)
	{
		GetScene()->ActiveContextMenu = NULL;
	}

	UClass* FocusedClass = UUIState_Focused::StaticClass();
	UUIScreenObject* Parent = bWasActive && HasActiveStateOfClass(FocusedClass, PlayerIndex, NULL)
		? GetParent() : NULL;
	const UBOOL bRestoreFocus = Parent && Parent->GetFocusedControl(FALSE, PlayerIndex) == this;
	if (HasActiveStateOfClass(FocusedClass, PlayerIndex, NULL))
	{
		const UBOOL bChangedFocus = bRestoreFocus
			? InvokingWidget->SetFocus(NULL, PlayerIndex)
			: LoseFocus(NULL, PlayerIndex);
		if (!bChangedFocus)
		{
			if (bWasActive)
			{
				GetScene()->ActiveContextMenu = this;
			}
			return FALSE;
		}
	}

	InvokingWidget = NULL;
	DeactivateStateByClass(UUIState_Active::StaticClass(), PlayerIndex);
	UBOOL bVisible = FALSE;
	ProcessEvent(FindFunctionChecked(ENGINE_SetVisibility), &bVisible);
	DataSource.ClearDataBinding();
	return TRUE;
}

void UUIContextMenu::execOpen(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = Open(PlayerIndex);
}

void UUIContextMenu::execClose(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = Close(PlayerIndex);
}

void UUIContextMenu::SubmitSelection(INT PlayerIndex)
{
	if (!BeginSubmitSelection(PlayerIndex))
	{
		return;
	}

	if (InvokingWidget && InvokingWidget->__OnContextMenuItemSelected__Delegate.IsCallable(InvokingWidget))
	{
		struct
		{
			UUIContextMenu* ContextMenu;
			INT PlayerIndex;
			INT ItemIndex;
		} Params = { this, PlayerIndex, Index };
		InvokingWidget->ProcessDelegate(ENGINE_OnContextMenuItemSelected,
			&InvokingWidget->__OnContextMenuItemSelected__Delegate, &Params);
	}
	Close(PlayerIndex);
}

UBOOL UUIContextMenu::ProcessInputKey(const FSubscribedInputEventParameters& EventParms)
{
	static const FName HideContextMenu(TEXT("HideContextMenu"));
	if (EventParms.InputAliasName == HideContextMenu && EventParms.EventType == IE_Released
		&& IsInputInside(EventParms))
	{
		Close(EventParms.PlayerIndex);
		return TRUE;
	}
	return Super::ProcessInputKey(EventParms);
}

UBOOL UUIContextMenu::LoseFocus(UUIObject* Child, INT PlayerIndex)
{
	const UBOOL bLostFocus = Super::LoseFocus(Child, PlayerIndex);
	if (bLostFocus && !Child && IsActiveContextMenu() && !Close(PlayerIndex))
	{
		GainFocus(NULL, PlayerIndex);
		return FALSE;
	}
	return bLostFocus;
}

namespace
{
const Native* FindContextMenuNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUIContextMenuexecClose"), static_cast<Native>(&UUIContextMenu::execClose) },
		{ TEXT("intUUIContextMenuexecOpen"), static_cast<Native>(&UUIContextMenu::execOpen) },
		{ TEXT("intUUIContextMenuexecIsActiveContextMenu"), static_cast<Native>(&UUIContextMenu::execIsActiveContextMenu) },
	};
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailUIContextMenuRegistrant(INT& Lookup)
{
	UUIContextMenu::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindContextMenuNative);
}
#endif
