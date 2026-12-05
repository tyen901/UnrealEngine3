#include "XWindow.h"
#include "Engine.h"
#include "SplashScreen.h"
#include "../Inc/LaunchApp.h"
#include "../Inc/LaunchEngineLoop.h"
#include "PropertyWindowManager.h"
#include "../Inc/DesktopEditorLaunch.h"
#include "../Inc/WxLaunchCallbacks.h"
#include "../../UnrealEd/Inc/RetailEditorFrame.h"
#include "../../UnrealEd/Inc/RetailUnrealEdEngine.h"
#include "../../UnrealEd/Inc/FCallbackDeviceEditor.h"
#include "FFeedbackContextWindows.h"
#include <wx/xrc/xmlres.h>

bool WxLaunchApp::OnInit()
{
	// UE3 PreInit owns the command line.

	wxXmlResource::Get()->InitAllHandlers();
	wxXmlResource::Get()->Load(TEXT("wxRC/UnrealEd*.xrc"));

	const INT ErrorLevel = GEngineLoop.Init();
	if (ParseParam(appCmdLine(), TEXT("IntroMovie")))
	{
		while (::ShowCursor(FALSE) >= 0)
		{
		}
	}

	if (ErrorLevel)
	{
		appHideSplash();
		return false;
	}

	InitPropertySubSystem();
	if (!GIsEditor)
	{
		appHideSplash();
	}
	return true;
}

int WxLaunchApp::OnExit()
{
	return wxAppBase::OnExit();
}

void WxLaunchApp::ShutdownAfterError()
{
}

void WxLaunchApp::TickUnreal()
{
	if (!GIsRequestingExit)
	{
		GEngineLoop.Tick();
	}
}

namespace
{
wxAppConsole* CreateDesktopWxApp()
{
	wxApp::CheckBuildOptions(WX_BUILD_OPTIONS_SIGNATURE, "UnrealEngine3");
	return GIsEditor ? new WxUnrealEdApp : new WxLaunchApp;
}
}

void UE3::Launch::InitializeDesktopEditorServices()
{
	static FCallbackEventDeviceEditor EditorEvents;
	static FCallbackQueryDeviceEditor EditorQueries;
	static FFeedbackContextWindows EditorFeedback;
	delete GCallbackEvent;
	delete GCallbackQuery;
	GCallbackEvent = &EditorEvents;
	GCallbackQuery = &EditorQueries;
	GWarn = &EditorFeedback;
}

void UE3::Launch::ConstructDesktopEditorEngine()
{
	UClass* EngineClass = UObject::StaticLoadClass(UUnrealEdEngine::StaticClass(), NULL,
		TEXT("engine-ini:Engine.Engine.UnrealEdEngine"), NULL, LOAD_None, NULL);
	GEngine = GEditor = GUnrealEd = ConstructObject<UUnrealEdEngine>(EngineClass);
}

INT UE3::Launch::RunDesktopEditorApplication(HINSTANCE Instance, HINSTANCE PreviousInstance, INT ShowCommand,
	INT (*CreateMiniDump)(LPEXCEPTION_POINTERS), void (*ShutdownAfterError)())
{
	static WxUnrealCallbacks Callbacks(CreateMiniDump, ShutdownAfterError);
	SetUnrealCallbacks(&Callbacks);
	wxApp::SetInitializerFunction(CreateDesktopWxApp);
	const INT Result = wxEntry(Instance, PreviousInstance, "", ShowCommand);
	SetUnrealCallbacks(NULL);
	return Result;
}

void UE3::Launch::ShutdownDesktopEditorApplicationAfterError()
{
	if (WxLaunchApp* App = static_cast<WxLaunchApp*>(wxApp::GetInstance()))
	{
		App->ShutdownAfterError();
	}
}
