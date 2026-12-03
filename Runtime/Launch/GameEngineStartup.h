#pragma once

#include "EngineLaunch.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace UE3::Core { class FConfigFile; }
namespace UE3::Engine { class FURL; }

namespace UE3::Launch
{
struct ViewportMode
{
    std::int32_t Width;
    std::int32_t Height;
    bool Fullscreen;
};

class ViewportFrame;

class GameViewportClient
{
public:
    virtual ~GameViewportClient() = default;
    virtual void Init(std::wstring& Error) = 0;
    virtual void SetViewportFrame(ViewportFrame* Frame) = 0;
};

class Client
{
public:
    virtual ~Client() = default;
    virtual void Init() = 0;
    virtual ViewportFrame* CreateViewportFrame(GameViewportClient& ViewportClient, std::wstring_view Title,
                                               const ViewportMode& Mode) = 0;
};

enum class ScriptDebuggerStartup { AutoDebug, VisualStudio };

class GameEngineStartupServices
{
public:
    virtual ~GameEngineStartupServices() = default;
    virtual void DisableSound() = 0;
    virtual void InitBaseEngine() = 0;
    virtual void VerifyNativeLayouts() = 0;
    virtual void InitScriptDebugger(ScriptDebuggerStartup Mode) = 0;
    virtual Client& ConstructClient(std::wstring_view ClassName) = 0;
    virtual GameViewportClient* ConstructGameViewportClient() = 0;
    virtual void InitDedicatedServerUIDataStore() = 0;
    virtual std::wstring LocalizeProductName() = 0;
    virtual void InitOnlineSubsystem() = 0;
    virtual std::optional<std::wstring> FindPackageFile(std::wstring_view PackageName) = 0;
    virtual void LoadGuidCache(std::wstring_view Filename) = 0;
    virtual const Core::FConfigFile& StartupEngineConfig() const = 0;
    virtual const Core::FConfigFile& StartupGameConfig() const = 0;
    virtual bool Browse(const Engine::FURL& Url, std::wstring& Error) = 0;
    virtual bool ConfirmMissingStartupMap(std::wstring_view Map) = 0;
    virtual void RequestExit() = 0;
};

struct GameEngineStartupState
{
    ViewportMode Mode;
    Client* ActiveClient = nullptr;
    GameViewportClient* GameViewport = nullptr;
};

class GameEngineInstance : public EngineInstance
{
public:
    GameEngineInstance(GameEngineStartupState& State, GameEngineStartupServices& Game, bool IsClient) noexcept;

    void DisableSound() final;
    void Init(std::wstring_view Arguments) override;

protected:
    GameEngineStartupState& StartupState() noexcept { return State; }

private:
    GameEngineStartupState& State;
    GameEngineStartupServices& Game;
    bool IsClient;
};
}
