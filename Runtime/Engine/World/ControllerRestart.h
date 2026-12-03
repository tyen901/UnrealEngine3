#pragma once

namespace UE3::Engine
{
inline bool DefaultPlayerCanRestart() noexcept
{
    return true;
}

template <class Controller, class GameInfo, class WorldInfo>
void ServerRestartDeadController(Controller& Player, GameInfo& Game, const WorldInfo& World)
{
    if (World.IsClient())
        return;
    if (Player.Pawn())
        Player.UnPossess();
    Game.RestartPlayer(Player);
}

template <class PlayerController, class GameInfo, class WorldInfo>
void ServerRestartDeadPlayerController(PlayerController& Player, GameInfo& Game, const WorldInfo& World)
{
    if (Game.PlayerCanRestart(Player))
        ServerRestartDeadController(Player, Game, World);
}
}
