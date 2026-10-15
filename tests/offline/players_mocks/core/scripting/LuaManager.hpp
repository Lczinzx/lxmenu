#pragma once
#include "PlayersTest.hpp"
enum class MenuEvent { PlayerJoin, PlayerLeave };
namespace YimMenu
{
	struct LuaManager
	{
		static void DispatchEvent(MenuEvent, std::function<int(lua_State*)> callback) { PlayersTest::luaCallbacks.push_back(std::move(callback)); }
	};
}
