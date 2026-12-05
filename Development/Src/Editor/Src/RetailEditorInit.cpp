#include "EnginePrivate.h"
#include "Editor.h"
#include "../../UnrealEd/Inc/UnEdTran.h"
#include "FEdObjectPropagator.h"
#if WITH_UE3_NETWORKING
#include "UnSocket.h"
#include "InternetLink.h"
#include "FRemotePropagator.h"
#endif

IMPLEMENT_COMPARE_POINTER(UActorFactory, RetailEditorInit, { return B->MenuPriority - A->MenuPriority; })

void UEditorEngine::Init()
{
	GCallbackEvent->Register(CALLBACK_MapChange, this);
	GCallbackEvent->Register(CALLBACK_PreEngineShutdown, this);
	GEditor = this;
	InitEditor();

	const SIZE_T UndoBufferBytes = 8 * 1024 * 1024;
	Trans = new UTransBuffer(UndoBufferBytes);

	BeginLoad();
	for (INT Index = 0; Index < EditPackages.Num(); ++Index)
	{
		LoadPackage(NULL, *EditPackages(Index), LOAD_NoWarn);
	}
	if (!ParseParam(appCmdLine(), TEXT("nomodautoload")))
	{
		TArray<FString> ModPackages;
		GConfig->GetArray(TEXT("ModPackages"), TEXT("ModPackages"), ModPackages, GEditorIni);
		for (INT Index = ModPackages.Num() - 1; Index >= 0; --Index)
		{
			LoadPackage(NULL, *ModPackages(Index), LOAD_NoWarn);
		}
	}
	EndLoad();

	UClass* ClientClass = StaticLoadClass(UClient::StaticClass(), NULL, TEXT("engine-ini:Editor.EditorEngine.Client"), NULL, LOAD_None, NULL);
	Client = ConstructObject<UClient>(ClientClass);
	Client->Init(this);

	Results = new(GetTransientPackage(), TEXT("Results")) UTextBuffer(TEXT(""));

	for (TObjectIterator<UClass> It; It; ++It)
	{
		UClass* Class = *It;
		if (Class->HasAnyClassFlags(CLASS_Abstract) || !Class->IsChildOf(UActorFactory::StaticClass()))
		{
			continue;
		}
		UActorFactory* Factory = Cast<UActorFactory>(Class->GetDefaultObject());
		if (Factory && Factory->bPlaceable &&
			(Factory->SpecificGameName.Len() == 0 || appStricmp(*Factory->SpecificGameName, appGetGameName()) == 0))
		{
			ActorFactories.AddItem(ConstructObject<UActorFactory>(Class));
		}
	}
	if (ActorFactories.Num() > 1)
	{
		Sort<USE_COMPARE_POINTER(UActorFactory, RetailEditorInit)>(&ActorFactories(0), ActorFactories.Num());
	}

	if (GIsRunning && !Bootstrapping)
	{
		Trans->Reset(TEXT("startup"));
		CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, TRUE);
	}
	InEditorPropagator = new FEdObjectPropagator;
#if WITH_UE3_NETWORKING
	RemotePropagator = new FRemotePropagator;
#endif
}
