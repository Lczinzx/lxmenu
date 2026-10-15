#pragma once
#include "PlayersTest.hpp"
#include <memory>
namespace YimMenu
{
	class PlayerData;
	struct TestPed
	{
		int handle = 0;
		operator bool() const { return handle != 0; }
		int GetHealth() { PlayersTest::Native(); return 100; }
		int GetMaxHealth() { PlayersTest::Native(); return 200; }
		rage::fvector3 GetPosition() { PlayersTest::Native(); return {1.f, 2.f, 3.f}; }
		bool IsInvincible() { PlayersTest::Native(); return false; }
		bool IsVisible() { PlayersTest::Native(); return true; }
	};
	struct Player
	{
		CNetGamePlayer* handle = nullptr;
		Player() = default;
		Player(CNetGamePlayer* value) : handle(value) {}
		Player(std::uint8_t slot) : handle(PlayersTest::handles[slot]) {}
		CNetGamePlayer* GetHandle() const { return handle; }
		bool IsValid() const { ++PlayersTest::rawReads; return handle && handle->physical; }
		const char* GetName() { return IsValid() ? handle->GetName() : "Invalid"; }
		int GetId() const { return IsValid() ? handle->m_PlayerIndex : 255; }
		bool IsHost() { return IsValid() && handle->host; }
		std::uint64_t GetRID() { return IsValid() ? handle->gamer.m_GamerHandle.m_RockstarId : 0; }
		rage::rlGamerInfo* GetGamerInfo() { return IsValid() ? &handle->gamer : nullptr; }
		TestPed GetPed() { PlayersTest::Native(); return {GetId() + 100}; }
		int GetRank() { return 1; } int GetRP() { return 10; } int GetMoney() { return 20; }
		netSocketAddress GetExternalAddress() { return handle->gamer.m_ExternalAddress; }
		float GetAverageLatency() { PlayersTest::Native(); return 1.f; }
		float GetAveragePacketLoss() { PlayersTest::Native(); return 0.f; }
		bool IsModder() { return false; }
		bool operator==(Player other) const { return handle == other.handle; }
	};
}
