#pragma once
#include "game/gta/Player.hpp"
#include <functional>
namespace YimMenu
{
	struct PlayerCommand
	{
		std::vector<CNetGamePlayer*> targets;
		std::string GetLabel() { return "Test command"; } std::string GetDescription() { return "Test description"; }
		std::function<void()> GuardCallback(std::function<void()> callback) { return callback; }
		void Call(Player player) { targets.push_back(player.GetHandle()); }
	};
}
