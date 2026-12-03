#include "GameEngineStartup.h"
#include "LaunchCommandLine.h"
#include "UnURL.h"

#include <cwchar>

namespace UE3::Launch
{
namespace
{
void ApplyViewportArguments(ViewportMode& Mode, std::wstring_view Args)
{
    ReadCommandLineInteger(Args, L"RESX=", Mode.Width);
    ReadCommandLineInteger(Args, L"RESY=", Mode.Height);
    if (HasCommandLineSwitch(Args, L"WINDOWED"))
        Mode.Fullscreen = false;
    else if (HasCommandLineSwitch(Args, L"FULLSCREEN"))
        Mode.Fullscreen = true;
}

bool SameMap(std::wstring_view A, std::wstring_view B)
{
    if (A.size() != B.size())
        return false;
    if (A.empty())
        return true;
#ifdef _WIN32
    return ::_wcsnicmp(A.data(), B.data(), A.size()) == 0;
#else
    return ::wcsncasecmp(A.data(), B.data(), A.size()) == 0;
#endif
}

void EnterStartupWorld(GameEngineStartupServices& Game, std::wstring_view Args)
{
    constexpr std::size_t PortArgumentCapacity = 4096;
    auto Port = ReadCommandLineValue(Args, L"PORT=");
    if (Port)
        *Port = Port->substr(0, PortArgumentCapacity - 1);
    const auto Defaults = Engine::UrlDefaults::FromEngineConfig(Game.StartupEngineConfig(), Port);
    Engine::FURL DefaultUrl(Defaults);
    DefaultUrl.LoadURLConfig(Game.StartupGameConfig(), u"DefaultPlayer");

    const auto& LocalMap = Defaults.LocalMap;
    auto Address = FirstStartupToken(Args);
    if (Address.empty() || Address.front() == L'-')
        Address = LocalMap;

    const Engine::FURL Url(Defaults, &DefaultUrl, Address, Engine::ETravelType::Partial);
    std::wstring Error;
    if (Game.Browse(Url, Error))
        return;

    if (!SameMap(Address, LocalMap) && !SameMap(Url.Map, LocalMap) && !Game.ConfirmMissingStartupMap(Url.Map))
    {
        Game.RequestExit();
        return;
    }

    const Engine::FURL Fallback(Defaults, &DefaultUrl, LocalMap, Engine::ETravelType::Partial);
    Game.Browse(Fallback, Error);
}
}

GameEngineInstance::GameEngineInstance(GameEngineStartupState& State, GameEngineStartupServices& Game, bool IsClient) noexcept
    : State(State), Game(Game), IsClient(IsClient)
{
}

void GameEngineInstance::DisableSound()
{
    Game.DisableSound();
}

void GameEngineInstance::Init(std::wstring_view Args)
{
    Game.InitBaseEngine();
    Game.VerifyNativeLayouts();
    if (HasCommandLineSwitch(Args, L"AUTODEBUG"))
        Game.InitScriptDebugger(ScriptDebuggerStartup::AutoDebug);
    else if (HasCommandLineSwitch(Args, L"VADEBUG"))
        Game.InitScriptDebugger(ScriptDebuggerStartup::VisualStudio);

    if (IsClient)
    {
        State.ActiveClient = &Game.ConstructClient(L"engine-ini:Engine.Engine.Client");
        State.ActiveClient->Init();
    }

    ViewportFrame* Frame = nullptr;
    if (State.ActiveClient)
    {
        State.GameViewport = Game.ConstructGameViewportClient();
        if (State.GameViewport)
        {
            ApplyViewportArguments(State.Mode, Args);
            Frame = State.ActiveClient->CreateViewportFrame(*State.GameViewport, Game.LocalizeProductName(), State.Mode);
        }
    }
    else
    {
        Game.InitDedicatedServerUIDataStore();
    }

    Game.InitOnlineSubsystem();
    if (State.GameViewport)
    {
        std::wstring Error;
        State.GameViewport->Init(Error);
        State.GameViewport->SetViewportFrame(Frame);
    }

    if (const auto Filename = Game.FindPackageFile(L"GuidCache"))
        Game.LoadGuidCache(*Filename);
    EnterStartupWorld(Game, Args);
}
}
