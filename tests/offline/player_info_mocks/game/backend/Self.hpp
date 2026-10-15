#pragma once
#include "game/gta/Player.hpp"
namespace YimMenu { struct Self { static Player GetPlayer() { return Player(std::uint8_t{2}); } static TestPed GetPed() { return {102}; } }; }
