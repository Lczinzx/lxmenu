#pragma once
#include "game/gta/Player.hpp"
namespace YimMenu
{
	struct SavedPlayers
	{
		static void OnPlayerJoin(Player) { if (PlayersTest::onSavedJoin) PlayersTest::onSavedJoin(); }
		static void AddPlayerData(std::uint64_t rid, std::string_view) { PlayersTest::savedIds.push_back(rid); }
		static void GetPlayerData(Player player) { PlayersTest::savedIds.push_back(player.GetRID()); }
	};
}
