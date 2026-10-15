#pragma once
#include "game/gta/Player.hpp"
namespace YimMenu
{
    struct Self
    {
        inline static Player player{1, true};
        static Player GetPlayer() { return player; }
    };
}
