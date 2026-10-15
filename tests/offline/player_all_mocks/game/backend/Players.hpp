#pragma once
#include "game/gta/Player.hpp"
#include <unordered_map>
namespace YimMenu
{
    struct Players
    {
        static std::unordered_map<int, Player>& GetPlayers()
        {
            static std::unordered_map<int, Player> players;
            return players;
        }
    };
}
