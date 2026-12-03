#include "XWindow.h"
#include "Engine.h"
#include "SplashScreen.h"
#include "../Inc/LaunchApp.h"
#include "../Inc/LaunchEngineLoop.h"
#include "PropertyWindowManager.h"
#include <wx/xrc/xmlres.h>

bool WxLaunchApp::OnInit()
{
	wxAppConsole::OnInit();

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
