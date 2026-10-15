#pragma once
#include "PlayersTest.hpp"
namespace YimMenu
{
	struct TestPointers
	{
		CNetworkPlayerMgr** NetworkPlayerMgr = &PlayersTest::managerPointer;
		CNetGamePlayer* GetNetPlayerFromPid(std::uint8_t slot) { return PlayersTest::handles[slot]; }
	};
	inline TestPointers Pointers;
}
