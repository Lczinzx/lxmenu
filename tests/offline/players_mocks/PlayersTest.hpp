#pragma once
#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <vector>
#include "types/network/PlatformAccountId.hpp"
#include "types/network/netSocketAddress.hpp"
#include "types/rage/vector.hpp"
struct lua_State {};
namespace YimMenu::PlayersTest { inline std::vector<std::string> luaStrings; }
inline void lua_pushinteger(lua_State*, int) {}
inline void lua_pushstring(lua_State*, const char* value) { YimMenu::PlayersTest::luaStrings.emplace_back(value); }
namespace rage
{
	struct rlGamerInfo
	{
		struct { std::uint64_t m_RockstarId = 0; } m_GamerHandle;
		netSocketAddress m_ExternalAddress{};
		std::uint64_t m_HostToken = 0;
	};
}
struct CNetGamePlayer
{
	std::uint8_t m_PlayerIndex = 0;
	void* m_PlayerInfo = this;
	std::uint32_t m_MessageId = 0;
	PlatformAccountId m_PlatformAccountId{};
	rage::rlGamerInfo gamer;
	std::string name = "Same";
	bool physical = true, local = false, host = false, gamerAvailable = true;
	bool IsPhysical() { return physical; }
	bool IsLocal() { return local; }
	bool IsHost() { return host; }
	const char* GetName() { return name.c_str(); }
	std::uint64_t GetHostToken() { return gamer.m_HostToken; }
	rage::rlGamerInfo* GetGamerInfo() { return gamerAvailable ? &gamer : nullptr; }
};
struct CNetworkPlayerMgr { CNetGamePlayer* m_Players[32]{}; };
namespace YimMenu::PlayersTest
{
	inline CNetGamePlayer* handles[32]{};
	inline CNetworkPlayerMgr manager;
	inline CNetworkPlayerMgr* managerPointer = &manager;
	inline std::mutex jobsMutex;
	inline std::vector<std::function<void()>> jobs;
	inline std::function<void()> duringSample, onSavedJoin;
	inline std::vector<std::function<int(lua_State*)>> luaCallbacks;
	inline std::atomic<int> nativeCalls = 0;
	inline std::atomic<int> rawReads = 0;
	inline bool failEnqueue = false;
	inline std::vector<int> profileSlots, friendSlots;
	inline std::vector<std::uint64_t> savedIds;
	inline bool script = false;
	inline void Native() { ++nativeCalls; if (!script) throw std::runtime_error("native called while drawing"); }
	inline void RunOne()
	{
		std::function<void()> job;
		{ std::lock_guard lock(jobsMutex); if (jobs.empty()) return; job = std::move(jobs.back()); jobs.pop_back(); }
		script = true; try { job(); } catch (...) { script = false; throw; } script = false;
	}
	inline void Drain() { for (;;) { { std::lock_guard lock(jobsMutex); if (jobs.empty()) return; } RunOne(); } }
	inline void Init(CNetGamePlayer& player, std::uint8_t slot, std::uint64_t rid)
	{
		player.m_PlayerIndex = slot; player.gamer.m_GamerHandle.m_RockstarId = rid;
		player.gamer.m_HostToken = rid + 1000; player.m_MessageId = static_cast<std::uint32_t>(rid + 2000);
		handles[slot] = &player; manager.m_Players[slot] = &player;
	}
}
