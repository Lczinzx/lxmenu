#pragma once
#include "PlayersTest.hpp"
namespace NETWORK
{
	inline float NETWORK_GET_AVERAGE_LATENCY(int) { YimMenu::PlayersTest::Native(); return 5.f; }
	inline float NETWORK_GET_AVERAGE_PACKET_LOSS(int) { YimMenu::PlayersTest::Native(); return 0.5f; }
	inline void NETWORK_HANDLE_FROM_PLAYER(int slot, std::uint64_t* handle, std::size_t) { YimMenu::PlayersTest::Native(); handle[0] = slot + 1; }
	inline void NETWORK_SHOW_PROFILE_UI(std::uint64_t* handle) { YimMenu::PlayersTest::Native(); YimMenu::PlayersTest::profileSlots.push_back(static_cast<int>(handle[0])-1); }
	inline void NETWORK_ADD_FRIEND(std::uint64_t* handle, const char*) { YimMenu::PlayersTest::Native(); YimMenu::PlayersTest::friendSlots.push_back(static_cast<int>(handle[0])-1); }
}
namespace PLAYER
{
	inline int GET_PLAYER_PED_SCRIPT_INDEX(int slot) { YimMenu::PlayersTest::Native(); return slot + 100; }
	inline int PLAYER_PED_ID() { YimMenu::PlayersTest::Native(); return 102; }
}
namespace ENTITY
{
	inline bool DOES_ENTITY_EXIST(int handle) { YimMenu::PlayersTest::Native(); return handle != 0; }
	inline bool GET_ENTITY_CAN_BE_DAMAGED(int) { YimMenu::PlayersTest::Native(); return true; }
	inline int GET_ENTITY_HEALTH(int) { YimMenu::PlayersTest::Native(); return 100; }
	inline int GET_ENTITY_MAX_HEALTH(int) { YimMenu::PlayersTest::Native(); return 200; }
	inline rage::fvector3 GET_ENTITY_COORDS(int handle, bool) { YimMenu::PlayersTest::Native(); return {static_cast<float>(handle), 2.f, 3.f}; }
}
