/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if !UE3_WITH_DESKTOP_EDITOR
#include "LaunchPrivate.h"
#endif

#if _WINDOWS && (HAVE_WXWIDGETS || UE3_WITH_DESKTOP_EDITOR)

#if UE3_WITH_DESKTOP_EDITOR
#include "XWindow.h"
#include "Engine.h"
#include "LaunchApp.h"
#include "LaunchEngineLoop.h"
#include "../../UnrealEd/Inc/RetailEditorFrame.h"
#include "../../UnrealEd/Inc/RetailUnrealEdEngine.h"
#include "../../UnrealEd/Inc/FCallbackDeviceEditor.h"
#include "FFeedbackContextWindows.h"
#endif

#include "SplashScreen.h"
#include "PropertyWindowManager.h"
#include "DesktopEditorLaunch.h"
#include "WxLaunchCallbacks.h"
#include <wx/xrc/xmlres.h>

bool WxLaunchApp::OnInit()
{

#if WITH_MANAGED_CODE
	// If running the editor, the exe's config file must be found to proceed
	if ( GIsEditor )
	{
		// Ensure that the required *.exe.config file is found and warn the user if it is not before exiting
		// (It would cause a crash later if it were missing)
		FFilename ConfigFileName = FString(appBaseDir()) * FString::Printf(TEXT("%s.exe.config"), appExecutableName());
		if ( GFileManager->FileSize( *ConfigFileName ) == INDEX_NONE )
		{
			// Warn the user
			FString ErrorString = FString::Printf( LocalizeSecure( LocalizeError( TEXT("MissingExeConfigFileError"), TEXT("CORE") ), *ConfigFileName ) );
			if (GIsUnattended)
			{
				warnf(NAME_Error, TEXT("%s"), *ErrorString);
			}
			else
			{
				appMsgf(AMT_OK, TEXT("%s"), *ErrorString);
			}

			return 0;
		}
	}
#endif // WITH_MANAGED_CODE

#if !UE3_RETAIL_NATIVE_LOOKUP
	appShowSplash(GIsEditor ? TEXT("PC\\EdSplash.bmp") : TEXT("PC\\Splash.bmp"));
#endif
	wxXmlResource::Get()->InitAllHandlers();
#if UE3_RETAIL_NATIVE_LOOKUP
	wxXmlResource::Get()->Load(TEXT("wxRC/UnrealEd*.xrc"));
#else
	verify(wxXmlResource::Get()->Load(*(GetEditorResourcesDir() * TEXT("wxRC/UnrealEd*.xrc"))));
#endif

	INT ErrorLevel = GEngineLoop.Init();
#if UE3_RETAIL_NATIVE_LOOKUP
	if (ParseParam(appCmdLine(), TEXT("IntroMovie")))
	{
		while (::ShowCursor(FALSE) >= 0)
		{
		}
	}
#endif
	if ( ErrorLevel )
	{
		appHideSplash();
		return 0;
	}

	// Init subsystems
#if WITH_EDITOR || UE3_WITH_DESKTOP_EDITOR
	InitPropertySubSystem();
#endif

	if ( !GIsEditor )
	{
		appHideSplash();
	}

	return 1;
}

/** 
 * Gets called after leaving main loop before wxWindows is shut down.
 */
int WxLaunchApp::OnExit()
{
	#if UE3_RETAIL_NATIVE_LOOKUP
	return wxAppBase::OnExit();
#else
	return wxApp::OnExit();
#endif
}

/**
 * Performs any required cleanup in the case of a fatal error.
 */
void WxLaunchApp::ShutdownAfterError()
{
}

/**
 * Callback from wxWindows main loop to signal that we should tick the engine.
 */
void WxLaunchApp::TickUnreal()
{
	if( !GIsRequestingExit )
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

#if UE3_WITH_DESKTOP_EDITOR
void UE3::Launch::GetDesktopEditorCallbacks(FCallbackEventObserver*& Events, FCallbackQueryDevice*& Queries)
{
	static FCallbackEventDeviceEditor EditorEvents;
	static FCallbackQueryDeviceEditor EditorQueries;
	Events = &EditorEvents;
	Queries = &EditorQueries;
}

FFeedbackContext* UE3::Launch::GetDesktopEditorFeedback()
{
	static FFeedbackContextWindows EditorFeedback;
	return &EditorFeedback;
}

void UE3::Launch::ConstructDesktopEditorEngine()
{
	UClass* EngineClass = UObject::StaticLoadClass(UUnrealEdEngine::StaticClass(), NULL,
		TEXT("engine-ini:Engine.Engine.UnrealEdEngine"), NULL, LOAD_None, NULL);
	GEngine = GEditor = GUnrealEd = ConstructObject<UUnrealEdEngine>(EngineClass);
}

#endif

INT UE3::Launch::RunDesktopEditorApplication(HINSTANCE Instance, HINSTANCE PreviousInstance, INT ShowCommand,
	INT (*CreateMiniDump)(LPEXCEPTION_POINTERS), void (*ShutdownAfterError)())
{
	WxUnrealCallbacks Callbacks(CreateMiniDump, ShutdownAfterError);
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
#endif
